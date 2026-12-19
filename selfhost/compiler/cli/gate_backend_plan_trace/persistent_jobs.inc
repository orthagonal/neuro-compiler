/* Manifest-driven compilation with a shared CUDA session. */
/* A manifest supplies one independent object job per line:
 * input<TAB>output<TAB>function_capacity. Paths may contain spaces.
 * Fixed target and options for the session; no context/module reloading. */
static double wall_seconds(void) {
    struct timespec t;
    if (timespec_get(&t, TIME_UTC) != TIME_UTC) return 0;
    return (double) t.tv_sec+1e-9*(double) t.tv_nsec;
}

static int persistent_compile(IO*x, const char*override, int win, long tiles, const char*path) {
    FILE*f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "cannot open job manifest\n");
        return 2;
    }
    x->persistent = 1;
    int rc = 1, jobs = 0;
    char line[8192];
    double start = wall_seconds();
    if (verify() || open_cuda(x, override, win, 1, 1, 0)) goto done;
    printf("persistent context initialized: %.6f seconds\n", wall_seconds()-start);
    rc = 0;
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        if (n == sizeof line-1 && line[n-1] != '\n') {
            rc = 2;
            break;
        } while (n && (line[n-1] == '\n' || line[n-1] == '\r')) line[--n] = 0;
        if (!n) continue;
        char*a = line, *b = strchr(a, '\t'), *c = b ? strchr(b+1, '\t'):NULL;
        if (!b || !c || b == a || c == b+1 || !c[1] || strchr(c+1, '\t')) {
            rc = 2;
            break;
        }
        *b++ = 0;
        *c++ = 0;
        char*args[] = {a, b, c} ;
        char*end;
        long nf = strtol(c, &end, 10);
        if (*end || nf<1 || nf>(x->large ? 4096:8) || !strcmp(a, b)) {
            rc = 2;
            break;
        }
        start = wall_seconds();
        int e = compile(x, 1, args, 1, tiles, win, 1, 1, 1, NULL, NULL);
        int clean = clear_job(x);
        profile_stats(x);
        if (clean && !e) e = clean;
        printf("persistent job %d rc=%d seconds=%.6f cached_assets=%zu\n", ++jobs, e, wall_seconds()-start, x->ncached);
        fflush(stdout);
        if (e) {
            if (!rc) rc = e;
            if (e != 3 || clean) break;
        }
    }
    if (ferror(f) || !jobs) {
        if (!rc) rc = 2;
    }
    done:fclose(f);
    {
        int e = close_cuda(x);
        if (!rc && e) rc = e;
    }
    return rc;
}

