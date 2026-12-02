# Architektur

Stand: AP 2 (core und Metadatensystem). Grundlage ist der freigegebene Architektur-
und Umsetzungsplan vom 01.12.2026; Abweichungen stehen am Ende dieses Dokuments.

## Module und Abhängigkeiten

Jede Bibliothek hängt nur von `core` ab; einzige fachliche Kante ist
`statistics → sort`. Abhängigkeiten zeigen nur nach unten und sind zyklenfrei.

| Modul | Zweck | Darf nutzen | Systembibliotheken | Stand |
| --- | --- | --- | --- | --- |
| core | `ClibStatus`, `ClibAllocator`, `CLIB_DEPRECATED`, Versionen, Überlauf-Hilfen | – | – | **0.1.0 (AP 2)** |
| memory | Speicherfunktionen + Bestand | core | – | AP 3 |
| array | Operationen auf `int`-Arrays + Bestand | core | – | AP 3 |
| sort | Sortieralgorithmen + Bestand | core | – | AP 3 |
| statistics | Kennzahlen + Bestand | core, sort | `m` (nicht Windows) | AP 3 |
| data_structures | 16 Container-Familien + Bestand | core | – | AP 4 |
| database | relationale Engine | core | – | AP 6–8 |

Durchsetzung:

1. `clib_add_library` kennt die erlaubten Kanten (`cmake/ClibAddLibrary.cmake`)
   und bricht bei jeder anderen ab.
2. Eine Abhängigkeit muss vorher definiert sein; `libs/CMakeLists.txt` bindet
   die Module von unten nach oben ein. Zyklen sind dadurch ausgeschlossen.
3. `clib_meta` prüft bei jedem Build zusätzlich jede `#include "clib/…"`-Zeile
   gegen `depends` in `library.json` (Fehler `META-INCLUDE`), und die Registry
   lehnt Zyklen ab (`META-CYCLE`).
4. Die Regeln selbst sind getestet (`ctest -L cmake`).

## Ordner

```
clib/
  CMakeLists.txt  CMakePresets.json  README.md  CHANGELOG.md
  cmake/
    ClibOptions.cmake          Optionen CLIB_*
    ClibWarnings.cmake         clib_target_defaults(): C11, Warnungen, Sanitizer, Abdeckung
    ClibTesting.cmake          clib_add_test(), clib_add_example()
    ClibAddLibrary.cmake       clib_add_library(), erlaubte Abhängigkeiten
    ClibInstall.cmake          Installation, clibConfig.cmake
    ClibVerifyChecksums.cmake  SHA-256-Prüfung des Referenzstands
    ClibInstallTest.cmake      Test: installieren + find_package
    clib_version.h.in  clibConfig.cmake.in
  libs/core/                   gemeinsame Grundlage (AP 2)
  tools/clib_meta/             Metadaten-Werkzeug (C11) mit Tests und Fixtures
  schemas/                     library.v2.schema.json, registry.v1.schema.json, categories.json
  tests/
    framework/                 clib_test, Test-Allokatoren, Selbsttests
    cmake_rules/               Mini-Projekte, die gegen Regeln verstoßen
    selftest/                  Testbibliothek + Verbraucherprojekt
  reference/bibliothek-c/      unveränderter Referenzstand + SHA256SUMS
  docs/                        diese Dokumente
  .github/workflows/ci.yml     GitHub Actions
```

Aufbau jeder Bibliothek:

```
libs/<modul>/
  CMakeLists.txt  library.json  README.md  CHANGELOG.md
  include/clib/<modul>.h           neue API
  include/clib/<modul>_legacy.h    bisherige Namen (Generation 1)
  src/*.c  src/<modul>_internal.h
  tests/characterization/          eingefrorenes Bestandsverhalten
  tests/unit/                      neue API
  examples/*.c
```

## Build

- CMake ≥ 3.25, Workflow-Presets: `cmake --workflow --preset <profil>`.
- `clib_add_library(NAME … VERSION … SOURCES … [LEGACY_SOURCES …] [DEPENDS …]
  [SYSTEM_LIBS …] [TESTS …] [EXAMPLES …])` erzeugt Ziel `clib_<modul>`, Alias
  `clib::<modul>`, Versions-Header, Installationsregeln und Tests.
- `LEGACY_SOURCES`: Bestandscode mit vollem Warnprofil, Warnungen werden aber
  nicht zu Fehlern.
- Statisch als Standard; `CLIB_BUILD_SHARED=ON` baut Shared Libraries mit
  versteckten internen Symbolen. Bei Shared-Builds ist `CLIB_SHARED` öffentlich
  definiert, beim Bauen der Bibliothek zusätzlich `CLIB_BUILDING_<MODUL>`.
- Nutzung von außen: `find_package(clib COMPONENTS …)`, `add_subdirectory`
  oder direkte Quellenliste aus `library.json`.

## Plattformen und CI

| Profil | System | Compiler | CI-Job |
| --- | --- | --- | --- |
| `linux-gcc` | Linux | GCC | `linux` |
| `linux-clang` | Linux | Clang | `linux` |
| `linux-asan` | Linux | Clang + ASan/UBSan | `linux` |
| `linux-coverage` | Linux | GCC + gcov/lcov | `linux` |
| `linux-shared` | Linux | GCC, Shared Libraries | `linux` |
| `win-msvc` | Windows | Visual Studio 2022 | `windows-msvc` |
| `win-mingw` | Windows | MSYS2 UCRT64 GCC | `windows-mingw` |
| `macos` | macOS | AppleClang | `macos` |

Der Job `reference` prüft die Prüfsummen zusätzlich unabhängig von CMake.

## Database (Kurzfassung)

Eingebettete relationale In-Memory-Datenbank mit eigenem Dateiformat `.cdb`,
bedient über eine C-API (kein SQL in 1.0). Schichten: API → Dienste (Abfrage,
Dateien) → Integrität (Katalog, Constraints, Transaktionen) → im Speicher
(Tabellen, Hash-Index, B+-Baum) → core. Ausbaustufen S1–S4 in AP 6–8.
Details: Plan, Abschnitte „Database: Anforderungen“ und „Database: Architektur“;
der Detailentwurf `docs/database/DESIGN.md` entsteht in AP 6 und braucht
Freigabe G3.

## Metadaten und Registry (AP 2)

Jede Bibliothek beschreibt sich in `libs/<modul>/library.json` (Schema v2). Beim Build:

1. `clib_meta check` vergleicht `library.json` mit Headern, Quellen, Beispielen,
   `DEPENDS`, Includes und verbotenen `malloc`/`free`-Aufrufen.
2. `clib_meta gen-check` erzeugt `meta_check_<modul>.c`; Compiler und Linker
   prüfen darin jede Signatur, jeden Enum-Wert, jedes Strukturfeld und jede
   Implementierung.
3. `clib_meta registry` fasst alle Bibliotheken zu
   `share/clib/registry/clib_registry.json` zusammen und erzeugt zusätzlich
   `share/clib/registry/v1/<modul>_registry.json` im bisherigen Proxy-Format.

Eine Abweichung bricht den Build ab. Details: [`METADATA.md`](METADATA.md).

## Abweichungen vom Plan (AP 2)

| Plan | Umsetzung | Grund |
| --- | --- | --- |
| gemeinsames Makro `CLIB_API` in `clib/core/export.h` | je Bibliothek `CLIB_<MODUL>_API` in erzeugtem `clib/<modul>_export.h` | Ein gemeinsames Makro würde bei DLL-Builds die Funktionen einer anderen Bibliothek fälschlich exportieren statt importieren. |
| `Clib_SetDefaultAllocator` nach erster Nutzung gesperrt | Tausch nur ohne offene Blöcke; erzwungen mit `CLIB_ALLOCATOR_TRACKING` | Eine „erste Nutzung“ zu merken wäre ohne C11-Atomics (bei MSVC nur experimentell) ein Datenwettlauf; so bleibt der Normalbetrieb thread-sicher und Tests können den Allokator gezielt tauschen. |
| cJSON im Werkzeug | eigener JSON-Leser/-Schreiber (`tools/clib_meta/src/json.c`) | Keine Fremdabhängigkeit, kein Download nötig; Zeilennummern für Fehlermeldungen. |
| `Clib_Allocate`, `Clib_AllocateArray`, `Clib_Reallocate`, `Clib_Deallocate` | zusätzlich `Clib_ReallocateArray` und `Clib_GetDefaultAllocatorOutstanding` | Wachsende Arrays brauchen Überlaufprüfung auch beim Vergrößern; Lecktests brauchen die Zählung. |
| `<Modul>_GetVersion()` | core: `Clib_GetVersion()` und `Clib_GetVersionNumber()` | Präfix von core ist `Clib_`. |
