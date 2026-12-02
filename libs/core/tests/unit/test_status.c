#include <string.h>

#include "clib/core/status.h"
#include "clib_test.h"

static const ClibStatus all_codes[] = {
    CLIB_OK, CLIB_ERR_NULL_ARG, CLIB_ERR_INVALID_ARG, CLIB_ERR_OUT_OF_RANGE,
    CLIB_ERR_NO_MEMORY, CLIB_ERR_OVERFLOW, CLIB_ERR_NOT_FOUND, CLIB_ERR_EMPTY,
    CLIB_ERR_FULL, CLIB_ERR_UNSUPPORTED, CLIB_ERR_STATE, CLIB_ERR_BUFFER_TOO_SMALL,
    CLIB_ERR_IO, CLIB_ERR_FORMAT, CLIB_ERR_VERSION, CLIB_ERR_DB_SCHEMA, CLIB_ERR_DB_TYPE,
    CLIB_ERR_DB_NOT_NULL, CLIB_ERR_DB_DUPLICATE, CLIB_ERR_DB_FOREIGN_KEY, CLIB_ERR_DB_QUERY};

#define CODE_COUNT (sizeof all_codes / sizeof all_codes[0])

CLIB_TEST(numbers_are_fixed)
{
    /* Diese Werte duerfen sich nie aendern (docs/CONVENTIONS.md). */
    CLIB_EXPECT_EQ_INT(CLIB_OK, 0);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_NULL_ARG, 1);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_INVALID_ARG, 2);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_OUT_OF_RANGE, 3);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_NO_MEMORY, 4);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_OVERFLOW, 5);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_NOT_FOUND, 6);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_EMPTY, 7);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_FULL, 8);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_UNSUPPORTED, 9);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_STATE, 10);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_BUFFER_TOO_SMALL, 11);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_IO, 50);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_FORMAT, 51);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_VERSION, 52);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_SCHEMA, 100);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_TYPE, 101);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_NOT_NULL, 102);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_DUPLICATE, 103);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_FOREIGN_KEY, 104);
    CLIB_EXPECT_EQ_INT(CLIB_ERR_DB_QUERY, 105);
}

CLIB_TEST(every_code_has_name_and_message)
{
    size_t i;

    for (i = 0; i < CODE_COUNT; i++)
    {
        const char *name = Clib_StatusName(all_codes[i]);
        const char *message = Clib_StatusMessage(all_codes[i]);

        CLIB_EXPECT_NOT_NULL(name);
        CLIB_EXPECT_NOT_NULL(message);
        CLIB_EXPECT_TRUE(strncmp(name, "CLIB_", 5) == 0);
        CLIB_EXPECT_TRUE(strcmp(name, "CLIB_STATUS_UNKNOWN") != 0);
        CLIB_EXPECT_TRUE(strcmp(message, "Unbekannter Statuscode") != 0);
        CLIB_EXPECT_TRUE(strlen(message) > 0);
    }
}

CLIB_TEST(names_are_unique)
{
    size_t i;
    size_t j;

    for (i = 0; i < CODE_COUNT; i++)
    {
        for (j = i + 1; j < CODE_COUNT; j++)
        {
            CLIB_EXPECT_TRUE(strcmp(Clib_StatusName(all_codes[i]), Clib_StatusName(all_codes[j])) != 0);
        }
    }
}

CLIB_TEST(names_match_identifiers)
{
    CLIB_EXPECT_EQ_STR(Clib_StatusName(CLIB_OK), "CLIB_OK");
    CLIB_EXPECT_EQ_STR(Clib_StatusName(CLIB_ERR_NO_MEMORY), "CLIB_ERR_NO_MEMORY");
    CLIB_EXPECT_EQ_STR(Clib_StatusName(CLIB_ERR_DB_QUERY), "CLIB_ERR_DB_QUERY");
    CLIB_EXPECT_EQ_STR(Clib_StatusMessage(CLIB_OK), "Erfolg");
}

CLIB_TEST(unknown_codes_have_fallback)
{
    CLIB_EXPECT_EQ_STR(Clib_StatusName((ClibStatus)12), "CLIB_STATUS_UNKNOWN");
    CLIB_EXPECT_EQ_STR(Clib_StatusName((ClibStatus)-1), "CLIB_STATUS_UNKNOWN");
    CLIB_EXPECT_EQ_STR(Clib_StatusMessage((ClibStatus)9999), "Unbekannter Statuscode");
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(numbers_are_fixed),
    CLIB_TEST_ENTRY(every_code_has_name_and_message),
    CLIB_TEST_ENTRY(names_are_unique),
    CLIB_TEST_ENTRY(names_match_identifiers),
    CLIB_TEST_ENTRY(unknown_codes_have_fallback)
)
