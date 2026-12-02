/**
 * @file allocator.h
 * @brief Zentrale Speicherverwaltung aller clib-Bibliotheken (ClibAllocator).
 *
 * Jede Allokation in clib laeuft ueber einen ClibAllocator. Ein Allokator ist
 * ein Satz aus drei Funktionen und einem Kontextzeiger. Wo eine Funktion einen
 * Allokator erwartet, bedeutet NULL immer "Standard-Allokator".
 *
 * Anforderungen an eigene Allokatoren:
 * - allocate/reallocate liefern Speicher, der fuer jeden Grundtyp ausgerichtet
 *   ist (wie malloc), oder NULL bei Fehler.
 * - reallocate laesst den alten Block bei Fehler unveraendert gueltig.
 * - deallocate akzeptiert jeden von allocate/reallocate gelieferten Block.
 * - Groesse 0 wird nie angefordert (clib prueft das vorher).
 *
 * Standard-Allokator: Nur Clib_SetDefaultAllocator darf ihn tauschen, und nur,
 * solange kein Block des bisherigen Standard-Allokators mehr offen ist. Der
 * Aufruf gehoert an den Programmstart und darf nicht parallel zu anderen
 * clib-Aufrufen laufen. Mit der Build-Option CLIB_ALLOCATOR_TRACKING (Test- und
 * Debug-Builds) zaehlt core die offenen Bloecke und lehnt einen Tausch bei
 * offenen Bloecken mit CLIB_ERR_STATE ab. Diese Zaehlung ist nicht
 * thread-sicher; ohne die Option schreibt core beim Allozieren keinen globalen
 * Zustand.
 */
#ifndef CLIB_CORE_ALLOCATOR_H
#define CLIB_CORE_ALLOCATOR_H

#include <stddef.h>

#include "clib/core/export.h"
#include "clib/core/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Satz von Speicherfunktionen mit Kontext. */
typedef struct ClibAllocator
{
    /** Holt @p size Bytes (size > 0); NULL bei Fehler. */
    void *(*allocate)(void *context, size_t size);
    /** Vergroessert/verkleinert @p block auf @p new_size (> 0); NULL bei Fehler, alter Block bleibt gueltig. */
    void *(*reallocate)(void *context, void *block, size_t new_size);
    /** Gibt @p block frei (nie NULL). */
    void (*deallocate)(void *context, void *block);
    /** Beliebiger Zeiger, wird an alle drei Funktionen durchgereicht. */
    void *context;
} ClibAllocator;

/**
 * @brief    Liefert den aktuellen Standard-Allokator.
 * @return   Zeiger auf den Standard-Allokator; nie NULL. Gueltig bis zum
 *           naechsten erfolgreichen Clib_SetDefaultAllocator.
 * @ownership borrowed
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API const ClibAllocator *Clib_GetDefaultAllocator(void);

/**
 * @brief    Ersetzt den Standard-Allokator oder setzt ihn auf malloc/realloc/free zurueck.
 * @param[in] allocator  Neuer Allokator (wird kopiert) oder NULL fuer den
 *                       eingebauten Allokator auf Basis von malloc.
 * @return   CLIB_OK; CLIB_ERR_INVALID_ARG, wenn eine der drei Funktionen fehlt;
 *           CLIB_ERR_STATE, wenn mit CLIB_ALLOCATOR_TRACKING noch Bloecke des
 *           bisherigen Standard-Allokators offen sind.
 * @pre      Kein Block des bisherigen Standard-Allokators ist offen; kein
 *           anderer Thread nutzt clib gleichzeitig.
 * @post     Bei Fehler bleibt der bisherige Allokator aktiv.
 * @ownership none (der Kontext muss gueltig bleiben, solange der Allokator aktiv ist)
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_SetDefaultAllocator(const ClibAllocator *allocator);

/**
 * @brief    Anzahl der offenen Bloecke des Standard-Allokators (nur mit CLIB_ALLOCATOR_TRACKING).
 * @param[out] out_count  Anzahl offener Bloecke.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_UNSUPPORTED, wenn core ohne
 *           CLIB_ALLOCATOR_TRACKING gebaut wurde (out_count bleibt dann unveraendert).
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_GetDefaultAllocatorOutstanding(size_t *out_count);

/**
 * @brief    Holt einen Speicherblock.
 * @param[in]  allocator  Allokator oder NULL fuer den Standard-Allokator.
 * @param[in]  size       Groesse in Bytes, > 0.
 * @param[out] out_block  Erhaelt den Block; bei Fehler NULL.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG (out_block NULL); CLIB_ERR_INVALID_ARG
 *           (size 0 oder unvollstaendiger Allokator); CLIB_ERR_NO_MEMORY.
 * @ownership transfer (der Aufrufer gibt den Block mit Clib_Deallocate frei,
 *           mit demselben Allokator)
 * @complexity wie der Allokator
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_Allocate(const ClibAllocator *allocator, size_t size,
                                       void **out_block);

/**
 * @brief    Holt Speicher fuer @p count Elemente mit Ueberlaufpruefung.
 * @param[in]  allocator     Allokator oder NULL fuer den Standard-Allokator.
 * @param[in]  count         Anzahl Elemente, > 0.
 * @param[in]  element_size  Groesse eines Elements in Bytes, > 0.
 * @param[out] out_block     Erhaelt den Block; bei Fehler NULL.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_INVALID_ARG (count oder
 *           element_size 0); CLIB_ERR_OVERFLOW (count * element_size passt
 *           nicht in size_t); CLIB_ERR_NO_MEMORY.
 * @ownership transfer
 * @complexity wie der Allokator
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_AllocateArray(const ClibAllocator *allocator, size_t count,
                                            size_t element_size, void **out_block);

/**
 * @brief    Aendert die Groesse eines Blocks.
 * @param[in]     allocator     Allokator, mit dem der Block geholt wurde, oder NULL.
 * @param[in,out] in_out_block  Zeiger auf den Block; *in_out_block == NULL
 *                              holt einen neuen Block. Bei Erfolg der neue Block.
 * @param[in]     new_size      Neue Groesse in Bytes, > 0.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_INVALID_ARG; CLIB_ERR_NO_MEMORY.
 * @post     Bei Fehler bleibt *in_out_block unveraendert und gueltig.
 * @ownership transfer
 * @complexity wie der Allokator
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_Reallocate(const ClibAllocator *allocator, void **in_out_block,
                                         size_t new_size);

/**
 * @brief    Aendert die Groesse eines Blocks auf @p count Elemente mit Ueberlaufpruefung.
 * @param[in]     allocator     Allokator, mit dem der Block geholt wurde, oder NULL.
 * @param[in,out] in_out_block  Zeiger auf den Block (oder auf NULL fuer einen neuen).
 * @param[in]     count         Anzahl Elemente, > 0.
 * @param[in]     element_size  Groesse eines Elements in Bytes, > 0.
 * @return   CLIB_OK; CLIB_ERR_NULL_ARG; CLIB_ERR_INVALID_ARG; CLIB_ERR_OVERFLOW;
 *           CLIB_ERR_NO_MEMORY.
 * @post     Bei Fehler bleibt *in_out_block unveraendert und gueltig.
 * @ownership transfer
 * @complexity wie der Allokator
 * @since    0.1.0
 */
CLIB_CORE_API ClibStatus Clib_ReallocateArray(const ClibAllocator *allocator,
                                              void **in_out_block, size_t count,
                                              size_t element_size);

/**
 * @brief    Gibt einen Block frei.
 * @param[in] allocator  Allokator, mit dem der Block geholt wurde, oder NULL.
 * @param[in] block      Block oder NULL (dann geschieht nichts).
 * @pre      block stammt von genau diesem Allokator und wurde noch nicht freigegeben.
 * @ownership transfer (der Block gehoert danach niemandem mehr)
 * @complexity wie der Allokator
 * @since    0.1.0
 */
CLIB_CORE_API void Clib_Deallocate(const ClibAllocator *allocator, void *block);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_CORE_ALLOCATOR_H */
