# Migration der bisherigen Bibliotheken

Grundsatz: **hinzufügen statt ändern.** Die 632 bisherigen Funktionen bleiben mit
Namen, Signatur und Verhalten erhalten. Neue APIs kommen zusätzlich.

## Schutzmechanismen

1. **Referenzstand** in `reference/bibliothek-c/`, durch `SHA256SUMS` gesichert
   und bei jedem Testlauf geprüft. `C:\Users\Anwender\Bibliothek-C` selbst wird nur
   gelesen.
2. **Import unverändert:** Jede Bibliothek wird zuerst Byte für Byte übernommen
   und nur ins Build-System eingehängt.
3. **Charakterisierungstests** halten das heutige Verhalten fest, auch
   Eigenheiten. Undefiniertes Verhalten wird nicht getestet, sondern in
   `TECH_DEBT.md` geführt. Die alten `.exe`-Testprogramme werden nicht
   ausgeführt; die Referenz entsteht aus Quelltext und neuen Tests.
4. **Kleine Schritte**, nach jedem sind alle `legacy`-Tests grün:
   (a) mechanisch (`static`, `CLIB_<MODUL>_API`, Includes, Dateien teilen),
   (b) neue API daneben,
   (c) alte Funktionen auf neue umleiten – nur wo die Tests identisches
   Verhalten belegen.
5. **Verhaltensänderungen der alten API nur mit Freigabe.** Freigegeben sind
   TD-03, TD-05, TD-06, TD-08 (siehe `TECH_DEBT.md`).
6. **Alte Includes:** `include/legacy/` mit Weiterleitungs-Headern
   (`sort.h` → `clib/sort.h`). `CLIB_LEGACY_API=OFF` blendet alle Altnamen aus.
7. **Proxy** bekommt bis zur Umstellung Registries im bisherigen v1-Format.

## Reihenfolge je Bibliothek

| Schritt | Inhalt | Commit |
| --- | --- | --- |
| 1 | Import unverändert, in CMake einhängen | „<modul>: Bestand importiert“ |
| 2 | Charakterisierungstests | „<modul>: Bestandsverhalten festgehalten“ |
| 3 | mechanische Anpassungen, freigegebene `static`-Änderungen | „<modul>: mechanische Anpassung“ |
| 4 | neue API mit Unit-, Eigenschafts- und Fehlerinjektionstests | „<modul>: neue API“ |
| 5 | alte Funktionen umleiten, freigegebene TD-Behebungen | „<modul>: Bestand auf neue API“ |
| 6 | `library.json`, README, CHANGELOG | „<modul>: Metadaten und Doku“ |

## Zuordnung alt → neu (Generation 1)

Alle neuen Funktionen verwenden `size_t`-Längen und liefern `ClibStatus`, wenn sie
scheitern können.

| Alt | Neu | Unterschied |
| --- | --- | --- |
| `SetMemory`, `FillMemory` | `Memory_Fill(dst, count, byte)` | beide alten sind fachlich gleich |
| `ZeroMemory` | `Memory_Zero(dst, count)` | |
| `CopyMemory(src, dst, n)` | `Memory_Copy(dst, src, n)`, neu `Memory_Move` | Reihenfolge wie `memcpy` |
| `CompareMemory` | `Memory_Equal`, neu `Memory_Compare` | |
| `AllocateMemory`, `AllocateZeroMemory` | `Memory_Allocate`, `Memory_AllocateZeroed` | über `ClibAllocator`, Überlaufprüfung |
| `ResizeMemory`, `FreeMemory` | `Memory_Reallocate`, `Memory_Free` | |
| `Fill`, `Copy(src, dst, n)` | `Array_Fill`, `Array_Copy(dst, src, n)` | |
| `Swap(a, i, j)` | `Array_Swap(a, count, i, j)` | Indexprüfung |
| `Reverse`, `ReverseRange(a, start, end)` | `Array_Reverse`, `Array_ReverseRange(a, count, start, length)` | Länge statt inklusivem Ende |
| `Contains`, `Count`, `IndexOf` | `Array_Contains`, `Array_Count`, `Array_IndexOf` | `const`, `ptrdiff_t -1` |
| `InsertAt(a, size, i, v)` | `Array_InsertAt(a, &count, capacity, i, v)` | prüft Kapazität |
| `RemoveAt(a, size, i)` | `Array_RemoveAt(a, &count, i)` | verringert `count` |
| `CopyRange(src, dst, start, end)` | `Array_CopyRange(dst, dst_capacity, src, src_count, start, length)` | Grenzprüfung |
| `RotateLeft`, `RotateRight` | `Array_RotateLeft(a, count, steps)`, `Array_RotateRight` | beliebige Schrittzahl |
| `BubbleSort` … `IntroSort` | `Sort_Bubble` … `Sort_Intro` | einheitlich `(values, count)`, Fehler werden gemeldet |
| `QuickSort(a, low, high)`, `MergeSort(a, left, right)` | `Sort_Quick(a, count)`, `Sort_Merge(a, count)` | Teilbereich per Zeigerarithmetik |
| `IsSorted` | `Sort_IsSorted` | `const` |
| `Sum` | `Statistics_Sum(…, int64_t *out)` | rechnet und liefert `int64_t`; alte Funktion unverändert |
| `Mean`, `Min`, `Max`, `Range` | `Statistics_Mean`, `_Min`, `_Max`, `_Range` | leere Eingabe → `CLIB_ERR_EMPTY` |
| `Median` | `Statistics_MedianSorted`, `Statistics_Median` | zweite sortiert eine Kopie (nutzt sort) |
| `Variance`, `StandardDeviation` | `Statistics_Variance(…, kind, …)`, `Statistics_StdDev` | Population oder Stichprobe |
| `Normalize`, `CoefficientOfVariation` | `Statistics_Normalize`, `Statistics_CoefficientOfVariation` | Mittelwert 0 → Fehler |
| `Percentile` | `Statistics_PercentileSorted(…, method, …)` | Methode wählbar |
| `Histogram` | `Statistics_Histogram(values, count, low, high, bins, out_counts)` | Bereich frei wählbar |
| `MovingAverage` | `Statistics_MovingAverage(…, out, out_capacity, &out_count)` | Ausgabegröße geprüft |
| `Clamp` | `Statistics_Clamp` | `min > max` → Fehler |

## data_structures

Keine neuen Namen, keine Signatur- oder Feldänderung. Intern: Datei in Familien
teilen (Sammel-Header bleibt), `CLIB_DATA_STRUCTURES_API`, `ds_alloc` und alle 168 Speicheraufrufe
auf `ClibAllocator`, Charakterisierungstests je Familie.
