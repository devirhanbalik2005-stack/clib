/* Selbsttest der Test-Allokatoren. */
#include "clib_test.h"
#include "clib_test_alloc.h"

#include <stdint.h>
#include <string.h>

CLIB_TEST(counting_tracks_blocks_and_bytes)
{
    ClibTestAllocator a;
    void *p;
    void *q;

    clib_test_allocator_init(&a);
    p = clib_test_allocate(&a, 10);
    q = clib_test_allocate(&a, 30);
    CLIB_ASSERT_NOT_NULL(p);
    CLIB_ASSERT_NOT_NULL(q);
    CLIB_EXPECT_EQ_UINT(a.live_blocks, 2);
    CLIB_EXPECT_EQ_UINT(a.live_bytes, 40);
    CLIB_EXPECT_EQ_UINT(a.peak_bytes, 40);

    clib_test_deallocate(&a, p);
    clib_test_deallocate(&a, q);
    CLIB_EXPECT_EQ_UINT(a.allocations, 2);
    CLIB_EXPECT_EQ_UINT(a.deallocations, 2);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(leak_is_detected)
{
    ClibTestAllocator a;
    void *p;

    clib_test_allocator_init(&a);
    p = clib_test_allocate(&a, 8);
    CLIB_ASSERT_NOT_NULL(p);
    CLIB_EXPECT_FALSE(clib_test_allocator_is_clean(&a));
    clib_test_deallocate(&a, p);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(memory_is_aligned_and_usable)
{
    ClibTestAllocator a;
    double *d;

    clib_test_allocator_init(&a);
    d = (double *)clib_test_allocate(&a, 4 * sizeof(double));
    CLIB_ASSERT_NOT_NULL(d);
    CLIB_EXPECT_EQ_UINT((size_t)((uintptr_t)d % sizeof(double)), 0);
    d[0] = 1.5;
    d[3] = 2.5;
    CLIB_EXPECT_NEAR(d[0] + d[3], 4.0, 0.0);
    clib_test_deallocate(&a, d);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(failing_after_n_requests)
{
    ClibTestAllocator a;
    void *p1;
    void *p2;
    void *p3;

    clib_test_allocator_init_failing(&a, 2);
    p1 = clib_test_allocate(&a, 4);
    p2 = clib_test_allocate(&a, 4);
    p3 = clib_test_allocate(&a, 4);
    CLIB_EXPECT_NOT_NULL(p1);
    CLIB_EXPECT_NOT_NULL(p2);
    CLIB_EXPECT_NULL(p3);
    CLIB_EXPECT_EQ_UINT(a.failed_requests, 1);
    clib_test_deallocate(&a, p1);
    clib_test_deallocate(&a, p2);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(failing_immediately)
{
    ClibTestAllocator a;

    clib_test_allocator_init_failing(&a, 0);
    CLIB_EXPECT_NULL(clib_test_allocate(&a, 1));
    CLIB_EXPECT_EQ_UINT(a.failed_requests, 1);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(reallocate_keeps_content)
{
    ClibTestAllocator a;
    char *p;
    char *q;

    clib_test_allocator_init(&a);
    p = (char *)clib_test_allocate(&a, 6);
    CLIB_ASSERT_NOT_NULL(p);
    memcpy(p, "clib!", 6);
    q = (char *)clib_test_reallocate(&a, p, 64);
    CLIB_ASSERT_NOT_NULL(q);
    CLIB_EXPECT_EQ_STR(q, "clib!");
    CLIB_EXPECT_EQ_UINT(a.live_blocks, 1);
    CLIB_EXPECT_EQ_UINT(a.live_bytes, 64);
    CLIB_EXPECT_EQ_UINT(a.reallocations, 1);

    q = (char *)clib_test_reallocate(&a, q, 3); /* verkleinern */
    CLIB_ASSERT_NOT_NULL(q);
    CLIB_EXPECT_EQ_MEM(q, "cli", 3);
    clib_test_deallocate(&a, q);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(reallocate_failure_keeps_old_block)
{
    ClibTestAllocator a;
    char *p;

    clib_test_allocator_init_failing(&a, 1);
    p = (char *)clib_test_allocate(&a, 4);
    CLIB_ASSERT_NOT_NULL(p);
    memcpy(p, "abc", 4);
    CLIB_EXPECT_NULL(clib_test_reallocate(&a, p, 100));
    CLIB_EXPECT_EQ_STR(p, "abc"); /* alter Block unveraendert gueltig */
    CLIB_EXPECT_EQ_UINT(a.live_blocks, 1);
    clib_test_deallocate(&a, p);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(reallocate_null_allocates)
{
    ClibTestAllocator a;
    void *p;

    clib_test_allocator_init(&a);
    p = clib_test_reallocate(&a, NULL, 16);
    CLIB_ASSERT_NOT_NULL(p);
    CLIB_EXPECT_EQ_UINT(a.allocations, 1);
    clib_test_deallocate(&a, p);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(double_and_foreign_free_are_detected)
{
    ClibTestAllocator a;
    void *p;
    int local = 0;

    clib_test_allocator_init(&a);
    p = clib_test_allocate(&a, 8);
    CLIB_ASSERT_NOT_NULL(p);
    clib_test_deallocate(&a, p);
    clib_test_deallocate(&a, p);      /* doppelt: wird erkannt, nicht ausgefuehrt */
    clib_test_deallocate(&a, &local); /* fremd: wird erkannt, nicht ausgefuehrt */
    CLIB_EXPECT_EQ_UINT(a.invalid_frees, 2);
    CLIB_EXPECT_EQ_UINT(a.deallocations, 1);
    CLIB_EXPECT_FALSE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(free_null_is_noop)
{
    ClibTestAllocator a;

    clib_test_allocator_init(&a);
    clib_test_deallocate(&a, NULL);
    CLIB_EXPECT_EQ_UINT(a.deallocations, 0);
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
}

CLIB_TEST(many_blocks_any_order)
{
    ClibTestAllocator a;
    void *blocks[64];
    size_t i;

    clib_test_allocator_init(&a);
    for (i = 0; i < 64; i++)
    {
        blocks[i] = clib_test_allocate(&a, i + 1);
        CLIB_ASSERT_NOT_NULL(blocks[i]);
    }
    for (i = 0; i < 64; i += 2) /* erst gerade, dann ungerade Indizes */
    {
        clib_test_deallocate(&a, blocks[i]);
    }
    for (i = 1; i < 64; i += 2)
    {
        clib_test_deallocate(&a, blocks[i]);
    }
    CLIB_EXPECT_TRUE(clib_test_allocator_is_clean(&a));
    if (!clib_test_allocator_is_clean(&a))
    {
        clib_test_allocator_report(&a, "many_blocks_any_order");
    }
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(counting_tracks_blocks_and_bytes),
    CLIB_TEST_ENTRY(leak_is_detected),
    CLIB_TEST_ENTRY(memory_is_aligned_and_usable),
    CLIB_TEST_ENTRY(failing_after_n_requests),
    CLIB_TEST_ENTRY(failing_immediately),
    CLIB_TEST_ENTRY(reallocate_keeps_content),
    CLIB_TEST_ENTRY(reallocate_failure_keeps_old_block),
    CLIB_TEST_ENTRY(reallocate_null_allocates),
    CLIB_TEST_ENTRY(double_and_foreign_free_are_detected),
    CLIB_TEST_ENTRY(free_null_is_noop),
    CLIB_TEST_ENTRY(many_blocks_any_order)
)
