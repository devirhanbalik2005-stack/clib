# clib_meta

Metadaten-Werkzeug für clib, in C11 ohne Fremdabhängigkeiten. Es läuft beim
Build auf dem Entwicklungsrechner und ist kein Teil der Bibliotheken.

| Befehl | Zweck |
| --- | --- |
| `check` | `library.json` (Schema v2 oder v3) gegen Header, Quellen, Beispiele, `DEPENDS`, Includes und direkte `malloc`/`free`-Aufrufe prüfen; bei v3 zusätzlich Plattformwerte, CTest-Namen (`--test`) und IDs aus `docs/TECH_DEBT.md` (`--tech-debt`) |
| `gen-check` | C-Datei erzeugen, in der Compiler und Linker Signaturen, Enum-Werte, Strukturfelder und Implementierungen prüfen |
| `registry` | alle `library.json` zu `clib_registry.json` zusammenfassen, Zyklen ablehnen, optional Proxy-Format v1 schreiben |
| `skeleton` | aus einem Header Entwürfe für neue Funktionseinträge erzeugen |

Normalerweise ruft CMake das Werkzeug auf (`clib_add_library`, `clib_add_registry`).
Handaufruf: `clib_meta` ohne Argumente zeigt alle Optionen.
Exit-Codes: 0 in Ordnung, 1 Befund, 2 Bedienfehler.

## Aufbau

| Datei | Inhalt |
| --- | --- |
| `src/json.c` | JSON-Leser und -Schreiber (RFC 8259, UTF-8, Zeilennummern, stabile Schlüsselreihenfolge) |
| `src/cscan.c` | Scanner für Header im clib-Stil: Deklarationen, Includes, `malloc`-Aufrufe, Doku-Kommentare |
| `src/check.c` | Befehl `check` |
| `src/generate.c` | Befehle `gen-check`, `registry`, `skeleton` |
| `src/util.c` | Speicher, Zeichenketten, Dateien, Meldungen |

Der Scanner ist bewusst kein vollständiger C-Parser. Er versteht Header im
clib-Stil (siehe `docs/CONVENTIONS.md`); die exakte Typprüfung übernimmt der
Compiler über `gen-check`.

## Tests

`tests/` enthält 35 Tests: Unit-Tests für JSON-Leser, Scanner und Registry, eine
Testbibliothek `fixtures/good` und je einen Fehlerfall pro Regel
(`fixtures/cases`), darunter vier, bei denen der Compiler bzw. Linker die
Abweichung finden muss.
