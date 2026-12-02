# Metadaten: library.json und Registry

Jede Bibliothek beschreibt sich selbst in `libs/<modul>/library.json` (Schema v2).
Der **Header** ist die Quelle der Signaturen, `library.json` die Quelle der
**Bedeutung** (Zweck, Vorbedingungen, Fehler, Auswahlhilfen). Der Build prüft,
dass beides zusammenpasst, und erzeugt daraus die Registry für Proxy.

## Wie die Übereinstimmung geprüft wird

| Ebene | Wer prüft | Was | Fehlercode |
| --- | --- | --- | --- |
| 1 | `clib_meta check` | Jede mit `CLIB_<MODUL>_API` deklarierte Funktion hat genau einen Eintrag und umgekehrt; Rückgabetyp, Parameteranzahl, -namen und -typen stimmen; Header-Zuordnung stimmt | `META-MISSING-IN-JSON`, `META-MISSING-IN-HEADER`, `META-SIGNATURE`, `META-HEADERS`, `META-DUP` |
| 2 | Compiler (`meta_check_<modul>.c`) | Jede Signatur exakt per `_Generic`, jeder Enum-Wert, jedes Strukturfeld mit Typ | `static assertion failed: "clib_meta: …"` |
| 3 | Linker (`meta_check_<modul>.c`) | Jede Funktion ist implementiert (auch im Release-Build; die Verweise sind `volatile`) | `undefined reference` / `unresolved external symbol` |
| 4 | `clib_meta check` | Pflichtfelder und erlaubte Werte; Statuscodes existieren in `ClibStatus`; Kategorie aus `schemas/categories.json`; `depends` = CMake `DEPENDS` = tatsächliche Includes; Quellen = CMake `SOURCES`; Header = Dateien unter `include/`; Beispiele existieren und laufen als Test; Verweise (`see_also`, `replaced_by`, `lifecycle`, `legacy_names`) zeigen auf existierende Funktionen; Präfix-Regel; Versionen = CMake; kein `malloc`/`calloc`/`realloc`/`free` außerhalb von `libs/core/src/allocator.c` | `META-SCHEMA`, `META-ERRCODE`, `META-CATEGORY`, `META-DEPENDS`, `META-INCLUDE`, `META-SOURCES`, `META-EXAMPLE`, `META-REF`, `META-NAME`, `META-VERSION`, `META-ALLOC`, `META-JSON` |
| 5 | `clib_meta registry` | Alle Bibliotheken zusammen: Abhängigkeiten existieren, keine Zyklen | `META-DEPENDS`, `META-CYCLE` |

Ebenen 1–3 laufen bei **jedem Build** (Ziel `ALL`); eine Abweichung bricht den
Build ab. Zusätzlich laufen sie als CTest-Tests mit Label `meta`. Jede Regel hat
einen Testfall, der eine absichtlich falsche `library.json` ablehnen muss
(`tools/clib_meta/tests`, 35 Tests).

Meldungen haben die Form `<datei>:<zeile>: Fehler [<CODE>]: <text>`; die Zeile
zeigt auf die Stelle in `library.json` bzw. im Header.

## Aufbau von library.json

Bibliotheksebene:

| Feld | Pflicht | Inhalt |
| --- | --- | --- |
| `schema_version` | ja | `2` |
| `library`, `version` | ja | Modulname, Version `x.y.z` (= CMake `VERSION`) |
| `description` | ja | Zweck der Bibliothek |
| `prefixes` | ja | erlaubte Funktionspräfixe der neuen API, z. B. `["Clib_"]` |
| `include`, `headers` | ja | Haupt-Header und alle öffentlichen Header (relativ zu `include/`) |
| `generated_headers` | nein | von CMake erzeugte Header |
| `sources` | ja | Quelldateien relativ zum Bibliotheksordner (= CMake `SOURCES` + `LEGACY_SOURCES`) |
| `cmake_target` | ja | `clib::<modul>` |
| `depends`, `system_libs` | ja | clib-Module und Systembibliotheken (`m`) |
| `categories` | ja | Kategorien aus `schemas/categories.json` |
| `types` | nein | öffentliche Typen: `enum` mit `values`, `struct` mit `fields`, `opaque`, `typedef` |
| `functions` | ja | siehe unten |

Funktionsebene (Pflicht, wenn nicht anders angegeben):

| Feld | Inhalt | Nutzen für Proxy |
| --- | --- | --- |
| `name`, `signature`, `header` | exakte C-Deklaration und Header | Aufruf erzeugen, Header einbinden |
| `description`, `category`, `tags` (≥ 2, Deutsch und Englisch), `aliases` | Bedeutung und Suchbegriffe | Funktionen für eine Aufgabe finden |
| `params[]`: `name`, `type`, `direction` (`in`/`out`/`inout`), `description`; optional `nullable`, `ownership`, `constraints` | Parameter | korrekte Argumente erzeugen |
| `returns`: `type`, `meaning`; `errors[]`: `code`, `when` | Rückgabe und mögliche Statuscodes | Fehlerpfade erzeugen |
| `side_effects` | `none`, `modifies_input`, `allocates`, `deallocates`, `io`, `global_state` | Wirkung einschätzen |
| `thread_safety` | `reentrant`, `object_not_shared`, `not_thread_safe` | Nebenläufigkeit |
| `stability`, `since` | `stable`/`experimental`/`deprecated`, Version | Auswahl |
| `example` | Pfad zu einem Beispiel, das als Test läuft (Pflicht für neue API) | funktionierendes Muster |
| optional: `preconditions`, `postconditions`, `complexity` (`time`, `space`), `use_when`, `avoid_when`, `lifecycle` (`requires`, `release_with`), `see_also`, `replaced_by`, `legacy_names`, `deprecated`, `legacy` | Auswahlhilfen und Altnamen | passende Funktion wählen, Bestehendes wiederverwenden |

Muster: `libs/core/library.json`. Editoren mit JSON-Schema-Unterstützung
(VS Code) prüfen beim Bearbeiten gegen `schemas/library.v2.schema.json`
(per `"$schema"` am Anfang der Datei).

## Neue Funktion aufnehmen

1. Funktion im Header mit `CLIB_<MODUL>_API` und Doku-Kommentar deklarieren.
2. Entwurf erzeugen:
   `clib_meta skeleton --header libs/<modul>/include/clib/<datei>.h --api-macro CLIB_<MODUL>_API --header-name clib/<datei>.h`
   Der Entwurf enthält Signatur, Parameter, Typen und die `@brief`/`@param`-Texte.
3. Eintrag in `library.json` übernehmen, `TODO`-Felder ausfüllen.
4. Bauen: der Build meldet jede verbleibende Abweichung.

## Registry für Proxy

Der Build (Ziel `clib_registry`) und `cmake --install` legen ab:

- `share/clib/registry/clib_registry.json` – alle Bibliotheken mit
  `dependency_order`, Quellen relativ zur Projektwurzel, allen Typen und allen
  Funktionen mit vollem Namen (`core::Clib_Allocate`).
- `share/clib/registry/v1/<modul>_registry.json` – im bisherigen Format des
  Proxy-LibraryManagers (Schema v1, `schemas/registry.v1.schema.json`), bis
  dieser v2 liest. Gegenüber dem Original kommt nur das Feld `sources` hinzu;
  `usage_notes` werden aus Vor-/Nachbedingungen, `use_when`/`avoid_when` und
  Fehlercodes gebildet.

Die Umstellung des LibraryManagers auf diese Dateien geschieht im Proxy-Projekt.
