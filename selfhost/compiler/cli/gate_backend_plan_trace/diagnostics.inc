/* Rejection reports, capture writers and profiling. */
static double wall_seconds(void);
/* Diagnostic only: inspect rejected declarations, after final rejection.
 * No readback or host decisions on successful production compilation. */
static void explain_declarations(IO *io, const PlannedSourceCompilation *source) {
    const FrontendResult *f = &source->front;
    E2I ac = 0, tc = 0;
    unsigned sigst = 0, staticst = 0;
    if (cuda_download(io->cuda, &ac, f->ast.count, 8) || cuda_download(io->cuda, &tc, f->lex.count,
    8) || cuda_download(io->cuda, &sigst, source->analysis.sig.status, 4) || cuda_download(io->cuda,
    &staticst, source->static_data.status, 4) || ac<1 || ac>f->ast.N || ac>250000 || tc<1 || tc>f->lex.T || tc>125000 || (!sigst && !staticst)) return ;
    E2I *nodes = malloc((size_t) ac*9*8), *lex = malloc((size_t) tc*4*8), *sig = malloc((size_t) ac*10*8),
    *st = malloc((size_t) ac*7*8), *types = malloc((size_t) ac*9*8);
    if (!nodes || !lex || !sig || !st || !types) goto finish;
    if (cuda_download(io->cuda, nodes, f->ast.nodes, (size_t) ac*9*8) || cuda_download(io->cuda, lex,
    f->lex.rows, (size_t) tc*4*8) || cuda_download(io->cuda, sig, source->analysis.sig.rows, (size_t) ac*10*8) || cuda_download(io->cuda,
    st, source->static_data.rows, (size_t) ac*7*8) || cuda_download(io->cuda, types, source->analysis.fp.types,
    (size_t) ac*9*8)) goto finish;
    for (E2I i = 0; i<ac; i++) {
        E2I *n = nodes+9*i, *s = sig+10*i, *d = st+7*i, *t = types+9*i;
        if (!(sigst && s[0] && !s[2]) && !(staticst && d[0] && !d[1])) continue;
        E2I tok = n[1], lo = n[2], hi = n[3];
        fprintf(stderr, "rejected %s%s AST=%lld token=%lld name_bytes=%lld:%lld span_bytes=%lld:%lld type_valid=%lld type=%lld qualifiers=%lld params=%lld variadic=%lld static=%lld external=%lld\n",
        sigst && s[0] && !s[2] ? "signature":"", staticst && d[0] && !d[1] ? "static-data":"", (long long) i,
        (long long) tok, (long long)(tok >= 0 && tok<tc ? lex[4*tok]:-1), (long long)(tok >= 0 && tok<tc ? lex[4*tok+1]:-1),
        (long long)(lo >= 0 && lo<tc ? lex[4*lo]:-1), (long long)(hi>0 && hi <= tc ? lex[4*(hi-1)+1]:-1),
        (long long) t[0], (long long) t[1], (long long) t[3], (long long) s[8], (long long) s[5], (long long) s[3],
        (long long) s[4]);
    }
    finish:free(nodes);
    free(lex);
    free(sig);
    free(st);
    free(types);
}

/* Only inspect status words after the device has rejected the final object. */
static void explain_rejection(IO *io, const E17AUSource *unit, unsigned status) {
    const PlannedSourceCompilation *source = e17au_source_compilation(unit);
    const E2FinalSSA *final = e17au_source_final(unit);
    if (status&(1u<<20)) fprintf(stderr, "Win64 source gate rejected a token or span\n");
    if (status&4u) fprintf(stderr, "SSA acceptance check failed\n");
    if (status&8u) fprintf(stderr, "SSA counts exceed the packet bounds\n");
    if (source && (status&1u)) {
        fprintf(stderr, "Plan producer rejected (bit 1)\n");
        E2I partition = 0;
        if (!cuda_download(io->cuda, &partition, source->front.partition.status, sizeof partition)) fprintf(stderr,
        "parser partition status %lld (expected 1)\n", (long long) partition);
        if (partition != 1) {
            const SyntaxPartition *p = &source->front.partition;
            if (p->B == 1 && p->windows>0 && p->windows <= 125000 && p->reports) {
                E2I *rep = malloc((size_t) p->windows*6*8);
                if (rep && !cuda_download(io->cuda, rep, p->reports, (size_t) p->windows*6*8)) for (E2I k = 0; k<p->windows; k++) {
                    E2I *v = rep+6*k;
                    if (v[2] || v[1]>v[0]) fprintf(stderr, "partition window %lld tokens %lld:%lld active=%lld local_status=%lld local_cst=%lld top_level=%lld\n",
                    (long long) k, (long long) v[0], (long long) v[1], (long long) v[2], (long long) v[3], (long long) v[4],
                    (long long) v[5]);
                }
                free(rep);
            }
        }
        const E2I *counts[] = {source->front.lex.count, source->front.partition.count, source->front.ast.count} ;
        const char *countnames[] = {"tokens", "CST", "AST"} ;
        for (size_t k = 0; k<LEN(counts); k++) {
            E2I n = -1;
            if (counts[k] && !cuda_download(io->cuda, &n, counts[k], sizeof n)) fprintf(stderr, "%s count %lld\n",
            countnames[k], (long long) n);
        }
        const unsigned *words[] = {source->front.meta.status, source->front.token.status, source->front.ast.status,
        source->front.structure.status, source->analysis.layout.status, source->analysis.sig.status, source->expressions.status,
        source->static_data.status, source->plan.status} ;
        const char *names[] = {"metadata", "tokens", "AST", "structure", "layout", "signatures", "expressions",
        "static data", "semantic plan"} ;
        for (size_t k = 0; k<LEN(words); k++) {
            unsigned word = 0;
            if (words[k] && !cuda_download(io->cuda, &word, words[k], sizeof word)) fprintf(stderr, "%s status 0x%x\n",
            names[k], word);
        }
    }
    if (source && (status&1u)) explain_declarations(io, source);
    if (source && (status&2u)) {
        const E2Plan *bounded = e17au_source_plan(unit);
        E2I actual[6] = {0} , gated[6] = {0} ;
        if (bounded && source->plan.plan.counts && !cuda_download(io->cuda, actual, source->plan.plan.counts,
        sizeof actual) && !cuda_download(io->cuda, gated, bounded->counts, sizeof gated)) {
            fprintf(stderr, "Plan counts actual: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",
            (long long) actual[0], (long long) actual[1], (long long) actual[2], (long long) actual[3], (long long) actual[4],
            (long long) actual[5]);
            fprintf(stderr, "Plan capacity: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",
            (long long) bounded->K, (long long) bounded->F, (long long) bounded->V, (long long) bounded->E, (long long) bounded->G,
            (long long) bounded->A);
            if (actual[0]>0 && gated[0] == 0) fprintf(stderr, "Plan capacity gate rejected counts before SSA validation\n");
        }
    }
    if (final && (status&2u)) {
        unsigned word = 0;
        fprintf(stderr, "SSA producer rejected (bit 2)\n");
        if (!cuda_download(io->cuda, &word, final->ssa.producer, sizeof word)) fprintf(stderr, "SSA status 0x%x\n",
        word);
    }
}

#include "ssa_trace.h"
/* Optional post-compilation research capture. Never supplies compilation input. */
static int xxtrace_blob(IO*x, const char*dir, int unit, const char*name, const void*src, size_t n) {
    char path[4096];
    int k = snprintf(path, sizeof path, "%s/unit%d_%s", dir, unit, name);
    if (k<0 || (size_t) k >= sizeof path || n>128u*1024u*1024u || (!src && n)) {
        fprintf(stderr, "xxhash blob rejected %s bytes=%llu src=%p\n", name, (unsigned long long) n, src);
        return 1;
    }
    unsigned char *buf = malloc(n ? n:1);
    if (!buf) return 1;
    int rc = n ? cuda_download(x->cuda, buf, src, n):0;
    if (!rc) {
        FILE*f = fopen(path, "wb");
        if (!f) rc = 1;
        else {
            if (fwrite(buf, 1, n, f) != n) rc = 1;
            if (fclose(f)) rc = 1;
            if (rc) remove(path);
        }
    }
    if (rc) fprintf(stderr, "xxhash blob failed %s bytes=%llu rc=%d\n", name, (unsigned long long) n, rc);
    free(buf);
    return rc;
}

static int xxtrace_ssa(IO*x, const char*dir, int unit, const char*prefix, const E2SSA*s) {
    if (!s || s->B != 1 || s->C<1 || s->C>1000000 || s->E<0 || s->E>s->C || s->K<1 || s->K>4096 || s->P<0 || s->P>1000000) return 1;
    E2I ct[8];
    if (cuda_download(x->cuda, ct, s->counts, sizeof ct) || ct[0]<0 || ct[0]>s->C) return 1;
    size_t n = (size_t) ct[0];
    char key[100];
    int rc = 0;
#define XXS(name,ptr,bytes) do{snprintf(key,sizeof key,"%s_%s",prefix,name);rc|=xxtrace_blob(x,dir,unit,key,ptr,bytes);}while(0)
    XXS("counts.i64", s->counts, 64);
    XXS("rows.i64", s->rows, n*7*8);
    XXS("args.i64", s->args, n*32*8);
    XXS("live.u8", s->live, n);
    XXS("mem.i64", s->mem, n*8);
    XXS("call.i64", s->call, n*8);
    XXS("targets.i64", s->targets, n*2*8);
    XXS("blocks.i64", s->blocks, (size_t) s->K*4*8);
    XXS("edges.i64", s->edges, (size_t) s->G*2*8);
    XXS("order.i64", s->order, (size_t) s->E*8);
    XXS("phi.i64", s->phi, (size_t) s->P*3*8);
    XXS("producer.u32", s->producer, (size_t) s->B*4);
#undef XXS
    return rc;
}

static void xxtrace_compilation(IO*x, int unit, const E2FinalSSA*before, const E2Compilation*c) {
    const char*dir = getenv("NCC_XXHASH_TRACE_DIR");
    if (!dir || !*dir) return ;
    int rc = 0;
    const E2Result*r = &c->allocated;
    E2I m = 0, p = 0;
    if (r->B != 1 || r->V<1 || r->V>3000000 || cuda_download(x->cuda, &m, r->count, 8) || cuda_download(x->cuda,
    &p, r->phys_count, 8) || m<0 || m>r->O || p<0 || p>r->H) {
        fprintf(stderr, "xxhash diagnostic: invalid counts\n");
        return ;
    }
    E2I bc[8] = {0} , ac[8] = {0} ;
    if (before && before->ssa.counts) cuda_download(x->cuda, bc, before->ssa.counts, sizeof bc);
    if (c->final.ssa.counts) cuda_download(x->cuda, ac, c->final.ssa.counts, sizeof ac);
    fprintf(stderr, "xxhash diagnostic counts: before C=%lld P=%lld V=%lld; after C=%lld P=%lld V=%lld; MIR=%lld physical=%lld\n",
    (long long) bc[0], (long long) bc[4], (long long) bc[2], (long long) ac[0], (long long) ac[4], (long long) ac[2],
    (long long) m, (long long) p);
    rc|=xxtrace_ssa(x, dir, unit, "before", before ? &before->ssa:NULL);
    rc|=xxtrace_ssa(x, dir, unit, "after", &c->final.ssa);
    if (before && before->active) rc|=xxtrace_blob(x, dir, unit, "before_active.u8", before->active, (size_t) bc[0]);
    if (c->final.active) rc|=xxtrace_blob(x, dir, unit, "after_active.u8", c->final.active, (size_t) ac[0]);
    if (c->final.reach) rc|=xxtrace_blob(x, dir, unit, "after_reach.u8", c->final.reach, (size_t) c->final.ssa.K);
    if (c->final.rep) rc|=xxtrace_blob(x, dir, unit, "after_rep.i64", c->final.rep, (size_t) ac[0]*8);
    if (before && before->lp) rc|=xxtrace_blob(x, dir, unit, "before_lp.i64", before->lp, (size_t)(before->ssa.K+1)*8);
    if (before && before->rep) rc|=xxtrace_blob(x, dir, unit, "before_rep.i64", before->rep, (size_t) bc[0]*8);
#define XXM(name,ptr,bytes) rc|=xxtrace_blob(x,dir,unit,name,ptr,bytes)
    XXM("mir_headers.i64", r->headers, (size_t) m*16*8);
    XXM("mir_operands.i64", r->operands, (size_t) m*14*8);
    XXM("homes.i64", r->home, (size_t) r->V*8);
    XXM("owners.i64", r->owner, (size_t) r->V*8);
    XXM("width.i64", r->width, (size_t) r->V*8);
    XXM("bank.i64", r->bank, (size_t) r->V*8);
    XXM("begin.i64", r->begin, (size_t) r->V*8);
    XXM("end.i64", r->end, (size_t) r->V*8);
    XXM("frame.i64", r->frame, (size_t) r->F*8);
    XXM("saved.i64", r->saved, (size_t) r->F*8);
    XXM("physical_headers.i64", r->phys_headers, (size_t) p*16*8);
    XXM("physical_operands.i64", r->phys_operands, (size_t) p*14*8);
    XXM("machine_fn_size.i64", c->machine.fn_size, (size_t) r->F*8);
    XXM("machine_fn_offsets.i64", c->machine.fn_offsets, (size_t)(r->F+1)*8);
    XXM("machine_count.i64", c->machine.count, 8);
    XXM("machine_headers.i64", c->machine.headers, (size_t) c->machine.M*8*8);
    XXM("machine_operands.i64", c->machine.operands, (size_t) c->machine.M*21*8);
    XXM("machine_text.u8", c->machine.text, (size_t) c->machine.TEXT);
#undef XXM
    fprintf(stderr, "xxhash diagnostic: %s; MIR=%lld physical=%lld V=%lld F=%lld\n", rc ? "incomplete":"complete",
    m, p, r->V, r->F);
}

static int profile_phase(IO*x, const char*name, double*start) {
    if (!x->profile) return 0;
    int rc = x->rt->sync(x->rt->user);
    double now = wall_seconds();
    printf("profile phase=%s seconds=%.6f\n", name, now-*start);
    *start = now;
    return rc;
}

static void profile_stats(IO*x) {
    if (!x->profile || !x->cuda) return ;
    CudaRuntimeStats s;
    if (!read_cuda_runtime_stats(x->cuda, &s, 1)) printf("profile counters launches=%llu allocations=%llu allocated_bytes=%llu releases=%llu syncs=%llu lookup_probes=%llu cache_misses=%llu h2d_calls=%llu h2d_bytes=%llu d2h_calls=%llu d2h_bytes=%llu d2d_calls=%llu d2d_bytes=%llu driver_allocations=%llu driver_releases=%llu pool_hits=%llu pool_cached_bytes=%llu graph_captures=%llu graph_replays=%llu graph_kernel_replays=%llu\n",
    s.launches, s.allocations, s.allocated_bytes, s.releases, s.syncs, s.lookup_probes, s.cache_misses,
    s.h2d_calls, s.h2d_bytes, s.d2h_calls, s.d2h_bytes, s.d2d_calls, s.d2d_bytes, s.driver_allocations,
    s.driver_releases, s.pool_hits, s.pool_cached_bytes, s.graph_captures, s.graph_replays, s.graph_kernel_replays);
}

