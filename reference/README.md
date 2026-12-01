# Referenzstand

`bibliothek-c/` ist eine unveränderte Kopie der bisherigen Bibliotheken aus
`C:\Users\Anwender\Bibliothek-C` (Dateistand 15.11.2026, kopiert am 01.12.2026).

| Datei | Inhalt |
| --- | --- |
| `array.c`, `array.h` | 13 Funktionen auf `int`-Arrays |
| `data_structures.c`, `data_structures.h` | 583 Funktionen, 16 Container-Familien |
| `memory.c`, `memory.h` | 9 Speicherfunktionen |
| `sort.c`, `sort.h` | 13 Sortierfunktionen |
| `statistics.c`, `statistics.h` | 14 Statistikfunktionen |
| `main.c` | HashTable-Demo (veraltet, siehe TD-21) |

Regeln:

- Die Dateien werden **nie** bearbeitet. Sie sind die Grundlage für die
  Charakterisierungstests und für Vergleiche bei der Migration.
- `SHA256SUMS` enthält die Prüfsummen. Der Test `reference.checksums` bricht ab,
  wenn eine Datei fehlt, hinzukommt oder sich ändert.
- Die Originale haben Windows-Zeilenenden (CRLF), `data_structures.c` hat
  LF-Zeilenenden. `.gitattributes` schützt diesen Ordner vor jeder
  Zeilenende-Umwandlung durch Git.
- Nicht übernommen wurden die 13 kompilierten Testprogramme (`*.exe`), die
  Objektdateien (`*.o`) und `.vscode/`. Die Testprogramme wurden auf Wunsch
  nicht ausgeführt; ihre Quelltexte sind nicht mehr vorhanden (TD-18).
