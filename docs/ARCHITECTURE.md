# Architektur

Stand: AP 1 abgeschlossen. Grundlage ist der freigegebene Architektur- und
Umsetzungsplan vom 01.12.2026.

## Module und Abhängigkeiten

Jede Bibliothek hängt nur von `core` ab; einzige fachliche Kante ist
`statistics → sort`. Abhängigkeiten zeigen nur nach unten und sind zyklenfrei.

| Modul | Zweck | Darf nutzen | Systembibliotheken | Stand |
| --- | --- | --- | --- | --- |
| core | `ClibStatus`, `ClibAllocator`, `CLIB_API`, Versionen, Überlauf-Hilfen | – | – | AP 2 |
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
3. Ab AP 2 prüft `clib_meta` zusätzlich jede `#include "clib/…"`-Zeile gegen
   `depends` in `library.json`.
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
  libs/                        Bibliotheken (ab AP 2)
  tests/
    framework/                 clib_test, Test-Allokatoren, Selbsttests
    cmake_rules/               Mini-Projekte, die gegen Regeln verstoßen
    selftest/                  Testbibliothek + Verbraucherprojekt
  reference/bibliothek-c/      unveränderter Referenzstand + SHA256SUMS
  docs/                        diese Dokumente
  .github/workflows/ci.yml     GitHub Actions
```

Aufbau jeder Bibliothek (ab AP 2):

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
