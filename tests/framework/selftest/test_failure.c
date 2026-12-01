/*
 * Selbsttest: dieses Programm MUSS scheitern (CTest-Eigenschaft WILL_FAIL).
 * Zusaetzlich prueft es, dass ASSERT den Test beendet: erreicht der Test die
 * Zeile hinter dem ASSERT, beendet er das Programm mit Exit-Code 0 - dann
 * wuerde WILL_FAIL den CTest-Lauf rot machen.
 */
#include "clib_test.h"

#include <stdlib.h>

CLIB_TEST(expect_reports_failure)
{
    CLIB_EXPECT_EQ_INT(1, 2);
}

CLIB_TEST(assert_stops_test)
{
    CLIB_ASSERT_TRUE(0);
    exit(0); /* darf nie erreicht werden */
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(expect_reports_failure),
    CLIB_TEST_ENTRY(assert_stops_test)
)
