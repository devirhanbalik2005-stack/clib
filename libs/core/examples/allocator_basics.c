/*
 * Beispiel: Speicher ueber ClibAllocator holen, vergroessern und freigeben.
 * Zeigt auch, wie Fehlercodes ausgewertet werden.
 */
#include <stdio.h>
#include <string.h>

#include "clib/core.h"

/* Ein eigener Allokator, der nur zaehlt und an den Standard weiterreicht. */
typedef struct CountingContext
{
    size_t calls;
} CountingContext;

static void *counting_allocate(void *context, size_t size)
{
    const ClibAllocator *base = Clib_GetDefaultAllocator();
    ((CountingContext *)context)->calls++;
    return base->allocate(base->context, size);
}

static void *counting_reallocate(void *context, void *block, size_t new_size)
{
    const ClibAllocator *base = Clib_GetDefaultAllocator();
    ((CountingContext *)context)->calls++;
    return base->reallocate(base->context, block, new_size);
}

static void counting_deallocate(void *context, void *block)
{
    const ClibAllocator *base = Clib_GetDefaultAllocator();
    ((CountingContext *)context)->calls++;
    base->deallocate(base->context, block);
}

int main(void)
{
    CountingContext counter = {0};
    ClibAllocator counting = {counting_allocate, counting_reallocate, counting_deallocate, NULL};
    int *numbers = NULL;
    void *block = NULL;
    ClibStatus status;
    size_t i;

    counting.context = &counter;

    /* 1. Array mit Ueberlaufpruefung holen (eigener Allokator). */
    status = Clib_AllocateArray(&counting, 4, sizeof(int), &block);
    if (status != CLIB_OK)
    {
        printf("Fehler: %s (%s)\n", Clib_StatusName(status), Clib_StatusMessage(status));
        return 1;
    }
    numbers = (int *)block;
    for (i = 0; i < 4; i++)
    {
        numbers[i] = (int)(i * 10);
    }

    /* 2. Auf 8 Elemente vergroessern; bei Fehler bliebe der alte Block gueltig. */
    status = Clib_ReallocateArray(&counting, &block, 8, sizeof(int));
    if (status != CLIB_OK)
    {
        Clib_Deallocate(&counting, block);
        return 1;
    }
    numbers = (int *)block;
    printf("numbers[3] = %d nach Vergroesserung\n", numbers[3]);

    /* 3. Freigeben mit demselben Allokator. */
    Clib_Deallocate(&counting, block);
    printf("Aufrufe des eigenen Allokators: %zu\n", counter.calls);

    /* 4. Standard-Allokator (NULL) und ein absichtlich ungueltiger Aufruf. */
    status = Clib_Allocate(NULL, 0, &block);
    printf("Groesse 0: %s\n", Clib_StatusName(status));
    if (status != CLIB_ERR_INVALID_ARG || counter.calls != 3)
    {
        return 1;
    }

    status = Clib_Allocate(NULL, 32, &block);
    if (status == CLIB_OK)
    {
        memset(block, 0, 32);
        status = Clib_Reallocate(NULL, &block, 64);
        Clib_Deallocate(NULL, block);
    }
    return status == CLIB_OK ? 0 : 1;
}
