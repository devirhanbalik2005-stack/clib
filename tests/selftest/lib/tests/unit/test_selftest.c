#include "clib_test.h"
#include "clib/selftest.h"

CLIB_TEST(add_links_and_works)
{
    CLIB_EXPECT_EQ_INT(ClibSelftest_Add(2, 3), 5);
    CLIB_EXPECT_EQ_INT(ClibSelftest_Add(-4, 4), 0);
}

CLIB_TEST(version_header_is_generated)
{
    CLIB_EXPECT_EQ_INT(CLIB_SELFTEST_VERSION_MAJOR, 0);
    CLIB_EXPECT_EQ_INT(CLIB_SELFTEST_VERSION_MINOR, 1);
    CLIB_EXPECT_EQ_INT(CLIB_SELFTEST_VERSION_PATCH, 2);
    CLIB_EXPECT_EQ_INT(CLIB_SELFTEST_VERSION_NUMBER, 102);
    CLIB_EXPECT_EQ_STR(ClibSelftest_GetVersion(), "0.1.2");
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(add_links_and_works),
    CLIB_TEST_ENTRY(version_header_is_generated)
)
