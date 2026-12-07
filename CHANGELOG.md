# Changelog

Alle wesentlichen Änderungen am Gesamtprojekt. Format nach
[Keep a Changelog](https://keepachangelog.com/de/1.1.0/), Versionen nach
Semantic Versioning. Jede Bibliothek führt zusätzlich ein eigenes CHANGELOG.

## [Unveröffentlicht]

### Hinzugefügt (Schema v3)

- `schemas/library.v3.schema.json`: Schema v2 plus drei optionale Funktionsfelder
  `platforms`, `tests` und `known_issues`. Dateien mit `schema_version` 2 bleiben
  unverändert gültig.
- `clib_meta check` liest v2 und v3. Neue Prüfungen `META-PLATFORM`, `META-TEST`
  (genannte Tests sind in CMake deklariert) und `META-ISSUE` (ID steht in
  `docs/TECH_DEBT.md`); v3-Felder in einer v2-Datei werden abgelehnt. Neue
  Optionen `--test` und `--tech-debt`, von `clib_add_library` automatisch gesetzt.
- Registry übernimmt die neuen Felder in `clib_registry.json`; die v1-Ausgabe ist
  für v2-Quellen byte-gleich (geprüft per SHA-256 vor/nach und per Unit-Test).
- 14 neue Tests (1 angenommener und 13 abgelehnte Fixture-Fälle) und ein
  Unit-Test für die Registry; Doku in `docs/METADATA.md`.

### Hinzugefügt (AP 2 – core und Metadatensystem)

- Bibliothek **core 0.1.0**: `ClibStatus`, `ClibAllocator` mit Standard-Allokator,
  Überlaufprüfung, Versionsabfrage, `CLIB_DEPRECATED`; Unit-Tests, Beispiele,
  `library.json`.
- Werkzeug **clib_meta** (C11, ohne Fremdabhängigkeit): `check`, `gen-check`,
  `registry`, `skeleton`; eigener JSON-Leser/-Schreiber; 35 Tests inklusive
  Fehlerfällen für jede Regel.
- Metadatenprüfung bei jedem Build (`clib_add_library`), Compiler- und
  Linker-Prüfung über erzeugte `meta_check_<modul>.c`.
- Registry `share/clib/registry/clib_registry.json` (Schema v2) und
  `share/clib/registry/v1/<modul>_registry.json` (bisheriges Proxy-Format).
- `schemas/library.v2.schema.json`, `schemas/registry.v1.schema.json`,
  `schemas/categories.json`; `docs/METADATA.md`.
- Je Bibliothek erzeugter Export-Header `clib/<modul>_export.h` mit
  `CLIB_<MODUL>_API`; Option `CLIB_ALLOCATOR_TRACKING` (in allen Presets an).
- Test-Adapter `tests/framework/clib_test_core.h` (Test-Allokatoren als `ClibAllocator`).

### Geändert (AP 2)

- Erzeugte Header verwenden Include-Guards `CLIB_GENERATED_…`.
- MSVC: `_CRT_SECURE_NO_WARNINGS` für alle Ziele.
- CI: macOS auf `macos-15` (macos-14 von GitHub abgeschaltet), Actions auf
  Node.js 24 (`checkout@v6`, `upload-artifact@v6`), Zeitlimits je Job, Registry
  als Artefakt, laufende Jobs nur bei Pull Requests abbrechen.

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
