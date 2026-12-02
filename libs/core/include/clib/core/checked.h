/**
 * @file checked.h
 * @brief Groessenberechnungen mit Ueberlaufpruefung.
 */
#ifndef CLIB_CORE_CHECKED_H
#define CLIB_CORE_CHECKED_H

#include <stddef.h>

#include "clib/core/export.h"
#include "clib/core/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief    Addiert zwei Groessen und meldet einen Ueberlauf.
 * @param[in]  a       Erster Summand.
 * @param[in]  b       Zweiter Summand.
 * @param[out] out_sum Summe; bei Fehler unveraendert.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_OVERFLOW (a + b > SIZE_MAX).
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_AddSize(size_t a, size_t b, size_t *out_sum);

/**
 * @brief    Multipliziert zwei Groessen und meldet einen Ueberlauf.
 * @param[in]  a           Erster Faktor.
 * @param[in]  b           Zweiter Faktor.
 * @param[out] out_product Produkt; bei Fehler unveraendert.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_OVERFLOW (a * b > SIZE_MAX).
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_MulSize(size_t a, size_t b, size_t *out_product);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_CORE_CHECKED_H */
