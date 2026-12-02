/**
 * @file core.h
 * @brief Sammel-Header der Bibliothek core.
 *
 * core ist die gemeinsame Grundlage aller clib-Bibliotheken: Statuscodes,
 * zentrale Speicherverwaltung (ClibAllocator), Ueberlaufpruefung, Version
 * und Export-Makros. core haengt von keiner anderen clib-Bibliothek ab.
 */
#ifndef CLIB_CORE_H
#define CLIB_CORE_H

#include "clib/core/export.h"
#include "clib/core/status.h"
#include "clib/core/allocator.h"
#include "clib/core/checked.h"
#include "clib/core/version.h"

#endif /* CLIB_CORE_H */
