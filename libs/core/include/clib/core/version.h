/**
 * @file version.h
 * @brief Version der Bibliothek core zur Laufzeit.
 *
 * Die Versionsmakros (CLIB_CORE_VERSION_MAJOR usw.) stehen in dem von CMake
 * erzeugten Header clib/core_version.h. Die Funktionen hier liefern die
 * Version der tatsaechlich gelinkten Bibliothek; ein Vergleich mit den Makros
 * deckt auf, wenn Header und Bibliothek nicht zusammenpassen.
 */
#ifndef CLIB_CORE_VERSION_H
#define CLIB_CORE_VERSION_H

#include "clib/core/export.h"
#include "clib/core_version.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief    Versionstext der gelinkten Bibliothek core, z. B. "0.1.0".
 * @return   Statische Zeichenkette; nie NULL.
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API const char *Clib_GetVersion(void);

/**
 * @brief    Version der gelinkten Bibliothek core als Zahl.
 * @return   MAJOR * 10000 + MINOR * 100 + PATCH, z. B. 100 fuer 0.1.0.
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API long Clib_GetVersionNumber(void);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_CORE_VERSION_H */
