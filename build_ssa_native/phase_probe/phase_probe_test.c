#include <stdint.h>
#include <stdio.h>
extern int64_t ssa_probe(int64_t);
extern uint32_t isel_probe(uint32_t, uint32_t);
int main(void) {
    if (ssa_probe(0x1234567LL) != 3LL) return 1;
    if (isel_probe(7u, 9u) != 38u) return 2;
    if (isel_probe(UINT32_MAX, 3u) != 0u) return 3;
    puts("phase probe: PASS");
    return 0;
}
