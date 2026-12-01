/* Selbsttest: alle Pruefmakros muessen bei korrekten Werten bestehen. */
#include "clib_test.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>

CLIB_TEST(expect_true_and_false_pass)
{
    CLIB_EXPECT_TRUE(1 == 1);
    CLIB_EXPECT_FALSE(1 == 2);
}

CLIB_TEST(expect_int_passes)
{
    CLIB_EXPECT_EQ_INT(2 + 2, 4);
    CLIB_EXPECT_NE_INT(2 + 2, 5);
    CLIB_EXPECT_EQ_INT(INT_MIN, INT_MIN);
    CLIB_EXPECT_EQ_INT(LLONG_MAX, LLONG_MAX);
}

CLIB_TEST(expect_uint_passes)
{
    CLIB_EXPECT_EQ_UINT(sizeof(int32_t), 4u);
    CLIB_EXPECT_EQ_UINT(SIZE_MAX, SIZE_MAX);
}

CLIB_TEST(expect_near_passes)
{
    CLIB_EXPECT_NEAR(0.1 + 0.2, 0.3, 1e-12);
    CLIB_EXPECT_NEAR(sqrt(2.0) * sqrt(2.0), 2.0, 1e-12);
    CLIB_EXPECT_NEAR(nan(""), nan(""), 0.0); /* NaN gilt als gleich NaN */
}

CLIB_TEST(expect_str_and_mem_pass)
{
    const unsigned char a[4] = {1, 2, 3, 4};
    const unsigned char b[4] = {1, 2, 3, 4};

    CLIB_EXPECT_EQ_STR("clib", "clib");
    CLIB_EXPECT_EQ_STR((const char *)NULL, (const char *)NULL);
    CLIB_EXPECT_EQ_MEM(a, b, sizeof a);
    CLIB_EXPECT_EQ_MEM(NULL, NULL, 0); /* Laenge 0 ist immer gleich */
}

CLIB_TEST(expect_pointers_pass)
{
    int value = 7;

    CLIB_EXPECT_NULL(NULL);
    CLIB_EXPECT_NOT_NULL(&value);
}

CLIB_TEST(assert_continues_on_success)
{
    int reached = 0;

    CLIB_ASSERT_TRUE(1);
    CLIB_ASSERT_EQ_INT(3, 3);
    CLIB_ASSERT_EQ_UINT(3u, 3u);
    CLIB_ASSERT_NOT_NULL(&reached);
    reached = 1;
    CLIB_EXPECT_EQ_INT(reached, 1);
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(expect_true_and_false_pass),
    CLIB_TEST_ENTRY(expect_int_passes),
    CLIB_TEST_ENTRY(expect_uint_passes),
    CLIB_TEST_ENTRY(expect_near_passes),
    CLIB_TEST_ENTRY(expect_str_and_mem_pass),
    CLIB_TEST_ENTRY(expect_pointers_pass),
    CLIB_TEST_ENTRY(assert_continues_on_success)
)
