#include <stdint.h>
#include <stdio.h>
extern uint32_t isel_add_imm(uint32_t);
extern uint32_t isel_scaled_add(uint32_t, uint32_t);
int main(void) {
    if (isel_add_imm(5u) != 132u) return 1;
    if (isel_add_imm(UINT32_MAX) != 126u) return 2;
    if (isel_scaled_add(3u, 10u) != 16u) return 3;
    if (isel_scaled_add(UINT32_MAX, 2u) != 0u) return 4;
    puts("second ISEL probe: PASS");
    return 0;
}
