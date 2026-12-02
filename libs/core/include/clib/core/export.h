/**
 * @file export.h
 * @brief Gemeinsame Makros fuer oeffentliche Schnittstellen aller clib-Bibliotheken.
 *
 * Das Export-Makro selbst ist je Bibliothek eigen (CLIB_<MODUL>_API) und wird
 * von CMake in clib/<modul>_export.h erzeugt. Dieser Header ergaenzt Makros,
 * die alle Bibliotheken gleich verwenden.
 */
#ifndef CLIB_CORE_EXPORT_H
#define CLIB_CORE_EXPORT_H

#include "clib/core_export.h"

/**
 * @brief Markiert eine Funktion als veraltet; der Compiler warnt bei Nutzung.
 *
 * Veraltete Funktionen bleiben erhalten (siehe docs/MIGRATION.md). Die Meldung
 * nennt den Ersatz, z. B. CLIB_DEPRECATED("Sort_Quick verwenden").
 * Mit CLIB_NO_DEPRECATION_WARNINGS wird die Warnung abgeschaltet.
 */
#if defined(CLIB_NO_DEPRECATION_WARNINGS)
#  define CLIB_DEPRECATED(message)
#elif defined(_MSC_VER)
#  define CLIB_DEPRECATED(message) __declspec(deprecated(message))
#elif defined(__GNUC__) || defined(__clang__)
#  define CLIB_DEPRECATED(message) __attribute__((deprecated(message)))
#else
#  define CLIB_DEPRECATED(message)
#endif

#endif /* CLIB_CORE_EXPORT_H */
