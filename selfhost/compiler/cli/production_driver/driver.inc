/* Production resource sizing. The only host reads below are scalar launch/
 * allocation metadata, never token contents, graphs, or optimization data. */
static E2I prod_max(E2I a, E2I b) {
    return a>b ? a:b;
}

static E2I prod_round(E2I x, E2I a) {
    return ((x+a-1)/a)*a;
}

static int prod_read_scalar(IO*x, void*out, const void*dev, size_t n) {
    int rc = x->rt->sync(x->rt->user);
    return rc ? rc:cuda_download(x->cuda, out, dev, n);
}

#include "library_trace.inc"
static int prod_prepare(IO*x, const char*path, int win, void*base, ChartGrammar g, TypeForestGrammar f, PartitionOptions opts,
const E2I*pow, FrontendInput*i, CompilationCapacity*c, PlannedSourceCompilation*prepared, E17BIPreprocess*pp) {
    size_t bytes = 0, limit = x->raw ? 1048576:4000000;
    unsigned char*src = readfile(path, limit, &bytes);
    if (!src) {
        fprintf(stderr, "source missing, empty or exceeds current %zu-byte input limit: %s\n", limit, path);
        return 1;
    }
    E2I N = (E2I) bytes;
    void*dsrc = NULL, *dl = NULL;
    int rc = 0;
    if (x->raw) {
        /* Source-only catalog is also used for macro files without includes. */
        size_t total = bytes;
        for (int k = 0; k<x->headers; k++) {
            size_t n = 0;
            void*p = readfile(x->header_path[k], 1048576, &n);
            if (!p || total>1048576-n) {
                free(p);
                free(src);
                fprintf(stderr, "header catalog exceeds the current input limit\n");
                return 1;
            }
            free(p);
            total += n;
        }
        x->source_cap = prod_max(4096, (E2I) total*8);
        if (x->source_cap>4000000) x->source_cap = 4000000;
        if (getenv("NCC_LIBRARY_TRACE_DIR")) fprintf(stderr, "trace preprocessing start: source=%zu headers=%d capacity=%lld\n", bytes, x->headers, (long long) x->source_cap);
        rc = catalog(x, src, bytes, win, pp);
        free(src);
        src = NULL;
        if (rc) {
            fprintf(stderr, "GPU preprocessing launch failed: %d\n", rc);
            return rc;
        }
        unsigned status = 0;
        if (prod_read_scalar(x, &status, pp->status, 4) || prod_read_scalar(x, &N, pp->length, 8) || status || N<1 || N>pp->capacity) {
            fprintf(stderr, "GPU preprocessing rejected input (status=0x%x, length=%lld); missing header, unsupported macro, or capacity limit\n",
            status, (long long) N);
            if (status&0x02000000u) {
                unsigned id = (status>>16)&255u, off = status&65535u;
                if (!id) fprintf(stderr, "  macro validation location: source +%u\n", off);
                else if (id-1<(unsigned) x->headers) fprintf(stderr, "  macro validation location: %s +%u\n", x->header_name[id-1],
                off);
                else fprintf(stderr, "  macro validation location: unknown header %u +%u\n", id, off);
            }
            if (status&0x04000000u) {
                unsigned id = (status>>16)&255u, off = status&65535u;
                if (!id) fprintf(stderr, "  conditional directive location: source +%u\n", off);
                else if (id-1<(unsigned) x->headers) fprintf(stderr, "  conditional directive location: %s +%u\n", x->header_name[id-1],
                off);
                else fprintf(stderr, "  conditional directive location: unknown header %u +%u\n", id, off);
            }
            return 1;
        }
        dsrc = pp->source;
        dl = pp->length;
        if (getenv("NCC_LIBRARY_TRACE_DIR")) fprintf(stderr, "trace preprocessing complete: bytes=%lld\n", (long long) N);
    } else {
        dsrc = upload(x, src, bytes);
        dl = upload(x, &N, 8);
        free(src);
        src = NULL;
    }
    if (!dsrc || !dl) return 1;
    const E2I*lex = (const E2I*)((uintptr_t) base+ASSET_lex), *meta = (const E2I*)((uintptr_t) base+ASSET_meta),
    *prec = (const E2I*)((uintptr_t) base+ASSET_prec);
    /* Exact token capacity is computed by the existing GPU lexer. The first
  * pass is just a sizing pass, using byte length as a safe token upper bound. */
    LexedTokens sizing = {0} ;
    E2I T = 0;
    if (getenv("NCC_LIBRARY_TRACE_DIR")) fprintf(stderr, "trace lexer sizing start: bytes=%lld\n", (long long) N);
    rc = lex_source(x->rt, 1, N, N, ASSET_K, ASSET_Q, dl, dsrc, lex, &sizing);
    if (rc) {
        fprintf(stderr, "GPU lexer sizing failed: %d\n", rc);
        return rc;
    }
    rc = prod_read_scalar(x, &T, sizing.count, 8);
    int cleanup = release_lexed_tokens(x->rt, &sizing);
    if (rc || cleanup || T<1 || T>N || T>125000) {
        fprintf(stderr, "lexer rejected input or current token bound exceeded (%lld)\n", (long long) T);
        return 1;
    }
    if (getenv("NCC_LIBRARY_TRACE_DIR")) fprintf(stderr, "trace lexer sizing complete: tokens=%lld\n", (long long) T);
    unsigned char*zero = calloc((size_t) T, 1);
    if (!zero) return 1;
    void*di = upload(x, zero, (size_t) T);
    free(zero);
    if (!di) return 1;
    *i = (FrontendInput) {
        1, N, T, ASSET_K, ASSET_Q, ASSET_L, dl, lex, meta, prec, dsrc, di, 0, g, f, opts
    } ;
    i->target_long_bytes = win ? 4:8;
    E2I W = prod_max(128, prod_round(T<512 ? T:512, 64)), maxW = prod_max(128, prod_round(T, 64));
    if (maxW>16384) maxW = 16384;
    E2I rows = prod_max(512, prod_round(2*T+128, 512));
    if (rows>250000) rows = 250000;
    E2I maxRows = prod_max(rows, prod_round(8*T+512, 512));
    if (maxRows>250000) maxRows = 250000;
    /* Grow the parser window and, if needed, the output row capacity when the GPU reports partition rejection.
  * Semantic errors are not retried or replaced with a different compiler. */
    for (; ; ) {
        PartitionOptions*o = &i->options;
        E2I target = W/2;
        if (target<2) target = 2;
        if (target>T) target = T;
        o->rows = rows;
        o->window = W;
        o->target = target;
        o->local_rows = 8*W+1;
        o->chart = 256*(W+1);
        o->edges = 64*W;
        o->epochs = (int)(2*W+128);
        rc = pt_front_plan(x, i, pow, prepared);
        if (rc) {
            fprintf(stderr, "GPU frontend/Plan launch failed (%d) at parser window %lld\n", rc, (long long) W);
            return rc;
        }
        E2I part = 0;
        if (prod_read_scalar(x, &part, prepared->front.partition.status, 8)) return 1;
        if (part != 1 && getenv("NCC_LIBRARY_TRACE_DIR"))
            fprintf(stderr, "parser retry: window=%lld rows=%lld status=%lld\n", (long long) W, (long long) rows, (long long) part);
        if (part == 1) break;
        if (W >= maxW && rows >= maxRows) {
            /* Failure-only diagnostic: retain the device partition report so a
    * rejected library unit can be repaired at the actual parser boundary.
    * This never participates in compilation and is enabled only for the
    * existing NCC_LIBRARY_TRACE_DIR diagnostic route. */
            if (getenv("NCC_LIBRARY_TRACE_DIR") && prepared->front.partition.reports && prepared->front.partition.windows>0) prod_trace_dump(x,
            "partition_reports", prepared->front.partition.reports, (size_t) prepared->front.partition.windows*6u*8u);
            if (getenv("NCC_LIBRARY_TRACE_DIR")) {
                prod_trace_dump(x, "parser_source", i->source, (size_t) i->N);
                prod_trace_dump(x, "parser_terms", prepared->front.meta.terms, (size_t)(i->T+1)*8u);
                prod_trace_dump(x, "parser_lex", prepared->front.lex.rows, (size_t) i->T*4u*8u);
            }
            if (getenv("NCC_LIBRARY_TRACE_DIR")) {
                E2I lt = 0;
                unsigned ts = 0;
                prod_read_scalar(x, &lt, prepared->front.lex.count, 8);
                prod_read_scalar(x, &ts, prepared->front.token.status, 4);
                fprintf(stderr, "parser diagnostic: lex_tokens=%lld token_status=0x%x partition_windows=%lld\n", (long long) lt,
                ts, (long long) prepared->front.partition.windows);
            }
            fprintf(stderr, "GPU parser rejected the translation unit (window %lld, status %lld)\n", (long long) W,
            (long long) part);
            return 1;
        }
        rc = e17ad_release(x->rt, prepared);
        if (rc) return rc;
        if (W<maxW) {
            W = W*2;
            if (W>maxW) W = maxW;
        } else {
            rows*=2;
            if (rows>maxRows) rows = maxRows;
        }
    }
    E2Plan*p = &prepared->plan.plan;
    E2I q[6] = {0} , b[3] = {0} ;
    unsigned status = 0;
    if (prod_read_scalar(x, &status, prepared->plan.status, 4) || prod_read_scalar(x, q, p->counts, sizeof q)) return 1;
    int data_only = !status && q[5] == 1 && q[0] == 0 && q[1] == 0 && q[2] == 0 && q[3] == 0 && q[4] == 0;
    if ((!data_only) && (status || q[5] != 1 || q[0]<1 || q[0]>p->K || q[1]<1 || q[1]>p->F || q[2]<1 || q[2]>p->V || q[3]<1 || q[3]>p->E || q[4]<0 || q[4]>p->G)) {
        fprintf(stderr, "GPU semantic Plan rejected source (status=0x%x)\n", status);
        if (status&256u) {
            const unsigned*up[] = {prepared->front.meta.status, prepared->front.token.status, prepared->front.ast.status,
            prepared->front.structure.status, prepared->analysis.layout.status, prepared->analysis.sig.status} ;
            const char*names[] = {"lexical metadata", "tokenizer", "AST", "structure", "layout", "signature"} ;
            for (int j = 0; j<6; j++) {
                unsigned v = 0;
                if (up[j] && !prod_read_scalar(x, &v, up[j], 4) && v) fprintf(stderr, "  upstream %s status=0x%x\n", names[j],
                v);
            }
        }
        if (status&8u) fprintf(stderr, "  semantic eligibility/call/initializer validation rejected at least one lane\n");
        if (status&512u) fprintf(stderr, "  CFG block termination validation rejected at least one block\n");
        prod_trace_plan(x, i, prepared);
        return 1;
    }
    if (data_only) {
        *c = (CompilationCapacity) {
            p->K, 0, p->V>0 ? p->V:1, p->E>0 ? p->E:1, p->G>0 ? p->G:1, 1, 1, 256, 1, 1, 1, 262144, 64
        } ;
        printf("Automatic GPU Plan: data-only translation unit; static object path enabled\n");
        return 0;
    }
    if (q[0]>4096 || q[1]>4096 || q[2]>1000000 || q[3]>1000000 || q[4]>1000000) {
        fprintf(stderr, "GPU Plan exceeds current backend capacity contract\n");
        return 1;
    }
    E2I*dev = upload(x, b, sizeof b);
    if (!dev) return 1;
    const E2I*blocks = p->blocks, *vp = p->vp, *edges = p->edges;
    void*args[] = {q, q+1, q+2, q+4, &blocks, &vp, &edges, &dev} ;
    rc = x->rt->launch(x->rt->user, "ncc_prod_sizing", (unsigned) prod_max(q[0], q[4]), 1, args);
    if (rc || prod_read_scalar(x, b, dev, sizeof b) || b[2] || b[0]<1 || b[0]>1000000-q[3] || b[1]<0 || b[1]>1000000) {
        fprintf(stderr, "GPU SSA capacity computation failed\n");
        return 1;
    }
    /* Use actual logical counts as static host launch bounds. LC is exact;
  * P is a proven upper bound (all incoming edges, including non-phi edges).
  * Keep allocation headroom for subsequent learned lowering. */
    E2I C = b[0]+q[3], O = prod_max(256, 4*C), M = prod_max(512, 8*C), S = prod_max(256, 4*C), TXT = 15*M,
    OBJ = prod_max(65536, 2*TXT+128*(q[1]+prepared->front.ast.N+S)+4096);
    /* COFF has a smaller output-buffer contract than ELF. This caps only
  * allocation headroom; the device layout still rejects an object that
  * does not fit. Do not cap the logical object size or emitted bytes. */
    if (win && OBJ>32000000) {
        fprintf(stderr, "Win64 object allocation bound: %lld -> 32000000 bytes\n", (long long) OBJ);
        OBJ = 32000000;
    }
    if (O>1000000 || M>2000000 || TXT>32000000 || OBJ>64000000 || q[0]*((3*C+31)/32)>32000000) {
        fprintf(stderr, "automatic lowering capacities exceed current runtime bounds\n");
        return 1;
    }
    *c = (CompilationCapacity) {
        q[0], q[1], q[2], q[3], prod_max(1, q[4]), b[0], prod_max(1, b[1]), O, S, M, TXT, OBJ, 64
    } ;
    printf("Automatic GPU Plan: tokens=%lld functions=%lld blocks=%lld values=%lld events=%lld edges=%lld local_cells=%lld phi_capacity=%lld parser_window=%lld\n",
    T, q[1], q[0], q[2], q[3], q[4], b[0], c->P, W);
    return 0;
}

