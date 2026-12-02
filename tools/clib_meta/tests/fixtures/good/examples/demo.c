#include "clib/fixture.h"

int main(void)
{
    return Fixture_Add(1, 1) == 2 ? 0 : 1;
}
