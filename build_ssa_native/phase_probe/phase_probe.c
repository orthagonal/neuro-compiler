#include <stdint.h>

int64_t ssa_probe(int64_t z)
{
    return (z & 15LL) & 3LL;
}

uint32_t isel_probe(uint32_t x, uint32_t y)
{
    return (x * 4u + y) + 1u;
}
