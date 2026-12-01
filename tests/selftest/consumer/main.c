#include <stdio.h>
#include <string.h>

#include "clib/selftest.h"
#include "clib/selftest_version.h"

int main(void)
{
    if (ClibSelftest_Add(1, 2) != 3)
    {
        puts("consumer: falsches Ergebnis");
        return 1;
    }
    if (strcmp(ClibSelftest_GetVersion(), CLIB_SELFTEST_VERSION_STRING) != 0)
    {
        puts("consumer: Version aus Header und Bibliothek verschieden");
        return 1;
    }
    printf("consumer: clib selftest %s gefunden und gelinkt\n", ClibSelftest_GetVersion());
    return 0;
}
