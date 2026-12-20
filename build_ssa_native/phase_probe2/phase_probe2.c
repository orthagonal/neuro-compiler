#include <stdint.h>

uint32_t isel_add_imm(uint32_t x)
{
    return x + 127u;
}

uint32_t isel_scaled_add(uint32_t x, uint32_t y)
{
    return x * 2u + y;
}
