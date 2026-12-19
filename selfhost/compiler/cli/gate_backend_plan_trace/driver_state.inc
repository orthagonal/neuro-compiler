/* Per-process storage and bounded file reads. */
typedef struct {
    char path[256];
    size_t bytes;
    void*data;
} CachedAsset;
typedef struct {
    CudaRuntime*cuda;
    const E2Runtime*rt;
    void*owned[1024];
    size_t n;
    int persistent;
    size_t ncached;
    CachedAsset cache[256];
    int automatic, raw, headers, macro_source, links, imports, recover, profile, pool, k5win, k5live, graphs,
    large, k5regions, full_chart, cooperative, exclusive, chain_ssa, batch_lanes, optimizer_report, all_regions,
    diagnostic_no_cfg;
    E2I source_cap, token_cap, parser_window, region_tile, cst_cap, cfg_cap, ssa_local_cap;
    const char*header_name[64], *header_path[64], *link_path[8], *link_member[8], *import_dll[32], *import_name[32];
} IO;
static void*readfile(const char*path, size_t max, size_t*n) {
    FILE*f = fopen(path, "rb");
    void*p = 0;
    *n = 0;
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END)) goto done;
    long sz = ftell(f);
    if (sz<1 || (unsigned long) sz>max || fseek(f, 0, SEEK_SET)) goto done;
    p = malloc((size_t) sz);
    if (!p || fread(p, 1, (size_t) sz, f) != (size_t) sz) {
        free(p);
        p = 0;
        goto done;
    }
    *n = (size_t) sz;
    done:fclose(f);
    return p;
}

