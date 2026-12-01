#include "clib_test_alloc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Jeder Block hat einen Kopf und haengt in einer doppelt verketteten Liste
 * lebender Bloecke. Vor jedem Zugriff auf einen Kopf wird geprueft, ob der
 * Zeiger in dieser Liste steht. So werden doppelte und fremde Freigaben
 * erkannt, ohne je freigegebenen Speicher zu lesen.
 */
typedef struct ClibTestBlockInfo
{
    size_t size;
    void *prev;
    void *next;
} ClibTestBlockInfo;

/* Die Union sorgt fuer die Ausrichtung des Nutzbereichs hinter dem Kopf. */
typedef union ClibTestBlockHeader
{
    ClibTestBlockInfo info;
    long double align_ld;
    long long align_ll;
    void *align_ptr;
    double align_d;
} ClibTestBlockHeader;

static ClibTestBlockHeader *header_of(void *block)
{
    return (ClibTestBlockHeader *)block - 1;
}

static bool is_live(const ClibTestAllocator *a, const void *block)
{
    const ClibTestBlockHeader *h = (const ClibTestBlockHeader *)a->live_list;

    while (h != NULL)
    {
        if ((const void *)(h + 1) == block)
        {
            return true;
        }
        h = (const ClibTestBlockHeader *)h->info.next;
    }
    return false;
}

static void link_block(ClibTestAllocator *a, ClibTestBlockHeader *h)
{
    h->info.prev = NULL;
    h->info.next = a->live_list;
    if (a->live_list != NULL)
    {
        ((ClibTestBlockHeader *)a->live_list)->info.prev = h;
    }
    a->live_list = h;
}

static void unlink_block(ClibTestAllocator *a, ClibTestBlockHeader *h)
{
    if (h->info.prev != NULL)
    {
        ((ClibTestBlockHeader *)h->info.prev)->info.next = h->info.next;
    }
    else
    {
        a->live_list = h->info.next;
    }
    if (h->info.next != NULL)
    {
        ((ClibTestBlockHeader *)h->info.next)->info.prev = h->info.prev;
    }
}

static bool may_succeed(ClibTestAllocator *a)
{
    if (a->fail_after != CLIB_TEST_ALLOC_NEVER_FAIL && a->requests >= a->fail_after)
    {
        a->failed_requests++;
        return false;
    }
    a->requests++;
    return true;
}

static void *new_block(ClibTestAllocator *a, size_t size)
{
    ClibTestBlockHeader *h;

    if (size > SIZE_MAX - sizeof(ClibTestBlockHeader))
    {
        return NULL;
    }
    h = (ClibTestBlockHeader *)malloc(sizeof(ClibTestBlockHeader) + size);
    if (h == NULL)
    {
        return NULL;
    }
    h->info.size = size;
    link_block(a, h);
    a->live_blocks++;
    a->live_bytes += size;
    if (a->live_bytes > a->peak_bytes)
    {
        a->peak_bytes = a->live_bytes;
    }
    /* Muster statt Nullen: Code darf sich nicht auf genullten Speicher verlassen. */
    memset(h + 1, 0xA5, size);
    return h + 1;
}

static void release_block(ClibTestAllocator *a, void *block)
{
    ClibTestBlockHeader *h = header_of(block);

    unlink_block(a, h);
    a->live_blocks--;
    a->live_bytes -= h->info.size;
    free(h);
}

static void *allocate_cb(void *context, size_t size)
{
    ClibTestAllocator *a = (ClibTestAllocator *)context;
    void *block;

    if (!may_succeed(a))
    {
        return NULL;
    }
    block = new_block(a, size);
    if (block != NULL)
    {
        a->allocations++;
    }
    return block;
}

static void deallocate_cb(void *context, void *block)
{
    ClibTestAllocator *a = (ClibTestAllocator *)context;

    if (block == NULL)
    {
        return;
    }
    if (!is_live(a, block))
    {
        a->invalid_frees++;
        fprintf(stderr, "    Test-Allokator: ungueltige oder doppelte Freigabe %p\n", block);
        return;
    }
    a->deallocations++;
    release_block(a, block);
}

static void *reallocate_cb(void *context, void *block, size_t new_size)
{
    ClibTestAllocator *a = (ClibTestAllocator *)context;
    void *fresh;
    size_t old_size;

    if (block == NULL)
    {
        return allocate_cb(context, new_size);
    }
    if (!is_live(a, block))
    {
        a->invalid_frees++;
        fprintf(stderr, "    Test-Allokator: reallocate mit ungueltigem Zeiger %p\n", block);
        return NULL;
    }
    if (!may_succeed(a))
    {
        return NULL; /* alter Block bleibt gueltig */
    }

    /* Immer neu holen und kopieren: deckt Code auf, der alte Zeiger weiterverwendet. */
    old_size = header_of(block)->info.size;
    fresh = new_block(a, new_size);
    if (fresh == NULL)
    {
        return NULL;
    }
    memcpy(fresh, block, old_size < new_size ? old_size : new_size);
    release_block(a, block);
    a->reallocations++;
    return fresh;
}

void clib_test_allocator_init(ClibTestAllocator *allocator)
{
    memset(allocator, 0, sizeof *allocator);
    allocator->base.allocate = allocate_cb;
    allocator->base.reallocate = reallocate_cb;
    allocator->base.deallocate = deallocate_cb;
    allocator->base.context = allocator;
    allocator->fail_after = CLIB_TEST_ALLOC_NEVER_FAIL;
    allocator->live_list = NULL;
}

void clib_test_allocator_init_failing(ClibTestAllocator *allocator, size_t succeed_count)
{
    clib_test_allocator_init(allocator);
    allocator->fail_after = succeed_count;
}

bool clib_test_allocator_is_clean(const ClibTestAllocator *allocator)
{
    return allocator->live_blocks == 0 && allocator->live_bytes == 0 &&
           allocator->invalid_frees == 0;
}

void clib_test_allocator_report(const ClibTestAllocator *allocator, const char *label)
{
    fprintf(stderr,
            "    %s: %zu Bloecke / %zu Bytes offen, %zu allocate, %zu reallocate, "
            "%zu deallocate, %zu abgelehnt, %zu ungueltige Freigaben\n",
            label ? label : "Test-Allokator", allocator->live_blocks, allocator->live_bytes,
            allocator->allocations, allocator->reallocations, allocator->deallocations,
            allocator->failed_requests, allocator->invalid_frees);
}

void *clib_test_allocate(ClibTestAllocator *allocator, size_t size)
{
    return allocator->base.allocate(allocator->base.context, size);
}

void *clib_test_reallocate(ClibTestAllocator *allocator, void *block, size_t new_size)
{
    return allocator->base.reallocate(allocator->base.context, block, new_size);
}

void clib_test_deallocate(ClibTestAllocator *allocator, void *block)
{
    allocator->base.deallocate(allocator->base.context, block);
}
