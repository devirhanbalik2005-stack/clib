# Changelog

Alle wesentlichen Änderungen am Gesamtprojekt. Format nach
[Keep a Changelog](https://keepachangelog.com/de/1.1.0/), Versionen nach
Semantic Versioning. Jede Bibliothek führt zusätzlich ein eigenes CHANGELOG.

## [Unveröffentlicht]

### Hinzugefügt (AP 1 – Fundament)

- Repository mit Git-Grundkonfiguration (`.gitattributes`, `.gitignore`,
  `.editorconfig`, `.clang-format`).
- Referenzstand der bisherigen Bibliotheken in `reference/bibliothek-c/` mit
  SHA-256-Prüfsummen und Test `reference.checksums`.
- CMake-Gerüst (≥ 3.25): Optionen, Warnprofile, `clib_add_library` mit
  Abhängigkeitsregeln, Installation und `find_package(clib)`.
- Presets und Workflow-Presets für Windows (MSVC, MinGW), Linux (GCC, Clang,
  ASan/UBSan, Abdeckung, Shared) und macOS.
- Testframework `clib_test` mit zählendem und fehlschlagendem Test-Allokator,
  Selbsttests und Regeltests für das Build-System.
- GitHub-Actions-Workflow für alle Profile.
- Dokumentation: Konventionen, Architektur, Migration, technische Schulden.
