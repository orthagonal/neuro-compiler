/* Normal compiler CLI. Filesystem work is host I/O, not preprocessing. */
static char*prod_dup(const char*s) {
    size_t n = strlen(s)+1;
    char*p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

static int prod_absolute(const char*path, char*out, size_t n) {
#ifdef _WIN32
    return _fullpath(out, path, n) ? 0:1;
#else
    if (path[0] == '/') return snprintf(out, n, "%s", path)<0 || strlen(path) >= n;
    char cwd[4096];
    if (!getcwd(cwd, sizeof cwd)) return 1;
    int z = snprintf(out, n, "%s/%s", cwd, path);
    return z<0 || (size_t) z >= n;
#endif
}

#include "asset_root.inc"
#include "headers.inc"
static void usage(FILE*stream) {
    fputs("Usage: neurocc INPUT.c OUTPUT.obj\n       neurocc -c INPUT.c -o OUTPUT.obj\n       neurocc INPUT.i OUTPUT.o (ELF x86-64)\nGPU preprocessing, automatic allocation sizing, recovered live K5 and integrated optimizer bundle enabled.\nLocal .h files and nested headers are available to the GPU preprocessor. Full system headers are not yet supported.\n",
    stream);
}

static int compile_object(IO*io, int argc, char**argv, int wide, const char*override) {
    (void) wide;
    if (argc != 4 || strcmp(argv[0], "-c") || strcmp(argv[2], "-o")) {
        usage(stderr);
        return 2;
    }
    const char*ext = strrchr(argv[1], '.'), *dest = strrchr(argv[3], '.');
    if (!ext || (strcmp(ext, ".c") && strcmp(ext, ".i")) || !dest || (strcmp(dest, ".obj") && strcmp(dest,
    ".o"))) {
        usage(stderr);
        return 2;
    }
    char input[32768], output[32768];
    if (prod_absolute(argv[1], input, sizeof input) || prod_absolute(argv[3], output, sizeof output) || !strcmp(input,
    output)) {
        fprintf(stderr, "invalid input/output paths\n");
        return 2;
    }
    io->automatic = io->large = io->cooperative = io->exclusive = io->recover = io->k5win = io->k5live = 1;
    io->raw = !strcmp(ext, ".c");
    int win = !strcmp(dest, ".obj"), rc = 1;
    if (io->raw && prod_headers(io, input)) {
        fprintf(stderr, "cannot construct local header catalog\n");
        goto finish;
    }
    if (prod_assets()) {
        fprintf(stderr, "cannot locate compiler runtime assets/n");
        goto finish;
    }
    if (verify()) goto finish;
    rc = open_cuda(io, override, win, 1, 1, 0);
    if (!rc) {
        char*args[] = {input, output, "auto"} ;
        rc = compile(io, 1, args, 1, 0, win, 1, 1, 1, NULL, NULL);
    }
    {
        int e = close_cuda(io);
        if (!rc) rc = e;
    }
    finish:for (int j = 0; j<io->headers; j++) {
        free((void*) io->header_name[j]);
        free((void*) io->header_path[j]);
    }
    return rc;
}

