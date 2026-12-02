# clib

Sammlung eigenständiger C11-Bibliotheken: `core`, `memory`, `array`, `sort`,
`statistics`, `data_structures` und `database`.

> **Stand: Arbeitspaket 2.** Vorhanden sind Build-System, Testframework, CI,
> der gesicherte Referenzstand, die Bibliothek **core** (Statuscodes,
> `ClibAllocator`, Überlaufprüfung, Version) und das Metadatensystem mit dem
> Werkzeug **clib_meta** und der Registry für Proxy. Die Fachbibliotheken folgen
> ab Arbeitspaket 3.

## Grundsätze

- C11 ohne Compiler-Erweiterungen, keine Python- oder C++-Abhängigkeit im Kern.
- Windows, Linux und macOS werden gleichrangig unterstützt.
- Bestehende Funktionen bleiben erhalten; neue APIs kommen zusätzlich.
- Jede Bibliothek beschreibt sich selbst in `library.json`; der Build prüft sie
  gegen die Header und erzeugt daraus `share/clib/registry/clib_registry.json`.

Verbindliche Grundlage ist der Architektur- und Umsetzungsplan; die Regeln stehen
in [`docs/CONVENTIONS.md`](docs/CONVENTIONS.md), die Struktur in
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Bauen und testen

Voraussetzungen: CMake ≥ 3.25, ein C11-Compiler, Ninja (außer bei Visual Studio).

```sh
cmake --list-presets=workflow      # verfügbare Profile anzeigen
cmake --workflow --preset linux-gcc
```

| Profil | System | Compiler |
| --- | --- | --- |
| `win-mingw` | Windows (MSYS2 UCRT64-Shell) | GCC |
| `win-msvc` | Windows | Visual Studio 2022 |
| `linux-gcc`, `linux-clang` | Linux | GCC, Clang |
| `linux-asan` | Linux | Clang mit AddressSanitizer/UBSan |
| `linux-coverage` | Linux | GCC mit gcov |
| `macos` | macOS | AppleClang |

Unter MSYS2 UCRT64 werden benötigt:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Build-Ausgaben landen in `build/<profil>/` und werden nicht versioniert.

## Aufbau

```
cmake/        CMake-Module (Optionen, Warnungen, clib_add_library, Installation)
libs/         Bibliotheken (bisher: core)
tools/        clib_meta (Metadatenprüfung, Registry)
schemas/      Formate von library.json und Registry, Kategorien
tests/        Testframework, Selbsttests, Integrationstests
reference/    unveränderter Referenzstand der bisherigen Bibliotheken
docs/         Konventionen, Architektur, Migration, technische Schulden
```

## Referenzstand

`reference/bibliothek-c/` enthält die bisherigen Quelltexte Byte für Byte
unverändert (Stand 15.11.2026). Der Test `reference.checksums` prüft sie bei
jedem Lauf gegen `SHA256SUMS`. Diese Dateien werden nie bearbeitet.
