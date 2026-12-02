#include <stdio.h>

#include "clib/core/version.h"
#include "clib_test.h"

CLIB_TEST(runtime_matches_header)
{
    char expected[32];

    snprintf(expected, sizeof expected, "%d.%d.%d", CLIB_CORE_VERSION_MAJOR,
             CLIB_CORE_VERSION_MINOR, CLIB_CORE_VERSION_PATCH);
    CLIB_EXPECT_EQ_STR(Clib_GetVersion(), expected);
    CLIB_EXPECT_EQ_STR(Clib_GetVersion(), CLIB_CORE_VERSION_STRING);
    CLIB_EXPECT_EQ_INT(Clib_GetVersionNumber(), CLIB_CORE_VERSION_NUMBER);
}

CLIB_TEST(number_encoding)
{
    CLIB_EXPECT_EQ_INT(Clib_GetVersionNumber(),
                       CLIB_CORE_VERSION_MAJOR * 10000 + CLIB_CORE_VERSION_MINOR * 100 +
                           CLIB_CORE_VERSION_PATCH);
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(runtime_matches_header),
    CLIB_TEST_ENTRY(number_encoding)
)
