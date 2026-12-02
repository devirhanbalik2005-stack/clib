#include <stdint.h>

#include "clib/core/checked.h"
#include "clib_test.h"

CLIB_TEST(add_normal_and_limits)
{
    size_t out = 7;

    CLIB_EXPECT_EQ_INT(Clib_AddSize(2, 3, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, 5);
    CLIB_EXPECT_EQ_INT(Clib_AddSize(0, 0, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, 0);
    CLIB_EXPECT_EQ_INT(Clib_AddSize(SIZE_MAX - 1, 1, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, SIZE_MAX);
}

CLIB_TEST(add_overflow_leaves_output)
{
    size_t out = 42;

    CLIB_EXPECT_EQ_INT(Clib_AddSize(SIZE_MAX, 1, &out), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_INT(Clib_AddSize(1, SIZE_MAX, &out), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_INT(Clib_AddSize(SIZE_MAX / 2 + 1, SIZE_MAX / 2 + 1, &out), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_UINT(out, 42);
}

CLIB_TEST(mul_normal_and_limits)
{
    size_t out = 7;

    CLIB_EXPECT_EQ_INT(Clib_MulSize(6, 7, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, 42);
    CLIB_EXPECT_EQ_INT(Clib_MulSize(0, SIZE_MAX, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, 0);
    CLIB_EXPECT_EQ_INT(Clib_MulSize(SIZE_MAX, 0, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, 0);
    CLIB_EXPECT_EQ_INT(Clib_MulSize(SIZE_MAX, 1, &out), CLIB_OK);
    CLIB_EXPECT_EQ_UINT(out, SIZE_MAX);
}

CLIB_TEST(mul_overflow_leaves_output)
{
    size_t out = 42;

    CLIB_EXPECT_EQ_INT(Clib_MulSize(SIZE_MAX, 2, &out), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_INT(Clib_MulSize(SIZE_MAX / 2 + 1, 2, &out), CLIB_ERR_OVERFLOW);
    CLIB_EXPECT_EQ_UINT(out, 42);
}

CLIB_TEST(null_output_is_rejected)
{
    CLIB_EXPECT_EQ_INT(Clib_AddSize(1, 2, NULL), CLIB_ERR_NULL_ARG);
    CLIB_EXPECT_EQ_INT(Clib_MulSize(1, 2, NULL), CLIB_ERR_NULL_ARG);
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(add_normal_and_limits),
    CLIB_TEST_ENTRY(add_overflow_leaves_output),
    CLIB_TEST_ENTRY(mul_normal_and_limits),
    CLIB_TEST_ENTRY(mul_overflow_leaves_output),
    CLIB_TEST_ENTRY(null_output_is_rejected)
)
