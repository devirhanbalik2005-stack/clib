#include <stdint.h>
#include <string.h>

#include "clib/core/allocator.h"
#include "clib_test.h"
#include "clib_test_core.h"

/* ---- eigener Allokator ------------------------------------------------- */

CLIB_TEST(allocate_and_free)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = (void *)&t;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(&a, 32, &block), CLIB_OK);
    CLIB_ASSERT_NOT_NULL(block);
    memset(block, 1, 32);
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 32);
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(allocate_rejects_bad_arguments)
{
    ClibTestAllocator t;
    ClibAllocator a;
    ClibAllocator incomplete;
    void *block = (void *)&t;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_EXPECT_EQ_INT(Clib_Allocate(&a, 8, NULL), CLIB_ERR_NULL_ARG);
    CLIB_EXPECT_EQ_INT(Clib_Allocate(&a, 0, &block), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_NULL(block);

    incomplete = a;
    incomplete.reallocate = NULL;
    block = (void *)&t;
    CLIB_EXPECT_EQ_INT(Clib_Allocate(&incomplete, 8, &block), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_NULL(block);
    CLIB_EXPECT_EQ_UINT(t.allocations, 0);
}

CLIB_TEST(allocate_reports_no_memory)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = (void *)&t;

    clib_test_allocator_init_failing(&t, 0);
    a = clib_test_as_allocator(&t);
    CLIB_EXPECT_EQ_INT(Clib_Allocate(&a, 8, &block), CLIB_ERR_NO_MEMORY);
    CLIB_EXPECT_NULL(block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(allocate_array_checks_overflow)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = NULL;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_EXPECT_EQ_INT(Clib_AllocateArray(&a, SIZE_MAX / 2 + 1, 2, &block), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_NULL(block);
    CLIB_EXPECT_EQ_INT(Clib_AllocateArray(&a, 0, 4, &block), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_EQ_INT(Clib_AllocateArray(&a, 4, 0, &block), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_EQ_INT(Clib_AllocateArray(&a, 4, 8, NULL), CLIB_ERR_NULL_ARG);
    CLIB_EXPECT_EQ_UINT(t.allocations, 0);

    CLIB_ASSERT_EQ_INT(Clib_AllocateArray(&a, 10, sizeof(int), &block), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 10 * sizeof(int));
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(reallocate_keeps_content)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = NULL;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(&a, 4, &block), CLIB_OK);
    memcpy(block, "abc", 4);
    CLIB_ASSERT_EQ_INT(Clib_Reallocate(&a, &block, 100), CLIB_OK);
    CLIB_EXPECT_EQ_STR((const char *)block, "abc");
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 100);
    CLIB_ASSERT_EQ_INT(Clib_ReallocateArray(&a, &block, 3, 2), CLIB_OK);
    CLIB_EXPECT_EQ_MEM(block, "abc", 4);
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 6);
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(reallocate_null_block_allocates)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = NULL;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_ASSERT_EQ_INT(Clib_Reallocate(&a, &block, 16), CLIB_OK);
    CLIB_ASSERT_NOT_NULL(block);
    CLIB_EXPECT_EQ_UINT(t.allocations, 1);
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(reallocate_failure_keeps_block)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = NULL;
    void *before;

    clib_test_allocator_init_failing(&t, 1);
    a = clib_test_as_allocator(&t);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(&a, 4, &block), CLIB_OK);
    memcpy(block, "xyz", 4);
    before = block;
    CLIB_EXPECT_EQ_INT(Clib_Reallocate(&a, &block, 64), CLIB_ERR_NO_MEMORY);
    CLIB_EXPECT_TRUE(block == before);
    CLIB_EXPECT_EQ_STR((const char *)block, "xyz");
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(reallocate_rejects_bad_arguments)
{
    ClibTestAllocator t;
    ClibAllocator a;
    void *block = NULL;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    CLIB_EXPECT_EQ_INT(Clib_Reallocate(&a, NULL, 8), CLIB_ERR_NULL_ARG);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(&a, 8, &block), CLIB_OK);
    CLIB_EXPECT_EQ_INT(Clib_Reallocate(&a, &block, 0), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_NOT_NULL(block);
    CLIB_EXPECT_EQ_INT(Clib_ReallocateArray(&a, &block, SIZE_MAX, 2), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_INT(Clib_ReallocateArray(&a, &block, 0, 2), CLIB_ERR_INVALID_ARG);
    CLIB_EXPECT_EQ_INT(Clib_ReallocateArray(&a, NULL, 1, 2), CLIB_ERR_NULL_ARG);
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 8);
    Clib_Deallocate(&a, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
}

CLIB_TEST(deallocate_null_is_noop)
{
    ClibTestAllocator t;
    ClibAllocator a;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    Clib_Deallocate(&a, NULL);
    Clib_Deallocate(NULL, NULL);
    CLIB_EXPECT_EQ_UINT(t.deallocations, 0);
}

CLIB_TEST(every_allocation_failure_is_reported)
{
    /* Fehlerinjektion: jede Position einer Folge von Allokationen scheitert einmal. */
    size_t fail_at;

    for (fail_at = 0; fail_at < 4; fail_at++)
    {
        ClibTestAllocator t;
        ClibAllocator a;
        void *blocks[4] = {NULL, NULL, NULL, NULL};
        size_t i;
        size_t ok = 0;

        clib_test_allocator_init_failing(&t, fail_at);
        a = clib_test_as_allocator(&t);
        for (i = 0; i < 4; i++)
        {
            if (Clib_Allocate(&a, 8 + i, &blocks[i]) == CLIB_OK)
            {
                ok++;
            }
            else
            {
                CLIB_EXPECT_NULL(blocks[i]);
            }
        }
        CLIB_EXPECT_EQ_UINT(ok, fail_at);
        for (i = 0; i < 4; i++)
        {
            Clib_Deallocate(&a, blocks[i]);
        }
        CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));
    }
}

/* ---- Standard-Allokator -------------------------------------------------- */

CLIB_TEST(default_allocator_works)
{
    const ClibAllocator *d = Clib_GetDefaultAllocator();
    void *block = NULL;

    CLIB_ASSERT_NOT_NULL(d);
    CLIB_EXPECT_TRUE(d->allocate != NULL);
    CLIB_EXPECT_TRUE(d->reallocate != NULL);
    CLIB_EXPECT_TRUE(d->deallocate != NULL);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(NULL, 64, &block), CLIB_OK);
    CLIB_ASSERT_EQ_INT(Clib_Reallocate(NULL, &block, 128), CLIB_OK);
    memset(block, 0x5A, 128);
    Clib_Deallocate(NULL, block);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(d, 16, &block), CLIB_OK); /* expliziter Standard */
    Clib_Deallocate(d, block);
}

CLIB_TEST(set_default_validates_and_replaces)
{
    ClibTestAllocator t;
    ClibAllocator a;
    ClibAllocator incomplete;
    void *block = NULL;

    clib_test_allocator_init(&t);
    a = clib_test_as_allocator(&t);
    incomplete = a;
    incomplete.deallocate = NULL;
    CLIB_EXPECT_EQ_INT(Clib_SetDefaultAllocator(&incomplete), CLIB_ERR_INVALID_ARG);

    CLIB_ASSERT_EQ_INT(Clib_SetDefaultAllocator(&a), CLIB_OK);
    CLIB_ASSERT_EQ_INT(Clib_Allocate(NULL, 24, &block), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(t.live_bytes, 24); /* NULL nutzt jetzt den Test-Allokator */
    Clib_Deallocate(NULL, block);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&t));

    CLIB_EXPECT_EQ_INT(Clib_SetDefaultAllocator(NULL), CLIB_OK); /* zurueck auf malloc */
    CLIB_ASSERT_EQ_INT(Clib_Allocate(NULL, 24, &block), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(t.allocations, 1); /* Test-Allokator nicht mehr beteiligt */
    Clib_Deallocate(NULL, block);
}

CLIB_TEST(tracking_blocks_switch_with_open_blocks)
{
    size_t outstanding = 99;
    ClibStatus status = Clib_GetDefaultAllocatorOutstanding(&outstanding);
    void *block = NULL;

    CLIB_EXPECT_EQ_INT(Clib_GetDefaultAllocatorOutstanding(NULL), CLIB_ERR_NULL_ARG);
    if (status == CLIB_ERR_UNSUPPORTED)
    {
        CLIB_EXPECT_EQ_UINT(outstanding, 99); /* ohne CLIB_ALLOCATOR_TRACKING */
        return;
    }
    CLIB_ASSERT_EQ_INT(status, CLIB_OK);
    CLIB_EXPECT_EQ_UINT(outstanding, 0);

    CLIB_ASSERT_EQ_INT(Clib_Allocate(NULL, 8, &block), CLIB_OK);
    CLIB_ASSERT_EQ_INT(Clib_GetDefaultAllocatorOutstanding(&outstanding), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(outstanding, 1);
    CLIB_EXPECT_EQ_INT(Clib_SetDefaultAllocator(NULL), CLIB_ERR_STATE);

    Clib_Deallocate(NULL, block);
    CLIB_ASSERT_EQ_INT(Clib_GetDefaultAllocatorOutstanding(&outstanding), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(outstanding, 0);
    CLIB_EXPECT_EQ_INT(Clib_SetDefaultAllocator(NULL), CLIB_OK);
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(allocate_and_free),
    CLIB_TEST_ENTRY(allocate_rejects_bad_arguments),
    CLIB_TEST_ENTRY(allocate_reports_no_memory),
    CLIB_TEST_ENTRY(allocate_array_checks_overflow),
    CLIB_TEST_ENTRY(reallocate_keeps_content),
    CLIB_TEST_ENTRY(reallocate_null_block_allocates),
    CLIB_TEST_ENTRY(reallocate_failure_keeps_block),
    CLIB_TEST_ENTRY(reallocate_rejects_bad_arguments),
    CLIB_TEST_ENTRY(deallocate_null_is_noop),
    CLIB_TEST_ENTRY(every_allocation_failure_is_reported),
    CLIB_TEST_ENTRY(default_allocator_works),
    CLIB_TEST_ENTRY(set_default_validates_and_replaces),
    CLIB_TEST_ENTRY(tracking_blocks_switch_with_open_blocks)
)
