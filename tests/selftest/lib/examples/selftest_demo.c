/* Beispielprogramm: laeuft als Test "example.selftest.selftest_demo". */
#include <stdio.h>

#include "clib/selftest.h"

int main(void)
{
    int sum = ClibSelftest_Add(20, 22);

    printf("selftest %s: 20 + 22 = %d\n", ClibSelftest_GetVersion(), sum);
    return sum == 42 ? 0 : 1;
}
