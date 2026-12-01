#include "clib/selftest.h"

/* Nicht exportiert: darf in Shared-Builds nicht sichtbar sein. */
static int selftest_internal_double(int value)
{
    return value * 2;
}

int ClibSelftest_Add(int a, int b)
{
    return selftest_internal_double(a + b) / 2;
}

const char *ClibSelftest_GetVersion(void)
{
    return CLIB_SELFTEST_VERSION_STRING;
}
