/**
 * @file clib_test_core.h
 * @brief Verbindet die Test-Allokatoren mit ClibAllocator aus core.
 *
 * Nur in Tests verwenden, die gegen clib::core linken. Der Aufbau von
 * ClibTestAllocatorInterface entspricht ClibAllocator Feld fuer Feld; die
 * Felder werden einzeln kopiert (kein Zeiger-Umdeuten zwischen Strukturen).
 */
#ifndef CLIB_TEST_CORE_H
#define CLIB_TEST_CORE_H

#include "clib/core/allocator.h"
#include "clib_test_alloc.h"

/** Liefert einen ClibAllocator, der ueber @p test_allocator zaehlt bzw. scheitert. */
static inline ClibAllocator clib_test_as_allocator(ClibTestAllocator *test_allocator)
{
    ClibAllocator allocator;

    allocator.allocate = test_allocator->base.allocate;
    allocator.reallocate = test_allocator->base.reallocate;
    allocator.deallocate = test_allocator->base.deallocate;
    allocator.context = test_allocator->base.context;
    return allocator;
}

#endif /* CLIB_TEST_CORE_H */
