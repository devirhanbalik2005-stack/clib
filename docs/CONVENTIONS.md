# Konventionen

Verbindlich für allen **neuen** Code in clib. Bestehende Namen, Signaturen und
Verhaltensweisen bleiben erhalten, auch wenn sie diesen Regeln widersprechen;
sie stehen als Schuld in [`TECH_DEBT.md`](TECH_DEBT.md).

## Sprache und Plattformen

- C11 (`C_STANDARD 11`, `C_EXTENSIONS OFF`), keine VLAs, keine optionalen
  C11-Teile (`threads.h`, `_Atomic`), keine Compiler-Erweiterungen ohne
  Präprozessor-Schutz.
- Nur C-Standardbibliothek in `libs/`. Keine `windows.h`, keine POSIX-Header.
- Feste Breiten aus `stdint.h` für alles, was gespeichert oder plattformübergreifend
  verglichen wird. **Nie `long` für 64 Bit** – unter Windows ist `long` 32 Bit.
- Keine Python- oder C++-Abhängigkeit in Bibliotheken oder Werkzeugen.

## Namen

| Element | Regel | Beispiel |
| --- | --- | --- |
| Öffentliche Funktion | `Präfix_VerbObjekt`, PascalCase nach dem Präfix | `Sort_Quick`, `Statistics_Mean` |
| Präfixe | core `Clib_`, memory `Memory_`, array `Array_`, sort `Sort_`, statistics `Statistics_`, database `Db_`, `DbQuery_`, `DbFilter_`, `DbCursor_`; data_structures behält seine Familienpräfixe | `HashTable_Insert` |
| Typen | PascalCase; in core mit `Clib`, in database mit `Db` | `ClibStatus`, `DbValue` |
| Enum-Werte, Makros | GROSS mit Modulpräfix | `CLIB_ERR_NO_MEMORY`, `DB_TYPE_INT64` |
| Interne Funktionen | `static`, `snake_case`, Modulpräfix | `sort_partition` |
| Bibliotheksintern, dateiübergreifend | in `src/<modul>_internal.h`, Präfix `<modul>_internal_` | `db_internal_index_insert` |
| Parameter, neue Felder | `snake_case`; Ausgaben `out_…` | `element_size`, `out_row_id` |
| Header | `include/clib/<modul>.h`, Guard `CLIB_<MODUL>_H` | `CLIB_SORT_H` |
| Dateien | `snake_case.c/.h` | `hash_table.c` |

Parameterreihenfolge: Objekt/Ziel, Quelle, Länge, Optionen, Ausgaben (wie `memcpy`).
Nur gelesene Zeiger sind `const`. Längen `size_t`, „kein Index“ `ptrdiff_t -1`.
Neue Header verwenden Zeiger statt `int array[]`.

Header-Stil (nötig für die Metadatenprüfung ab AP 2): jede öffentliche Funktion
beginnt mit `CLIB_API`, eine Deklaration pro Anweisung, alle Parameter benannt,
keine Funktionsdeklarationen über Makros, Funktionszeiger-Parameter nur über `typedef`.

## Fehlerbehandlung

Ein gemeinsamer Typ `ClibStatus` in `clib/core/status.h` (AP 2). Nummern sind fest
und werden nie neu vergeben: `0` Erfolg, `1–49` allgemein, `50–79` Ein-/Ausgabe,
`100–149` database.

1. Neue Funktionen, die scheitern können, liefern `ClibStatus`; Ergebnisse über
   `out_`-Parameter am Ende.
2. Funktionen, die nicht scheitern können (Abfragen, Prädikate), liefern den Wert direkt.
3. Bei Fehler bleiben Objekt und Ausgaben unverändert. Ausnahmen werden dokumentiert.
4. Keine Konsolenausgabe, kein `exit`/`abort`, kein globaler Fehlerzustand.
5. Jede Vorbedingung wird geprüft und gemeldet; `assert` nur zusätzlich.
6. Neue Codes nur in `core`, nur durch Erweitern, mit CHANGELOG-Eintrag.

## Speicher: ClibAllocator

- Jede Allokation aller Bibliotheken läuft über `ClibAllocator` (alloc, realloc,
  free, Kontext). `NULL` als Allokator bedeutet Standard-Allokator.
- Nur `libs/core/src/allocator.c` ruft `malloc`, `calloc`, `realloc`, `free`.
- `Clib_SetDefaultAllocator` ist nur vor der ersten Allokation erlaubt, danach
  `CLIB_ERR_STATE`.
- Bestehende Strukturen behalten ihre Felder und nutzen den Standard-Allokator;
  neue Typen speichern ihren Allokator.

## Ownership

| Muster | Speicher von | Freigabe durch |
| --- | --- | --- |
| Init/Free | Aufrufer (Struktur), Bibliothek (Puffer) | `X_Free`; auch auf genullter oder freigegebener Struktur erlaubt |
| Create/Destroy | Bibliothek (opakes Objekt) | `X_Destroy`, `NULL` erlaubt |
| Geliehen | Bibliothek | niemand; gültig bis zur nächsten ändernden Operation |
| Übergabe | Aufrufer | nach dem Aufruf der Empfänger |
| Aufrufer-Puffer | Aufrufer, Größe wird übergeben | Aufrufer; zu klein → `CLIB_ERR_BUFFER_TOO_SMALL` |

Threads: Funktionen sind reentrant; ein Objekt darf nicht gleichzeitig von
mehreren Threads verändert werden. Einzige globale Variable ist der Standard-Allokator.

## Dokumentation

Sprache Deutsch. Pflicht-Kommentar für jede öffentliche Funktion:

```c
/**
 * @brief    Ein Satz: was die Funktion tut.
 * @param[in]  name   Bedeutung, Bereich, ob NULL erlaubt ist.
 * @param[out] out_x  ...
 * @return   Bedeutung; bei ClibStatus alle möglichen Codes.
 * @pre      Vorbedingungen.
 * @post     Zusicherungen; Zustand bei Fehler.
 * @ownership borrowed | transfer | caller-buffer | none
 * @complexity Zeit und Zusatzspeicher.
 * @since    Version der Bibliothek.
 */
```

Je Bibliothek `README.md` und `CHANGELOG.md` (Format „Keep a Changelog“).
Metadaten in `library.json`: Beschreibungen Deutsch, `tags` und `aliases`
Deutsch und Englisch.

## Versionen

- Semantic Versioning je Bibliothek, Gesamtversion für Releases. Tags `v1.0.0`
  und `<modul>-v1.0.0`.
- `clib_add_library` erzeugt `clib/<modul>_version.h` mit
  `CLIB_<MODUL>_VERSION_MAJOR/MINOR/PATCH/STRING/NUMBER`.
- MINOR: neue Funktionen; PATCH: Fehlerbehebung ohne API-Änderung; MAJOR nur mit Freigabe.
- Verhaltensänderungen der alten API nur mit ausdrücklicher Freigabe, Eintrag in
  `TECH_DEBT.md` und CHANGELOG.

## Tests

- Testframework `tests/framework/clib_test.h`; Test-Allokatoren
  `clib_test_alloc.h` (zählend, fehlschlagend nach N Anfragen).
- Ordner und CTest-Labels: `tests/characterization` → `legacy`,
  `tests/unit` → `unit`, Beispiele → `example`.
- Pflichtfälle je neuer Funktion: Normalfall, 0 Elemente, `NULL`, 1 Element,
  Duplikate, Grenzwerte, jeder Fehlercode, Speichermangel, keine Lecks.

## Formatierung

`.clang-format` gilt für neuen Code. Bestandscode wird nicht automatisch
umformatiert, damit Vergleiche mit dem Referenzstand lesbar bleiben.
