/**
 * @file selftest.h
 * @brief Testbibliothek fuer den Selbsttest des Build-Systems (keine clib-API).
 */
#ifndef CLIB_SELFTEST_H
#define CLIB_SELFTEST_H

#include "clib/selftest_version.h"

/* Vorlaeufiges Export-Makro. In AP 2 ersetzt durch CLIB_API aus core. */
#if defined(CLIB_SHARED)
#  if defined(_WIN32)
#    if defined(CLIB_BUILDING_SELFTEST)
#      define CLIB_SELFTEST_API __declspec(dllexport)
#    else
#      define CLIB_SELFTEST_API __declspec(dllimport)
#    endif
#  else
#    define CLIB_SELFTEST_API __attribute__((visibility("default")))
#  endif
#else
#  define CLIB_SELFTEST_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Addiert zwei Zahlen (Pruefung des Linkens). */
CLIB_SELFTEST_API int ClibSelftest_Add(int a, int b);

/** @brief Versionstext der Bibliothek, aus dem erzeugten Versions-Header. */
CLIB_SELFTEST_API const char *ClibSelftest_GetVersion(void);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_SELFTEST_H */
