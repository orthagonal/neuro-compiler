/* Diagnostic plan-only command. */
/* Explicit analysis-only qualification; inspect device status after the
 * entire Plan pass. Never used by production compilation. */
static int plan_only(IO*x, const char*override, const char*path) {
    int rc = 1;
    size_t n = 0;
    unsigned char*src = NULL, *zero = NULL;
    PlannedSourceCompilation c = {0} ;
    if (x->raw || x->links || x->imports || !x->large || !x->token_cap || !x->parser_window || !x->cst_cap) return 2;
    if (verify() || open_cuda(x, override, 0, 0, 0, 0)) goto done;
    src = readfile(path, 4000000, &n);
    if (!src) goto done;
    E2I N = (E2I) n, T = x->token_cap, W = x->parser_window;
    if (T>N) T = N;
    zero = calloc((size_t) T, 1);
    void*base = asset(x, "assets/transformation_banks/blocks_emit_masks/assets/frontend.i64", ASSET_BYTES);
    const E2I*pow = asset(x, "assets/transformation_banks/decimal_power_table/power_table.bin", 45504);
    if (!base || !pow || !zero) goto done;
#define TAB(k) ((const E2I*)((uintptr_t)base+ASSET_##k))
    ChartGrammar g = {TAB(g0), TAB(g1), TAB(g2), TAB(g3), TAB(g4), TAB(g5), TAB(g6), TAB(g7), !x->full_chart,
    x->cooperative} ;
    TypeForestGrammar f = {TAB(f0), TAB(f1), TAB(f2), TAB(f3), TAB(f4), TAB(f5), TAB(f6)} ;
    PartitionOptions o = {W/2, W, x->cst_cap, 8*W+1, 256*(W+1), 64*W, 96, ASSET_ROOT, (int)(2*W+128)} ;
    void*dl = upload(x, &N, 8), *ds = upload(x, src, n), *di = upload(x, zero, (size_t) T);
    if (!dl || !ds || !di) goto done;
    FrontendInput i = {1, N, T, ASSET_K, ASSET_Q, ASSET_L, dl, TAB(lex), TAB(meta), TAB(prec), ds, di, 0, g, f,
    o} ;
#undef TAB
    const char*trace_dir = getenv("NCC_PLAN_TRACE_DIR");
    PlanTrace*trace = NULL;
    E2Runtime proxy;
    const E2Runtime*pr = x->rt;
    if (trace_dir && *trace_dir) {
        trace = calloc(1, sizeof *trace);
        if (!trace) {
            rc = 1;
            goto done;
        }
        trace->base = x->rt;
        trace->io = x;
        trace->dir = trace_dir;
        proxy = *x->rt;
        proxy.user = trace;
        proxy.alloc = pt_alloc;
        proxy.release = pt_release;
        proxy.copy = pt_copy;
        proxy.launch = pt_launch;
        proxy.sync = pt_sync;
        proxy.read_capacity = NULL;
        pr = &proxy;
    }
    rc = build_frontend_plan(pr, &i, pow, &c);
    if (trace) {
        fprintf(stderr, "Plan trace capture %s\n", trace->failed ? "incomplete":"complete");
        free(trace);
    }
    if (rc) {
        fprintf(stderr, "Plan diagnostic launch failed %d\n", rc);
        goto done;
    }
    E2I partition = 0, counts[6] = {0} , ct[3] = {0} ;
    unsigned words[9] = {0} ;
    const E2I *cp[] = {c.front.lex.count, c.front.partition.count, c.front.ast.count} ;
    const unsigned *wp[] = {c.front.meta.status, c.front.token.status, c.front.ast.status, c.front.structure.status,
    c.analysis.layout.status, c.analysis.sig.status, c.expressions.status, c.static_data.status, c.plan.status} ;
    const char *names[] = {"metadata", "tokens", "AST", "structure", "layout", "signatures", "expressions",
    "static data", "semantic plan"} ;
    if (cuda_download(x->cuda, &partition, c.front.partition.status, 8) || cuda_download(x->cuda,
    counts, c.plan.plan.counts, sizeof counts)) {
        rc = 1;
        goto done;
    }
    for (int k = 0; k<3; k++) if (cuda_download(x->cuda, ct+k, cp[k], 8)) {
        rc = 1;
        goto done;
    }
    for (int k = 0; k<9; k++) if (cuda_download(x->cuda, words+k, wp[k], 4)) {
        rc = 1;
        goto done;
    }
    printf("parser partition status %lld (expected 1)\ntokens count %lld\nCST count %lld\nAST count %lld\n",
    (long long) partition, (long long) ct[0], (long long) ct[1], (long long) ct[2]);
    for (int k = 0; k<9; k++) printf("%s status 0x%x\n", names[k], words[k]);
    printf("Plan counts actual: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",
    (long long) counts[0], (long long) counts[1], (long long) counts[2], (long long) counts[3], (long long) counts[4],
    (long long) counts[5]);
    rc = partition != 1 || counts[0] <= 0 ? 3:0;
    for (int k = 0; k<9; k++) if (words[k]) rc = 3;
    if (!rc) {
        const E2Plan *p = &c.plan.plan;
        E2I k = counts[0], fn = counts[1], v = counts[2];
        if (k>p->K || fn<1 || fn>p->F || v<1 || v>p->V) {
            rc = 3;
            goto done;
        }
        E2I *blocks = malloc((size_t) k*4*8), *vp = malloc((size_t)(fn+1)*8);
        E2I lc = 0;
        if (!blocks || !vp || cuda_download(x->cuda, blocks, p->blocks, (size_t) k*4*8) || cuda_download(x->cuda,
        vp, p->vp, (size_t)(fn+1)*8)) {
            free(blocks);
            free(vp);
            rc = 1;
            goto done;
        }
        for (E2I b = 0; b<k; b++) {
            E2I f = blocks[4*b];
            if (f<0 || f >= fn || vp[f]<0 || vp[f+1] <= vp[f] || vp[f+1]>v) {
                rc = 3;
                break;
            }
            lc += vp[f+1]-vp[f];
        }
        if (!rc) printf("Plan SSA local cells required: %lld\n", (long long) lc);
        free(blocks);
        free(vp);
    }
    if (rc == 3) {
        explain_declarations(x, &c);
        if (trace_dir && *trace_dir && ct[0]>0 && ct[0] <= T && ct[2]>0 && ct[2] <= c.front.ast.N) {
            const char*names[] = {"trace_lex.i64", "trace_ast.i64"} ;
            const void*ptrs[] = {c.front.lex.rows, c.front.ast.nodes} ;
            size_t sizes[] = {(size_t) ct[0]*4*8, (size_t) ct[2]*9*8} ;
            for (int z = 0; z<2; z++) {
                char dest[4096];
                int k = snprintf(dest, sizeof dest, "%s/%s", trace_dir, names[z]);
                unsigned char*buf = malloc(sizes[z]);
                if (k>0 && (size_t) k<sizeof dest && buf && !cuda_download(x->cuda, buf, ptrs[z], sizes[z])) {
                    FILE*f = fopen(dest, "wb");
                    if (f) {
                        int bad = pt_write(f, buf, sizes[z]);
                        if (fclose(f)) bad = 1;
                        if (bad) remove(dest);
                    }
                }
                free(buf);
            }
        }
    }
    done:if (c.completed) {
        int e = e17ad_release(x->rt, &c);
        if (!rc && e) rc = 1;
    }
    free(src);
    free(zero);
    {
        int e = close_cuda(x);
        if (!rc && e) rc = 1;
    }
    return rc;
}

