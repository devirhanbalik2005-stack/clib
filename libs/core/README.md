# core

Gemeinsame Grundlage aller clib-Bibliotheken. Hängt von keiner anderen
clib-Bibliothek ab. Version 0.1.0.

| Header | Inhalt |
| --- | --- |
| `clib/core.h` | Sammel-Header |
| `clib/core/status.h` | `ClibStatus`, `Clib_StatusName`, `Clib_StatusMessage` |
| `clib/core/allocator.h` | `ClibAllocator`, `Clib_Allocate`, `Clib_AllocateArray`, `Clib_Reallocate`, `Clib_ReallocateArray`, `Clib_Deallocate`, Standard-Allokator |
| `clib/core/checked.h` | `Clib_AddSize`, `Clib_MulSize` |
| `clib/core/version.h` | `Clib_GetVersion`, `Clib_GetVersionNumber` |
| `clib/core/export.h` | `CLIB_DEPRECATED` |
| `clib/core_export.h` (erzeugt) | `CLIB_CORE_API` |
| `clib/core_version.h` (erzeugt) | `CLIB_CORE_VERSION_*` |

## Beispiel

```c
#include "clib/core.h"

int *numbers = NULL;
void *block = NULL;
ClibStatus status = Clib_AllocateArray(NULL, 100, sizeof(int), &block);
if (status != CLIB_OK)
{
    fprintf(stderr, "%s\n", Clib_StatusMessage(status));
    return 1;
}
numbers = block;
/* ... */
Clib_Deallocate(NULL, numbers);
```

Vollständige Beispiele: `examples/allocator_basics.c`, `examples/status_and_checks.c`
(beide laufen als Test).

## Regeln

- `NULL` als Allokator bedeutet immer den Standard-Allokator (malloc/realloc/free).
- Größe 0 wird abgelehnt; `Clib_AllocateArray`/`Clib_ReallocateArray` prüfen
  `count * element_size` auf Überlauf.
- Bei Fehler bleiben Ausgaben bzw. der alte Block unverändert gültig.
- `Clib_SetDefaultAllocator` nur am Programmstart und ohne offene Blöcke. Mit
  der Build-Option `CLIB_ALLOCATOR_TRACKING` (in allen Presets an) wird das
  erzwungen; ohne sie schreibt core beim Allozieren keinen globalen Zustand.
- Nur `src/allocator.c` ruft `malloc`, `realloc`, `free` (geprüft von `clib_meta`).

## Grenzen

- Die Zählung offener Blöcke (`CLIB_ALLOCATOR_TRACKING`) ist nicht thread-sicher
  und für Test- und Debug-Builds gedacht (TD-29).
- Eigene Allokatoren müssen Speicher liefern, der für jeden Grundtyp ausgerichtet
  ist; core prüft das nicht.
