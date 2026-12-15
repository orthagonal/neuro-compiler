/* Small extraction smoke test, not a training holdout. */
unsigned int fold(unsigned int x) {
    unsigned int a = x + 0;
    unsigned int b = a * 8;
    return b + b;
}
unsigned int cancel(unsigned int x, unsigned int y) { return (x + y) - y; }
unsigned int rotate(unsigned int x) { return (x << 13) | (x >> 19); }
unsigned int bitmix(unsigned int x, unsigned int y) { return (x ^ y) ^ y; }
