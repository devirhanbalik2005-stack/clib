/* Testbibliothek fuer clib_meta (keine echte clib-Bibliothek). */
#ifndef CLIB_FIXTURE_H
#define CLIB_FIXTURE_H

#include <stddef.h>

#include "clib/core/status.h"

#ifndef CLIB_FIXTURE_API
#define CLIB_FIXTURE_API
#endif

/** Farben fuer die Enum-Pruefung. */
typedef enum FixtureColor
{
    FIXTURE_RED = 1,
    FIXTURE_GREEN = 2
} FixtureColor;

/** Punkt fuer die Feld-Pruefung. */
typedef struct FixturePoint
{
    int x;
    double y;
} FixturePoint;

/**
 * @brief Addiert zwei Zahlen.
 * @param[in] a Erster Summand.
 * @param[in] b Zweiter Summand.
 */
CLIB_FIXTURE_API int Fixture_Add(int a, int b);

/* normaler Kommentar, kein Doku-Kommentar */
CLIB_FIXTURE_API ClibStatus Fixture_Sum(const int values[], size_t count,
                                        long long *out_sum);

/** @brief Setzt einen Punkt auf null. */
CLIB_FIXTURE_API void Fixture_Reset(FixturePoint *point);

#endif
