/**
 * @file clib_test_alloc.h
 * @brief Test-Allokatoren: zaehlend (Leckerkennung) und gezielt fehlschlagend.
 *
 * Die drei Funktionszeiger und der Kontext entsprechen genau dem geplanten
 * ClibAllocator aus core (AP 2). Bis dahin ist dies eine eigenstaendige
 * Schnittstelle; in AP 2 wird ClibTestAllocator.base zu einem ClibAllocator.
 *
 * Jeder Block bekommt einen kleinen Kopf mit Groesse und Kennung. Damit
 * erkennt der Allokator Lecks, doppelte Freigaben und fremde Zeiger.
 */
#ifndef CLIB_TEST_ALLOC_H
#define CLIB_TEST_ALLOC_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Vorlaeufig gleichen Aufbaus wie der geplante ClibAllocator. */
typedef struct ClibTestAllocatorInterface
{
    void *(*allocate)(void *context, size_t size);
    void *(*reallocate)(void *context, void *block, size_t new_size);
    void (*deallocate)(void *context, void *block);
    void *context;
} ClibTestAllocatorInterface;

#define CLIB_TEST_ALLOC_NEVER_FAIL ((size_t)-1)

typedef struct ClibTestAllocator
{
    ClibTestAllocatorInterface base; /**< an Bibliotheken uebergeben */

    size_t live_blocks;      /**< aktuell belegte Bloecke */
    size_t live_bytes;       /**< aktuell belegte Nutzbytes */
    size_t peak_bytes;       /**< Hoechststand von live_bytes */
    size_t allocations;      /**< erfolgreiche allocate-Aufrufe */
    size_t reallocations;    /**< erfolgreiche reallocate-Aufrufe */
    size_t deallocations;    /**< erfolgreiche deallocate-Aufrufe (ohne NULL) */
    size_t failed_requests;  /**< absichtlich abgelehnte Anfragen */
    size_t invalid_frees;    /**< doppelte oder fremde Freigaben */

    size_t fail_after;       /**< nach so vielen erfolgreichen Anfragen scheitern */
    size_t requests;         /**< bisher gezaehlte allocate/reallocate-Anfragen */

    void *live_list;         /**< intern: Liste der lebenden Bloecke */
} ClibTestAllocator;

/** Zaehlender Allokator, der nie absichtlich scheitert. */
void clib_test_allocator_init(ClibTestAllocator *allocator);

/**
 * Allokator, der die ersten @p succeed_count Anfragen (allocate und
 * reallocate) erfuellt und danach jede weitere ablehnt (NULL).
 * succeed_count = 0 laesst bereits die erste Anfrage scheitern.
 */
void clib_test_allocator_init_failing(ClibTestAllocator *allocator, size_t succeed_count);

/** true, wenn alle Bloecke zurueckgegeben wurden und keine Fehlbedienung auftrat. */
bool clib_test_allocator_is_clean(const ClibTestAllocator *allocator);

/** Gibt den Zustand auf stderr aus (fuer Fehlermeldungen in Tests). */
void clib_test_allocator_report(const ClibTestAllocator *allocator, const char *label);

/* Direkte Aufrufe ueber die Schnittstelle (fuer Tests des Allokators selbst). */
void *clib_test_allocate(ClibTestAllocator *allocator, size_t size);
void *clib_test_reallocate(ClibTestAllocator *allocator, void *block, size_t new_size);
void clib_test_deallocate(ClibTestAllocator *allocator, void *block);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_TEST_ALLOC_H */
