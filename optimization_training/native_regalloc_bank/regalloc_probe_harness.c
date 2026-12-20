#include <stdio.h>
#include <time.h>

typedef unsigned long long u64;
u64 regalloc_probe(const u64 *src, u64 count, u64 seed);

int main(void) {
    static u64 input[1024];
    for (u64 i = 0; i < 1024; ++i)
        input[i] = (i * 0x9e3779b97f4a7c15ULL) ^ (i >> 3);

    double seconds[5];
    u64 checksum = 0;
    for (int sample = 0; sample < 5; ++sample) {
        clock_t start = clock();
        u64 value = 0;
        for (u64 call = 0; call < 2500; ++call)
            value ^= regalloc_probe(input, 1024, call + 17);
        seconds[sample] = (double)(clock() - start) / CLOCKS_PER_SEC;
        checksum ^= value;
    }
    printf("checksum=%llu seconds=%.6f,%.6f,%.6f,%.6f,%.6f\n",
           checksum, seconds[0], seconds[1], seconds[2], seconds[3], seconds[4]);
    return 0;
}
