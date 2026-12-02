# Bekannte Fehler und technische Schulden

Jeder bekannte Fehler und jede Schuld steht hier, auch wenn sie (noch) nicht
behoben wird. **Freigabe** bedeutet: Die Behebung ändert beobachtbares Verhalten
der **alten** API und braucht eine ausdrückliche Zustimmung. Ohne Freigabe bleibt
das alte Verhalten; nur die neue API ist korrekt.

Stand: 02.12.2026 (AP 2). Spalte **Status**: offen · geplant (AP x) ·
erledigt (AP x).

## Entscheidungen vom 01.12.2026

| ID | Entscheidung |
| --- | --- |
| TD-03 | freigegeben: negative Speichergrößen werden in der alten API sicher abgewiesen |
| TD-05 | freigegeben: `QuickSort` muss auch bei großen, bereits sortierten Arrays funktionieren |
| TD-06 | freigegeben: neue API liefert Fehlerstatus; alte API ohne unsichere Speicherzugriffe bei negativen Werten |
| TD-08 | freigegeben: `Partition`, `Merge`, `Heapify` werden `static` |
| TD-13 | neue API rechnet und liefert `int64_t`; **alte API bleibt unverändert** |

## Register

| ID | Ort | Problem | Auswirkung | Schwere | Vorschlag | Freigabe | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| TD-01 | memory | `ZeroMemory`, `CopyMemory`, `FillMemory` sind auch Makros in `windows.h` | Kompilierfehler mit beiden Headern | hoch | Altnamen nur ohne `windows.h` deklarieren; `Memory_*` neu | nicht nötig | geplant (AP 3) |
| TD-05 | sort | `QuickSort`: letztes Element als Pivot, Rekursion ohne Grenze | **geprüft:** 200.000 sortierte Werte → Absturz (Stack-Überlauf); O(n²) | hoch | `Sort_Quick` mit Median-aus-drei, Rekursion nur in kleinere Hälfte; alte Funktion umleiten | **erteilt** | geplant (AP 3) |
| TD-06 | sort | `CountingSort`, `RadixSort` mit negativen Werten | negativer Array-Index, undefiniertes Verhalten | hoch | neue API: `CLIB_ERR_UNSUPPORTED`; alte API: prüfen, nichts tun | **erteilt** | geplant (AP 3) |
| TD-13 | statistics | `Sum` addiert in `int` | Überlauf = undefiniertes Verhalten | hoch | `Statistics_Sum` mit `int64_t`; alte Funktion unverändert | entschieden: alt bleibt | geplant (AP 3) |
| TD-16 | array | `InsertAt` schreibt an `array[size]`; `RemoveAt` verkleinert nichts; `CopyRange`/`ReverseRange`/`Swap` ohne Grenzprüfung | Pufferüberlauf bei falscher Annahme | hoch | neue API mit `count`/`capacity`; alte dokumentieren | nicht nötig | geplant (AP 3) |
| TD-18 | gesamt | kein Git, kein Build-System, `.o`/`.exe` im Quellordner, Quelltexte der 13 Testprogramme fehlen | Änderungen nicht nachvollziehbar, Verhalten nicht abgesichert | hoch | clib-Repository, CMake, Charakterisierungstests | nicht nötig | teilweise erledigt (AP 1); Tests in AP 3/4 |
| TD-02 | memory, array | `CopyMemory(src, dst, n)`, `Copy(src, dst, n)`: umgekehrte Reihenfolge zu `memcpy` | Verwechslung | mittel | neue API Ziel zuerst | nicht nötig | geplant (AP 3) |
| TD-03 | memory | Größen `int`; negative Werte nicht geprüft | Fehlallokation, Überlauf | mittel | neue API `size_t`; alte: negative Größe → `NULL` bzw. nichts tun | **erteilt** | geplant (AP 3) |
| TD-07 | sort | Speichermangel in Merge-, Counting-, Radix-, Bucket-, TimSort verschluckt; MergeSort hinterlässt teilweise sortiertes Array | stiller Datenfehler | mittel | neue API meldet `CLIB_ERR_NO_MEMORY`, Array unverändert | nicht nötig | geplant (AP 3) |
| TD-08 | sort | `Partition`, `Merge`, `Heapify` global exportiert, nicht im Header | Namenskollisionen | mittel | `static` | **erteilt** | geplant (AP 3) |
| TD-09 | data_structures | `Long`-Varianten (90 Signaturen) sind unter Windows 32 Bit | plattformabhängiges Verhalten | mittel | dokumentieren; später zusätzliche `Int64`-Varianten | nicht nötig | offen |
| TD-10 | data_structures | 168 direkte Aufrufe von `malloc`/`calloc`/`realloc`/`free` | kein Allokator, Speichermangel nicht testbar | mittel | über `ds_alloc` auf `ClibAllocator` | nicht nötig | geplant (AP 4) |
| TD-12 | data_structures | eine Datei mit 12.206 Zeilen, keine Tests | schwer wartbar | mittel | in Familien teilen, Charakterisierungstests | nicht nötig | geplant (AP 4) |
| TD-14 | statistics | Fehler und Ergebnis `0` nicht unterscheidbar | stille Fehler | mittel | neue API mit `ClibStatus` | nicht nötig | geplant (AP 3) |
| TD-15 | statistics | `Median`/`Percentile` setzen sortierte Eingabe voraus; keine Interpolation; nur Populationsvarianz; `Histogram` nur 0…bins−1; `Range` kann überlaufen | falsche Ergebnisse ohne Hinweis | mittel | neue API mit wählbarer Methode | nicht nötig | geplant (AP 3) |
| TD-20 | Proxy | Registries von Hand gepflegt, doppelt, ohne Versionen | Registry und Code laufen auseinander | mittel | `clib_meta` erzeugt sie; Umstellung im Proxy-Chat | nicht nötig | teilweise erledigt (AP 2: Erzeugung aus library.json); Umstellung des LibraryManagers offen |
| TD-23 | Generation 1 | generische globale Namen (`Fill`, `Copy`, `Swap`, `Count`, `Sum`, `Min`, `Max`, `Range`, `Clamp`) | Kollisionen, z. B. `Clamp` in raylib | mittel | `CLIB_LEGACY_API=OFF` für neue Projekte | nicht nötig | geplant (AP 3) |
| TD-24 | sort, data_structures | noch nicht geprüft: Randfälle Tim-, Intro-, Bucket-, ShellSort; Rekursionstiefe der Baumfunktionen | unbekannt | offen | in AP 3/4 klären und hier nachtragen | – | offen |
| TD-04 | memory | `CopyMemory` nicht für Überlappung geeignet | falsche Daten | niedrig | `Memory_Move` | nicht nötig | geplant (AP 3) |
| TD-11 | data_structures | `Tree_Init` → `void`, `BinaryTree_Init` → `bool`; Felder gemischt `camelCase`/`snake_case`; `Heap.size` statt `count` | Lernaufwand | niedrig | nur dokumentieren | nicht nötig | offen |
| TD-17 | database | `fopen` öffnet unter Windows Nicht-ASCII-Pfade unzuverlässig | Speichern/Laden scheitert dort | niedrig | dokumentieren; optionale Plattformschicht später | nicht nötig | offen |
| TD-19 | database | Standard-C kann Schreiben auf die Platte nicht erzwingen (`fsync` fehlt) | letzte Speicherung kann bei Stromausfall fehlen | niedrig | dokumentieren; optionale Plattformschicht später | nicht nötig | offen |
| TD-21 | Bestand | `main.c` erwartet volle Tabelle bei Kapazität 2; `%d` für `size_t` | Demo zeigt falsche Erwartung | niedrig | korrigiertes Beispiel | nicht nötig | geplant (AP 4) |
| TD-22 | Bestand | Header-Name `memory.h` kollidiert mit System-`<memory.h>` | falscher Header möglich | niedrig | Weiterleitungs-Header nur über eigenes Include-Verzeichnis | nicht nötig | geplant (AP 3) |
| TD-25 | sort | `MergeSort` holt bei jedem Zusammenführen neuen Speicher | langsam | niedrig | neue API mit einem Puffer | nicht nötig | geplant (AP 3) |

## Neu in AP 1 festgestellt

| ID | Ort | Problem | Auswirkung | Schwere | Vorschlag | Status |
| --- | --- | --- | --- | --- | --- | --- |
| TD-26 | Referenzstand | Die Originale haben gemischte Zeilenenden: 10 Dateien CRLF, `data_structures.c` LF | Git würde sie ohne Schutz umschreiben; Prüfsummen würden brechen | niedrig | `.gitattributes` markiert `reference/bibliothek-c/**` als `-text` | erledigt (AP 1) |
| TD-27 | Werkzeuge | In der Linux-Umgebung auf dem Entwicklungsrechner fehlt CMake (Installation durch Netzwerkregeln blockiert) | lokale Builds dort nicht möglich | niedrig | Builds unter MSYS2/Visual Studio auf Windows bzw. in CI | offen |

## Neu in AP 2 festgestellt

| ID | Ort | Problem | Auswirkung | Schwere | Vorschlag | Status |
| --- | --- | --- | --- | --- | --- | --- |
| TD-28 | clib_meta | Der Header-Scanner ist kein vollständiger C-Parser: Funktionszeiger-Parameter müssen per `typedef` deklariert sein, Deklarationen über Makros werden nicht erkannt | Header außerhalb des clib-Stils werden nicht vollständig erfasst | niedrig | Konvention in `CONVENTIONS.md`; die exakte Typprüfung macht ohnehin der Compiler (`gen-check`) | offen (bewusst) |
| TD-29 | core | `CLIB_ALLOCATOR_TRACKING` zählt offene Blöcke ohne Synchronisierung | in Test-/Debug-Builds mit mehreren Threads ungenau | niedrig | nur für Tests verwenden; ohne die Option kein globaler Zustand | offen (bewusst) |
| TD-30 | CI | macOS-Job lief nie: `macos-14` wurde von GitHub am 02.11.2026 abgeschaltet („The configuration 'macos-14-arm64-us-default' is not supported“) | macOS bisher ungetestet | mittel | AP 2 stellt auf `macos-15` um; Nachweis erst mit dem nächsten CI-Lauf | in Arbeit (AP 2) |
| TD-31 | CI | `actions/checkout@v4`, `actions/upload-artifact@v4` liefen noch auf Node.js 20 (Warnungen) | künftige Abschaltung | niedrig | auf `@v6` (Node.js 24) angehoben | erledigt (AP 2) |
| TD-32 | clib_meta | Ohne `volatile` entfernte der Optimierer im Release-Build die Funktionsverweise der Prüfdatei; fehlende Implementierungen wären unentdeckt geblieben | Lücke in der Prüfung | mittel | Verweise `volatile`; Testfall `compile_missing_impl` prüft Debug und Release | erledigt (AP 2) |
| TD-33 | Windows | MSVC- und MinGW-spezifische Anpassungen von AP 2 (`_CRT_SECURE_NO_WARNINGS`, `_Generic`-Prüfdatei, `gnu_printf`) sind lokal nicht prüfbar | mögliche Fehler erst in CI sichtbar | mittel | nächster CI-Lauf; Korrekturen gehören zu AP 2 | offen |
