#include <string.h>
extern int neuro_test(int x);
int external_step(int x) { return 3*x + 1; }
int main(int argc, char **argv) {
    if (argc != 2) return 2;
    for (int x = -128; x <= 128; ++x) {
        int expected = strcmp(argv[1], "hello") == 0 ? x+7 : 27*x+117;
        if (neuro_test(x) != expected) return 1;
    }
    return 0;
}
