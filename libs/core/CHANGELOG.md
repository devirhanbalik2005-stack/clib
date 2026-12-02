# Changelog core

Format nach [Keep a Changelog](https://keepachangelog.com/de/1.1.0/).

## [0.1.0] – 2026-12-02

### Hinzugefügt

- `ClibStatus` mit festen Nummern (0, 1–11, 50–52, 100–105), `Clib_StatusName`,
  `Clib_StatusMessage`.
- `ClibAllocator`, Standard-Allokator, `Clib_GetDefaultAllocator`,
  `Clib_SetDefaultAllocator`, `Clib_GetDefaultAllocatorOutstanding`,
  `Clib_Allocate`, `Clib_AllocateArray`, `Clib_Reallocate`,
  `Clib_ReallocateArray`, `Clib_Deallocate`.
- `Clib_AddSize`, `Clib_MulSize` mit Überlaufprüfung.
- `Clib_GetVersion`, `Clib_GetVersionNumber`.
- `CLIB_DEPRECATED`; erzeugte Header `clib/core_export.h` und `clib/core_version.h`.
- `library.json` (Schema v2) mit 14 Funktionen und 2 Typen.
