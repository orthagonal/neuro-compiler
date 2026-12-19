extern int external_step(int x);
int neuro_test(int x) {
    int a = external_step(x);
    int b = external_step(x+1);
    int c = external_step(x+2);
    int d = external_step(x+3);
    int e = external_step(x+4);
    int f = external_step(x+5);
    int g = external_step(x+6);
    int h = external_step(x+7);
    int i = external_step(x+8);
    return a+b+c+d+e+f+g+h+i;
}
