static int compile(IO*x, int count, char**args, int packed, long tiles, int win, int sched, int defuse,
int apply, const char*pe_entry, const char*pe_out) {
    if (count<1 || count>8 || (x->batch_lanes && count>x->batch_lanes) || count+x->links>8 || (!pe_entry && (x->links || x->imports)) || (!win && x->imports)) return 1;
    int rc = 1, rejected = 0;
    LiveSchedulingAssets schedules[8] = {{0} } ;
    E17AVBatch*batch = NULL;
    E17AWObjects*objects = NULL;
    E2Compilation windows[8] = {{0} } ;
    E2Object image = {0} ;
    E17BIPreprocess pp[8] = {{0} } ;
    PlannedSourceCompilation *prepared = NULL;
    int data_only[8] = {0} ;
    FrontendInput inputs[8];
    CompilationCapacity caps[8];
    E17AWJob jobs[8];
    RegionalCandidates candidates[8];
    InlineTileWorkspace works[8];
    unsigned char*src = NULL, *zero = NULL, *blob = NULL;
    FILE*out = NULL;
    double phase = wall_seconds();
    if (x->automatic) {
        prepared = calloc((size_t) count, sizeof *prepared);
        if (!prepared) goto done;
    }
    if (x->profile) {
        CudaRuntimeStats unused;
        read_cuda_runtime_stats(x->cuda, &unused, 1);
    }
#include "bind_job_assets.inc"
    for (int j = 0; j<count; j++) {
        long functions = 0;
        if (x->automatic) {
            if (prod_prepare(x, args[3*j], win, base, g, f, opts, pow, inputs+j, caps+j, prepared+j, pp+j)) {
                rc = 3;
                goto done;
            }
            functions = (long) caps[j].F;
            data_only[j] = caps[j].F == 0;
        } else {
            size_t n;
            E2I cap = x->source_cap ? x->source_cap:(x->large && !x->raw ? 4000000:512);
            E2I file_cap = x->raw && (x->headers || x->macro_source) ? 524288:cap;
            src = readfile(args[3*j], (size_t) file_cap, &n);
            if (!src) {
                fprintf(stderr, "input missing, empty, or exceeds %lld bytes: %s\n", (long long) file_cap, args[3*j]);
                rc = 3;
                goto done;
            }
            E2I N = x->raw ? cap:(E2I) n, T = x->token_cap ? x->token_cap:N;
            if (T>N) T = N;
            zero = calloc((size_t) T, 1);
            if (!zero) goto done;
            void*dsrc = x->raw && (x->headers || x->macro_source) ? NULL:upload(x, src, n), *di = upload(x, zero,
            (size_t) T), *dl = NULL;
            free(zero);
            zero = NULL;
            if ((!dsrc && !(x->raw && (x->headers || x->macro_source))) || !di) goto done;
            if (x->raw) {
                int err = (x->headers || x->macro_source) ? catalog(x, src, n, win, pp+j):e17bi_preprocess(x->rt, dsrc,
                (E2I) n, N, win, pp+j);
                if (err) {
                    fprintf(stderr, "device preprocessing launch failed: %d\n", err);
                    goto done;
                }
                dsrc = pp[j].source;
                dl = pp[j].length;
            } else dl = upload(x, &N, sizeof N);
            free(src);
            src = NULL;
            if (!dl) goto done;
            char*end;
            functions = strtol(args[3*j+2], &end, 10);
            if (*end || functions<1 || functions>(x->large ? 4096:8)) goto done;
            inputs[j] = (FrontendInput) {
                1, N, T, ASSET_K, ASSET_Q, ASSET_L, dl, (const E2I*)((uintptr_t) base+ASSET_lex), (const E2I*)((uintptr_t) base+ASSET_meta),
                (const E2I*)((uintptr_t) base+ASSET_prec), dsrc, di, 0, g, f, opts
            } ;
            inputs[j].target_long_bytes = win ? 4:8;
            if (x->large) {
                PartitionOptions*o = &inputs[j].options;
                o->rows = x->cst_cap ? x->cst_cap:512*((T+511)/512);
                if (x->parser_window) {
                    E2I W = x->parser_window;
                    o->window = W;
                    o->target = W/2;
                    o->local_rows = 8*W+1;
                    o->chart = 256*(W+1);
                    o->edges = 64*W;
                    o->epochs = (int)(2*W+128);
                }
            }
            E2I scale = x->large ? (inputs[j].options.rows+511)/512:1;
            E2I K = x->cfg_cap ? x->cfg_cap:63*scale;
            if (K<functions) K = functions;
            if (K>4096) {
                fprintf(stderr, "CFG capacity exceeds inherited SSA limit of 4096; specify --cfg-capacity\n");
                goto done;
            }
            caps[j] = x->large ? (CompilationCapacity) {
                K, functions, 128*scale, 512*scale, 256*scale, 512*scale, 1024*scale, 4096*scale, 2048*scale, 8192*scale,
                122880*scale, 524288*scale, 64
            }
            :(CompilationCapacity) {
                32, functions, 32, 256, 64, 256, 512, 2048, 512, 2048, 30720, 262144, 64
            } ;
            if (x->ssa_local_cap) {
                caps[j].LC = x->ssa_local_cap;
                E2I min_order = 4*(caps[j].LC+caps[j].E);
                if (caps[j].O<min_order) caps[j].O = min_order;
            }
        }
        if (data_only[j]) continue;
        E2I Q = 3*(caps[j].LC+caps[j].E);
        int C = 12, tile = x->k5regions && x->region_tile ? (int) x->region_tile:24;
        RegionalCandidates cand = {.C = C} ;
        InlineTileWorkspace inline_work = {0} ;
        E2I*history = reserve(x, (size_t) caps[j].F*cfg.rounds*sizeof(E2I));
#define R(field,n) do{(field)=reserve(x,(size_t)(n)*sizeof(*(field)));if(!(field))goto done;}while(0)
        if (!history) goto done;
        if (!(x->automatic && win && !x->optimizer_report)) {
            R(cand.op, Q*C);
            R(cand.width, Q*C);
            R(cand.value, Q*C);
            R(cand.ref, Q*C*2);
            R(cand.count, Q);
            R(cand.ids, Q*C);
            R(cand.leaf, Q*2);
            R(cand.reason, Q);
            R(cand.meta, Q*7);
            R(cand.keep, Q*C);
            R(cand.prefix, Q);
            R(inline_work.length, Q);
            R(inline_work.code, Q*C*64);
            R(inline_work.proposal, Q*5);
            R(inline_work.chosen, Q);
        }
#undef R
        jobs[j] = (E17AWJob) {
            history, &candidates[j], &works[j], tile, tiles ? tiles:(Q+tile-1)/tile
        } ;
        candidates[j] = cand;
        works[j] = inline_work;
        if (tiles<0 || tiles>(Q+tile-1)/tile) goto done;
        if (x->optimizer_report) {
            E2I z = 0;
            void*aa[] = {&Q, &z, &works[j].chosen} ;
            if (x->rt->launch(x->rt->user, "ncc_e2_fill", (unsigned) Q, 1, aa)) goto done;
            if (x->recover) {
                whole_used[j] = reserve(x, (size_t) functions*4);
                r13_used[j] = reserve(x, (size_t) functions*8);
                if (!whole_used[j] || !r13_used[j]) goto done;
                unsigned u = 0;
                E2I nf = functions;
                void*bb[] = {&nf, &u, &whole_used[j]} , *cc[] = {&nf, &z, &r13_used[j]} ;
                if (x->rt->launch(x->rt->user, "ncc_e2_fill_u", (unsigned) functions, 1, bb) || x->rt->launch(x->rt->user,
                "ncc_e2_fill", (unsigned) functions, 1, cc)) goto done;
            }
        }
    }
    if (profile_phase(x, "prepare", &phase)) goto done;
    int err = 0;
    int all_data = 1;
    for (int j = 0; j<count; j++) if (!data_only[j]) all_data = 0;
    if (all_data && win) {
        fprintf(stderr, "data-only path entering\n");
        for (int j = 0; j<count; j++) {
            E2Plan dp;
            E2SymbolInput ds;
            fprintf(stderr, "data-only finish unit %d F=%lld\n", j, (long long) caps[j].F);
            err = finish_source_plan(x->rt, inputs+j, caps+j, prepared+j, &dp, &ds);
            fprintf(stderr, "data-only finish rc=%d\n", err);
            if (err) fprintf(stderr, "data-only symbol preparation failed %d\n", err);
            if (!err) err = e17aw_lower_data_only(x->rt, &ds, caps[j].N, caps[j].M, caps[j].OBJ, windows+j);
            if (err) break;
        }
        if (err) {
            fprintf(stderr, "data-only backend failed %d\n", err);
            goto done;
        }
        goto object_output;
    }
    if (x->profile) {
        printf("stage: begin frontend and SSA\n");
        fflush(stdout);
    }
    /* A finite monotone liveness graph can add at most C rows. */
    int live_rounds = 128;
    if (x->cooperative && packed) for (int j = 0; j<count; j++) {
        E2I rows = caps[j].LC+caps[j].E;
        if (rows>live_rounds) live_rounds = (int) rows;
    }
    if (x->chain_ssa) printf("E37 functional-chain SSA closure enabled\n");
    err = e17av_compile_prepared_batch(x->rt, 0, 0, inputs, caps, count, pow, 256, 128, live_rounds, packed,
    prepared, &batch);
    if (err) {
        fprintf(stderr, "batch source failed %d\n", err);
        goto done;
    }
    if (profile_phase(x, "frontend_ssa", &phase)) goto done;
    /* Failure-only SSA snapshot for the migration audit. This is deliberately
  * after the producer commit and before backend work; it never feeds a
  * compiler decision and is enabled only by NCC_SSA_TRACE_DIR. */
    if (getenv("NCC_SSA_TRACE_DIR")) for (int j = 0; j<count; j++) {
        const E17AUSource*u = e17av_batch_source(batch, j);
        const E2FinalSSA*f = e17au_source_final(u);
        unsigned ss = 0;
        E2I c[8] = {0} ;
        if (f && !cuda_download(x->cuda, &ss, f->ssa.producer, sizeof ss) && ss&1024u && !cuda_download(x->cuda,
        c, f->ssa.counts, sizeof c)) ssa_trace_failure(x, u, c);
    }
    if (x->diagnostic_no_cfg) {
        for (int j = 0; j<count; j++) {
            const E17AUSource *u = e17av_batch_source(batch, j);
            const E2FinalSSA *f = e17au_source_final(u);
            unsigned ss = 0;
            E2I c[8] = {0} ;
            if (!f || cuda_download(x->cuda, &ss, f->ssa.producer, sizeof ss) || cuda_download(x->cuda, c,
            f->ssa.counts, sizeof c)) goto done;
            printf("diagnostic SSA unit=%d status=0x%x counts=%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n", j, ss, (long long) c[0],
            (long long) c[1], (long long) c[2], (long long) c[3], (long long) c[4], (long long) c[5], (long long) c[6],
            (long long) c[7]);
            if (ss) {
                if (ss&1024u) ssa_trace_failure(x, u, c);
                rc = 3;
                goto done;
            }
        }
        fprintf(stderr, "DIAGNOSTIC ONLY: E15 learned CFG optimizer omitted; other passes unchanged\n");
    }
    data_output: if (x->profile) {
        printf("stage: begin backend\n");
        fflush(stdout);
    }
    if (win || sched) {
        for (int j = 0; j<count; j++) {
            if (x->recover) {
                recovery.r6_stats = rs[j];
                recovery.post_stats = ps[j];
                recovery.k5_live_stats = ks[j];
                recovery.whole_used = whole_used[j];
                recovery.r13_used = r13_used[j];
            }
            err = win ? (x->k5regions ? e17ca_lower_source(x->rt, e17av_batch_source(batch, j), &a, &cfg, jobs+j,
            windows+j, sched ? schedules+j:NULL):e17bb_lower_source(x->rt, e17av_batch_source(batch, j), &a,
            &cfg, jobs[j].history, windows+j, sched ? schedules+j:NULL)):e17bb_lower_elf(x->rt, e17av_batch_source(batch,
            j), &a, &cfg, jobs+j, windows+j, schedules+j);
            if (err) break;
        }
    } else err = e17aw_lower_batch(batch, x->rt, x->rt, &a, x->diagnostic_no_cfg ? NULL:&cfg, jobs, count,
    &objects);
    if (err) {
        fprintf(stderr, "batch backend failed %d\n", err);
        goto done;
    }
    if (err) {
        fprintf(stderr, "backend failed %d\n", err);
        goto done;
    }
    if (profile_phase(x, "backend", &phase)) goto done;
    if (x->raw) {
        for (int j = 0; j<count; j++) {
            const E2Compilation*cc = (win || sched) ? windows+j:e17aw_unit(objects, j);
            if (!cc || cc->completed != 5) goto done;
            void*ga[] = {&pp[j].status, (void*)&cc->object.status, (void*)&cc->object.count, (void*)&cc->object.valid} ;
            if (x->rt->launch(x->rt->user, "ncc_bi_gate", 1, 1, ga)) goto done;
        }
    }
    if (pe_entry) {
        size_t en = strlen(pe_entry);
        if (!sched || !pe_out || en<1 || en>255) goto done;
        unsigned char*entry = upload(x, pe_entry, en);
        if (!entry) goto done;
        E2Compilation link_units[8] = {{0} } ;
        for (int k = 0; k<count; k++) link_units[k] = windows[k];
        for (int k = 0; k<x->links; k++) if (load_link_object(x, x->link_path[k], x->link_member[k], win, link_units+count+k)) {
            fprintf(stderr, "external object input failed: %s\n", x->link_path[k]);
            goto done;
        }
        int total = count+x->links;
        if (win && x->imports) {
            void*cat = import_catalog(x);
            if (!cat) goto done;
            err = e17bk_pe_link(x->rt, link_units, total, entry, (E2I) en, (E2I) x->imports, cat, &image);
        } else if (win) err = e17bg_pe_link(x->rt, link_units, total, entry, (E2I) en, &image);
        else if (x->links) err = e17bk_elf_link(x->rt, link_units, total, entry, (E2I) en, &image);
        else err = e17bh_elf_link(x->rt, link_units, total, entry, (E2I) en, &image);
        if (err) {
            fprintf(stderr, "resident executable link launch failed %d\n", err);
            goto done;
        }
        if (x->rt->sync(x->rt->user)) goto done;
        unsigned status;
        unsigned char valid;
        E2I size;
        if (cuda_download(x->cuda, &status, image.status, 4) || cuda_download(x->cuda, &valid, image.valid,
        1) || cuda_download(x->cuda, &size, image.count, 8)) goto done;
        if (status || !valid || size<512 || size>image.capacity) {
            fprintf(stderr, "resident executable link rejected: %u\n", status);
            rc = 3;
            goto done;
        }
        blob = malloc((size_t) size);
        if (!blob || cuda_download(x->cuda, blob, image.bytes, (size_t) size) || (win ? memcmp(blob, "MZ",
        2):memcmp(blob, "\177ELF", 4))) goto done;
        out = fopen(pe_out, "wb");
        if (!out) goto done;
        size_t wrote = fwrite(blob, 1, (size_t) size, out);
        int closed = fclose(out);
        out = NULL;
        if (wrote != (size_t) size || closed) goto done;
        printf("resident %s image: %lld bytes; %d compilation units, %d external objects\n", win ? "PE":"ELF",
        size, count, x->links);
        rc = 0;
        goto done;
    }
    object_output: if (x->rt->sync(x->rt->user)) goto done;
    for (int j = 0; j<count; j++) {
        const E2Compilation*cc = (win || sched) ? windows+j:e17aw_unit(objects, j);
        if (!cc || cc->completed != 5) goto done;
        unsigned st = 0;
        unsigned char valid = 0;
        E2I size = 0;
        if ((!data_only[j] && cuda_download(x->cuda, &st, cc->final.ssa.producer, 4)) || cuda_download(x->cuda,
        &valid, cc->object.valid, 1) || cuda_download(x->cuda, &size, cc->object.count, 8)) goto done;
        if (st) {
            if (valid || size != 0) {
                fprintf(stderr, "rejected unit has valid object or count\n");
                goto done;
            }
            printf("unit %d rejected: %u\n", j, st);
            explain_rejection(x, e17av_batch_source(batch, j), st);
            rejected = 1;
            continue;
        }
        if (win && !valid) {
            unsigned char sv = 0, mv = 0;
            if (cuda_download(x->cuda, &sv, cc->symbols.valid, 1) || cuda_download(x->cuda, &mv, cc->machine.valid,
            1)) goto done;
            printf("unit %d rejected: Win64 backend symbols_valid=%u machine_valid=%u", j, sv, mv);
            if (size != 0) goto done;
            prod_trace_ra(x, &cc->allocated);
            const unsigned*stages[] = {cc->allocated.mir_status, cc->allocated.ra_status, cc->symbols.status, cc->machine.status,
            cc->object.status} ;
            const char*names[] = {"MIR", "RA", "symbols", "machine", "COFF"} ;
            for (size_t k = 0; k<LEN(stages); k++) {
                if (cuda_download(x->cuda, &st, stages[k], 4)) goto done;
                printf(" %s=0x%x", names[k], st);
            }
            printf("\n");
            rejected = 1;
            continue;
        }
        const unsigned*statuses[] = {cc->allocated.mir_status, cc->allocated.ra_status, cc->symbols.status, cc->machine.status,
        cc->object.status} ;
        for (size_t k = 0; k<LEN(statuses); k++) {
            if (cuda_download(x->cuda, &st, statuses[k], 4) || st) {
                fprintf(stderr, "unit %d backend status %zu=%u\n", j, k, st);
                goto done;
            }
        }
        if (!valid || size<4 || size>caps[j].OBJ) goto done;
        blob = malloc((size_t) size);
        if (!blob || cuda_download(x->cuda, blob, cc->object.bytes, (size_t) size) || (win ? (blob[0] != 0x64 || blob[1] != 0x86):memcmp(blob,
        "\177ELF", 4))) goto done;
        out = fopen(args[3*j+1], x->exclusive ? "wbx":"wb");
        if (!out) {
            perror(args[3*j+1]);
            goto done;
        }
        size_t wrote = fwrite(blob, 1, (size_t) size, out);
        int closed = fclose(out);
        out = NULL;
        free(blob);
        blob = NULL;
        if (wrote != (size_t) size || closed) {
            fprintf(stderr, "incomplete object write to %s\n", args[3*j+1]);
            if (x->exclusive) remove(args[3*j+1]);
            goto done;
        }
        /* The migration boundary is the completed native SSA packet, immediately
   * before symbol/physical emission.  The source packet is immutable and is
   * intentionally earlier than the native E15/G4B17R transactions; capturing
   * it here made the native "optimized SSA" witness incomparable with the
   * Python post-transaction packet. */
        xxtrace_compilation(x, j, &cc->final, cc);
#include "report_unit.inc"
    }
    if (x->k5live) {
        for (int j = 0; j<count; j++) {
            E2I q[3];
            if (cuda_download(x->cuda, q, ks[j], 24)) goto done;
            printf("K5 live unit %d windows=%lld committed=%lld rows_removed=%lld (all windows tiled)\n", j, q[0],
            q[1], q[2]);
        }
    }
    if (profile_phase(x, "output", &phase)) goto done;
    rc = rejected ? 3:0;
    done:if (prepared) {
        for (int k = 0; k<count; k++) if (prepared[k].completed) e17ad_release(x->rt, prepared+k);
        free(prepared);
    }
    if (image.storage.allocation_count) {
        int e = e2_object_release(x->rt, &image);
        if (!rc && e) rc = 1;
    }
    if (out) fclose(out);
    free(src);
    free(zero);
    free(blob);
    if (win || sched) for (int j = 0; j<count; j++) {
        int e = e2_compile_release(x->rt, windows+j);
        if (!rc && e) rc = 1;
    }
    {
        int e = e17aw_release(objects);
        if (!rc && e) rc = 1;
        e = e17av_batch_release(batch);
        if (!rc && e) rc = 1;
    }
    for (int k = 0; k<count; k++) {
        int e = e17bi_release(x->rt, pp+k);
        if (!rc && e) rc = 1;
    }
    if (profile_phase(x, "cleanup", &phase) && !rc) rc = 1;
    return rc;
}

