#include "clib/fixture.h"

int Fixture_Add(int a, int b)
{
    return a + b;
}

ClibStatus Fixture_Sum(const int values[], size_t count, long long *out_sum)
{
    long long sum = 0;
    size_t i;

    if (out_sum == NULL || (values == NULL && count > 0))
    {
        return CLIB_ERR_NULL_ARG;
    }
    for (i = 0; i < count; i++)
    {
        sum += values[i];
    }
    *out_sum = sum;
    return CLIB_OK;
}

void Fixture_Reset(FixturePoint *point)
{
    if (point != NULL)
    {
        point->x = 0;
        point->y = 0.0;
    }
}
