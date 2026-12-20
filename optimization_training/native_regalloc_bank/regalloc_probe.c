typedef unsigned long long u64;

static u64 ra_mix(u64 x, u64 y) {
    return (x ^ (y + 0x9e3779b97f4a7c15ULL)) * 0xbf58476d1ce4e5b9ULL;
}

/* Exercises register pressure, copy affinity, loop-carried homes, and
 * branch/phi move placement while keeping a deterministic observable result. */
u64 regalloc_probe(const u64 *src, u64 count, u64 seed) {
    u64 a0=seed+1, a1=seed+3, a2=seed+5, a3=seed+7;
    u64 a4=seed+11, a5=seed+13, a6=seed+17, a7=seed+19;
    u64 a8=seed+23, a9=seed+29, a10=seed+31, a11=seed+37;
    for (u64 i=0; i<count; ++i) {
        u64 v=src[i];
        if (v & 1) {
            a0=ra_mix(a0,v); a2=ra_mix(a2,a0); a4+=a2;
            a6^=a4; a8=ra_mix(a8,a6); a10+=a8;
        } else {
            a1=ra_mix(a1,v); a3=ra_mix(a3,a1); a5+=a3;
            a7^=a5; a9=ra_mix(a9,a7); a11+=a9;
        }
        a0+=a11; a1^=a10; a2+=a9; a3^=a8;
        a4+=a7; a5^=a6;
    }
    return ra_mix(a0,a1)^ra_mix(a2,a3)^ra_mix(a4,a5)^
           ra_mix(a6,a7)^ra_mix(a8,a9)^ra_mix(a10,a11);
}
