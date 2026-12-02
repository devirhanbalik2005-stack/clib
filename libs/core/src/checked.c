#include "clib/core/checked.h"

#include <stdint.h>

ClibStatus Clib_AddSize(size_t a, size_t b, size_t *out_sum)
{
    if (out_sum == NULL)
    {
        return CLIB_ERR_NULL_ARG;
    }
    if (a > SIZE_MAX - b)
    {
        return CLIB_ERR_OVERFLOW;
    }
    *out_sum = a + b;
    return CLIB_OK;
}

ClibStatus Clib_MulSize(size_t a, size_t b, size_t *out_product)
{
    if (out_product == NULL)
    {
        return CLIB_ERR_NULL_ARG;
    }
    if (a != 0 && b > SIZE_MAX / a)
    {
        return CLIB_ERR_OVERFLOW;
    }
    *out_product = a * b;
    return CLIB_OK;
}
