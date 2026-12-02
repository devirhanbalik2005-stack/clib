#include "clib/core/version.h"

const char *Clib_GetVersion(void)
{
    return CLIB_CORE_VERSION_STRING;
}

long Clib_GetVersionNumber(void)
{
    return (long)CLIB_CORE_VERSION_NUMBER;
}
