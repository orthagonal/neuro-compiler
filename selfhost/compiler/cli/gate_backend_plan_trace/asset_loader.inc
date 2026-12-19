/* Validate digests, open CUDA, cache device assets and construct models. */
/* NCC_XR4_BEGIN */
static int xr4_verify_module(void) {
    char got[65];
    if (ak_sha256_file(XR4_MODULE, got) || strcmp(got, XR4_SHA)) {
        fprintf(stderr, "missing or changed XR4 module: %s\n", XR4_MODULE);
        return 1;
    }
    return 0;
}

/* NCC_XR5_BEGIN */
static int xr5_verify_module(void) {
    char got[65];
    if (ak_sha256_file(XR5_MODULE, got) || strcmp(got, XR5_SHA)) {
        fprintf(stderr, "missing or changed XR5 module: %s\n", XR5_MODULE);
        return 1;
    }
    return 0;
}

static int r16_verify_module(void) {
    char got[65];
    if (ak_sha256_file(R16_MODULE, got) || strcmp(got, R16_SHA)) {
        fprintf(stderr, "missing or changed R16 module: %s\n", R16_MODULE);
        return 1;
    }
    return 0;
}

static int r17_verify_module(void) {
    char got[65];
    if (ak_sha256_file(R17_MODULE, got) || strcmp(got, R17_SHA)) {
        fprintf(stderr, "missing or changed R17 module: %s\n", R17_MODULE);
        return 1;
    }
    return 0;
}

static int verify(void) {
    if (xr4_verify_module() || xr5_verify_module() || r16_verify_module() || r17_verify_module()) return 1;
    for (size_t i = 0; i<LEN(ak_files); i++) {
        char got[65];
        if (ak_sha256_file(ak_files[i].path, got) || strcmp(got, ak_files[i].sha)) {
            fprintf(stderr, "missing or changed frozen file: %s expected=%s got=%s\n", ak_files[i].path, ak_files[i].sha,
            got);
            return 1;
        }
    }
    printf("verified %zu frozen modules/assets/n", LEN(ak_files));
    return 0;
}

static int open_cuda(IO*x, const char*override, int win, int sched, int defuse, int pe) {
    const char*modules[LEN(ak_modules)+LEN(ba_modules)+LEN(bb_modules)+LEN(bd_modules)+LEN(bg_modules)+LEN(bh_modules)+LEN(bi_modules)+LEN(bk_modules)+1+1+1+1+1];
    memcpy(modules, ak_modules, sizeof ak_modules);
    size_t nm = LEN(ak_modules);
    if (win) {
        for (size_t k = 0; k<LEN(ba_modules); k++) {
            char sha[65];
            if (ak_sha256_file(ba_modules[k], sha) || strcmp(sha, ba_sha[k])) return 1;
            modules[nm++] = ba_modules[k];
        }
    }
    if (sched) {
        for (size_t k = 0; k<LEN(bb_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bb_modules[k], sha) || strcmp(sha, bb_sha[k])) return 1;
            modules[nm++] = bb_modules[k];
        }
    }
    if (defuse) {
        for (size_t k = 0; k<LEN(bd_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bd_modules[k], sha) || strcmp(sha, bd_sha[k])) return 1;
            modules[nm++] = bd_modules[k];
        }
    }
    if (pe == 1) {
        for (size_t k = 0; k<LEN(bg_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bg_modules[k], sha) || strcmp(sha, bg_sha[k])) return 1;
            modules[nm++] = bg_modules[k];
        }
    }
    if (pe == 2) {
        for (size_t k = 0; k<LEN(bh_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bh_modules[k], sha) || strcmp(sha, bh_sha[k])) return 1;
            modules[nm++] = bh_modules[k];
        }
    }
    if (x->raw) {
        for (size_t k = 0; k<LEN(bi_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bi_modules[k], sha) || strcmp(sha, bi_sha[k])) return 1;
            modules[nm++] = bi_modules[k];
        }
    }
    if (pe && x->links) {
        for (size_t k = 0; k<LEN(bk_modules); k++) {
            char sha[65];
            if (ak_sha256_file(bk_modules[k], sha) || strcmp(sha, bk_sha[k])) return 1;
            modules[nm++] = bk_modules[k];
        }
    }
    if (x->cooperative) {
        char hash[65];
        const char *path = "assets/cubin/sm75/agenda_sm75_agenda/agenda.sm75.cubin";
        if (ak_sha256_file(path, hash) || strcmp(hash, "9fb92174603a305009b3471aacc2b01afe8f54b92e344ecf57bd5709d2fde290")) {
            fprintf(stderr, "missing or changed cooperative CUDA module\n");
            return 1;
        }
        modules[nm++] = path;
    }
    if (xr4_verify_module()) return 1;
    modules[nm++] = XR4_MODULE;
    if (xr5_verify_module()) return 1;
    modules[nm++] = XR5_MODULE;
    if (r16_verify_module()) return 1;
    modules[nm++] = R16_MODULE;
    if (r17_verify_module()) return 1;
    modules[nm++] = R17_MODULE;
    int rc = open_cuda_runtime(&x->cuda, modules, nm, override, 0);
    if (rc) {
        fprintf(stderr, "CUDA module load failed: %d (no fallback)\n", rc);
        return rc;
    }
    x->rt = cuda_device_runtime(x->cuda);
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr4_init"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr4_context"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr4_propose"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr4_commit"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr4_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_init"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_header"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_rank"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_index"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_edges"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_propose"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_reach"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_validate"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_flags"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_scan"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_clear_output"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_pack"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_commit_rows"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_commit_meta"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_xr5_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r15_isel"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r15_isel_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_rotate_plan"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_rotate_commit"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_rotate_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_lower_mask"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_lower_restore"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_encode_mask"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_encode_restore"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_rotate_changed"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_encoded_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_mir_select"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_mir_commits"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_mir_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_ra_probe"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_ra_report"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r16_ra_teacher_capture"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r17_ra_propose"))) return rc;
    if ((rc = resolve_cuda_kernel(x->cuda, "ncc_r17_ra_report"))) return rc;
    /* NCC_XR5_END */
    /* NCC_XR4_END */
    if (x->chain_ssa && (rc = enable_cuda_ssa_chaining(x->cuda))) return rc;
    if (x->graphs && (rc = enable_cuda_graphs(x->cuda))) {
        fprintf(stderr, "CUDA graph setup failed: %d (no fallback)\n", rc);
        return rc;
    }
    if (x->pool && (rc = enable_cuda_memory_pool(x->cuda, 128u*1024u*1024u))) return rc;
    if (x->cooperative) {
        rc = enable_cuda_agendas(x->cuda);
        if (rc) {
            fprintf(stderr, "cooperative frontend setup failed: %d\n", rc);
            return rc;
        }
        printf("cooperative CUDA chart and forest enabled\n");
    }
    if (x->batch_lanes) {
        rc = enable_cuda_batch_lanes(x->cuda, (unsigned) x->batch_lanes);
        if (rc) {
            fprintf(stderr, "D512 batch lane setup failed: %d\n", rc);
            return rc;
        }
        printf("D512 independent lanes=%d\n", x->batch_lanes);
    }
    for (size_t i = 0; i<LEN(ak_entries); i++) {
        rc = resolve_cuda_kernel(x->cuda, ak_entries[i]);
        if (rc) {
            fprintf(stderr, "CUDA entry unresolved: %s (%d)\n", ak_entries[i], rc);
            return rc;
        }
    }
    if (win) for (size_t k = 0; k<LEN(ba_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, ba_entries[k]))) return rc;
    if (sched) for (size_t k = 0; k<LEN(bb_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bb_entries[k]))) return rc;
    if (defuse) for (size_t k = 0; k<LEN(bd_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bd_entries[k]))) return rc;
    if (pe == 1) for (size_t k = 0; k<LEN(bg_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bg_entries[k]))) return rc;
    if (pe == 2) for (size_t k = 0; k<LEN(bh_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bh_entries[k]))) return rc;
    if (x->raw) for (size_t k = 0; k<LEN(bi_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bi_entries[k]))) return rc;
    if (pe && x->links) for (size_t k = 0; k<LEN(bk_entries); k++) if ((rc = resolve_cuda_kernel(x->cuda, bk_entries[k]))) return rc;
    printf("resolved %zu required entries in %zu modules\n", LEN(ak_entries)+(win ? LEN(ba_entries):0)+(sched ? LEN(bb_entries):0)+(defuse ? LEN(bd_entries):0)+(pe == 1 ? LEN(bg_entries):pe == 2 ? LEN(bh_entries):0)+(x->raw ? LEN(bi_entries):0)+(pe && x->links ? LEN(bk_entries):0),
    nm);
    return 0;
}

static void* reserve(IO*x, size_t n) {
    void*d = 0;
    if (x->n == LEN(x->owned) || !n || x->rt->alloc(x->rt->user, &d, n)) return 0;
    x->owned[x->n++] = d;
    return d;
}

static void* upload(IO*x, const void*buf, size_t n) {
    void*d = reserve(x, n);
    if (!d || cuda_upload(x->cuda, d, buf, n)) return 0;
    return d;
}

static void*asset_uncached(IO*x, const char*path, size_t n) {
    size_t sz;
    void*p = readfile(path, n, &sz), *d = 0;
    if (p && sz == n) {
        /* Hash the bytes that will actually be uploaded once. The previous path
   * performed a second file read and a second SHA-256 pass for extension
   * assets, even though the first pass already covered the exact bytes. */
        AkSHA256 s;
        unsigned char h[32];
        char hex[65];
        static const char digits[] = "0123456789abcdef";
        ak_sha256_init(&s);
        ak_sha256_update(&s, p, n);
        ak_sha256_final(&s, h);
        for (size_t i = 0; i<32; i++) {
            hex[2*i] = digits[h[i]>>4];
            hex[2*i+1] = digits[h[i]&15];
        }
        hex[64] = 0;
        for (size_t i = 0; i<LEN(ak_files); i++) if (!strcmp(path, ak_files[i].path) && !strcmp(hex, ak_files[i].sha)) {
            d = upload(x, p, n);
            break;
        }
        if (!d) for (size_t i = 0; i<LEN(ext_files); i++) if (!strcmp(path, ext_files[i].path) && !strcmp(hex,
        ext_files[i].sha)) {
            d = upload(x, p, n);
            break;
        }
    }
    free(p);
    return d;
}

/* Assets are immutable verified numerical tables. The persistent owner is
 * disjoint from per-job scratch, source and output allocations. */
static void*asset(IO*x, const char*path, size_t n) {
    if (!x->persistent) return asset_uncached(x, path, n);
    for (size_t i = 0; i<x->ncached; i++) if (!strcmp(path, x->cache[i].path)) return n == x->cache[i].bytes ? x->cache[i].data:NULL;
    if (x->ncached >= LEN(x->cache) || strlen(path) >= sizeof x->cache[0].path) return NULL;
    void*d = asset_uncached(x, path, n);
    if (!d) return NULL;
    if (!x->n || x->owned[x->n-1] != d) return NULL;
    x->n--;
    CachedAsset*a = x->cache+x->ncached++;
    strcpy(a->path, path);
    a->bytes = n;
    a->data = d;
    return d;
}

static int load_r13(IO*x, FunctionDecisionAssets*a) {
    a->bank.K = 750;
    a->bank.L = 511;
    a->bank.M = 460;
    a->bank.R = 12;
    a->bank.pattern = asset(x, "assets/transformation_banks/bank_first_kinds/assets/pattern.i64", 3066000);
    if (!a->bank.pattern) return 1;
    a->bank.roles = asset(x, "assets/transformation_banks/bank_first_kinds/assets/roles.i64", 3066000);
    if (!a->bank.roles) return 1;
    a->bank.types = asset(x, "assets/transformation_banks/bank_first_kinds/assets/kinds.i64", 3066000);
    if (!a->bank.types) return 1;
    a->bank.first = asset(x, "assets/transformation_banks/bank_first_kinds/assets/first.i64", 72000);
    if (!a->bank.first) return 1;
    a->bank.length = asset(x, "assets/transformation_banks/bank_first_kinds/assets/length.i64", 6000);
    if (!a->bank.length) return 1;
    a->bank.target = asset(x, "assets/transformation_banks/bank_first_kinds/assets/target.i64", 2760000);
    if (!a->bank.target) return 1;
    a->bank.target_roles = asset(x, "assets/transformation_banks/bank_first_kinds/assets/target_roles.i64",
    2760000);
    if (!a->bank.target_roles) return 1;
    a->bank.outlength = asset(x, "assets/transformation_banks/bank_first_kinds/assets/outlen.i64", 6000);
    if (!a->bank.outlength) return 1;
    a->bank.locator_w0 = asset(x, "assets/weights/bank_first_kinds/assets/locator_0.weight.f32", 196608);
    if (!a->bank.locator_w0) return 1;
    a->bank.locator_b0 = asset(x, "assets/weights/bank_first_kinds/assets/locator_0.bias.f32", 768);
    if (!a->bank.locator_b0) return 1;
    a->bank.locator_w1 = asset(x, "assets/weights/bank_first_kinds/assets/locator_2.weight.f32", 768);
    if (!a->bank.locator_w1) return 1;
    a->bank.locator_b1 = asset(x, "assets/weights/bank_first_kinds/assets/locator_2.bias.f32", 4);
    if (!a->bank.locator_b1) return 1;
    a->bank.selector_w0 = asset(x, "assets/weights/bank_first_kinds/assets/selector_0.weight.f32", 393216);
    if (!a->bank.selector_w0) return 1;
    a->bank.selector_b0 = asset(x, "assets/weights/bank_first_kinds/assets/selector_0.bias.f32", 1536);
    if (!a->bank.selector_b0) return 1;
    a->bank.selector_w1 = asset(x, "assets/weights/bank_first_kinds/assets/selector_2.weight.f32", 1152000);
    if (!a->bank.selector_w1) return 1;
    a->bank.selector_b1 = asset(x, "assets/weights/bank_first_kinds/assets/selector_2.bias.f32", 3000);
    if (!a->bank.selector_b1) return 1;
    a->features = asset(x, "assets/weights/memory_cfg_placement_alternative/assets/features.f4", 4096);
    if (!a->features) return 1;
    a->queries = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/query.i8",
    16352);
    if (!a->queries) return 1;
    a->kinds = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/kind.i8", 16352);
    if (!a->kinds) return 1;
    a->lengths = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/length.i8",
    32);
    if (!a->lengths) return 1;
    a->expected = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/expected.i8",
    14720);
    if (!a->expected) return 1;
    a->expected_lengths = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/expected_len.i8",
    32);
    if (!a->expected_lengths) return 1;
    a->alternative = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/alternative.i8",
    14720);
    if (!a->alternative) return 1;
    a->alternative_lengths = asset(x, "assets/transformation_banks/memory_cfg_placement_alternative/assets/alternative_len.i8",
    32);
    if (!a->alternative_lengths) return 1;
    return 0;
}

static int load_k5(IO*x, GraphRewriteAssets*a) {
    a->root.C = 657;
    a->root.K = 150;
    a->dest.C = 657;
    a->root.kind = asset(x, "assets/transformation_banks/native_e8/assets/root_kind.i64", 162936);
    if (!a->root.kind) return 1;
    a->root.literal = asset(x, "assets/transformation_banks/native_e8/assets/root_literal.i64", 162936);
    if (!a->root.literal) return 1;
    a->root.same = asset(x, "assets/transformation_banks/native_e8/assets/root_same.i64", 162936);
    if (!a->root.same) return 1;
    a->root.widths = asset(x, "assets/transformation_banks/native_e8/assets/root_widths.i64", 21024);
    if (!a->root.widths) return 1;
    a->root.bucket = asset(x, "assets/transformation_banks/native_e8/assets/root_bucket.i64", 14400);
    if (!a->root.bucket) return 1;
    a->dest.kind = a->root.kind;
    a->dest.literal = a->root.literal;
    a->dest.same = a->root.same;
    a->dest.widths = a->root.widths;
    a->dest.length = asset(x, "assets/transformation_banks/native_e9/assets/root_length.i64", 5256);
    if (!a->dest.length) return 1;
    a->dest.dst = asset(x, "assets/transformation_banks/native_e9/assets/root_dst.i64", 504576);
    if (!a->dest.dst) return 1;
    a->full.C = 780;
    a->full.op = asset(x, "assets/transformation_banks/native_e8/assets/full_op.i64", 199680);
    if (!a->full.op) return 1;
    a->full.ref = asset(x, "assets/transformation_banks/native_e8/assets/full_ref.i64", 399360);
    if (!a->full.ref) return 1;
    a->full.fixed = asset(x, "assets/transformation_banks/native_e8/assets/full_fixed.i64", 199680);
    if (!a->full.fixed) return 1;
    a->full.val = asset(x, "assets/transformation_banks/native_e8/assets/full_val.i64", 199680);
    if (!a->full.val) return 1;
    a->full.out = asset(x, "assets/transformation_banks/native_e8/assets/full_out.i64", 199680);
    if (!a->full.out) return 1;
    a->full.widths = asset(x, "assets/transformation_banks/native_e8/assets/full_widths.i64", 24960);
    if (!a->full.widths) return 1;
    a->full.act = asset(x, "assets/transformation_banks/native_e8/assets/full_act.i64", 199680);
    if (!a->full.act) return 1;
    a->full.alias = asset(x, "assets/transformation_banks/native_e8/assets/full_alias.i64", 199680);
    if (!a->full.alias) return 1;
    a->full.newop = asset(x, "assets/transformation_banks/native_e8/assets/full_newop.i64", 199680);
    if (!a->full.newop) return 1;
    a->full.newref = asset(x, "assets/transformation_banks/native_e8/assets/full_newref.i64", 399360);
    if (!a->full.newref) return 1;
    a->full.nu = asset(x, "assets/transformation_banks/native_e8/assets/full_nu.i64", 199680);
    if (!a->full.nu) return 1;
    a->full.nr = asset(x, "assets/transformation_banks/native_e8/assets/full_nr.i64", 399360);
    if (!a->full.nr) return 1;
    a->full.lv = asset(x, "assets/transformation_banks/native_e8/assets/full_lv.i64", 199680);
    if (!a->full.lv) return 1;
    a->slice.C = 2707;
    a->slice.op = asset(x, "assets/transformation_banks/native_e8/assets/slice_op.i64", 692992);
    if (!a->slice.op) return 1;
    a->slice.ref = asset(x, "assets/transformation_banks/native_e8/assets/slice_ref.i64", 1385984);
    if (!a->slice.ref) return 1;
    a->slice.fixed = asset(x, "assets/transformation_banks/native_e8/assets/slice_fixed.i64", 692992);
    if (!a->slice.fixed) return 1;
    a->slice.val = asset(x, "assets/transformation_banks/native_e8/assets/slice_val.i64", 692992);
    if (!a->slice.val) return 1;
    a->slice.out = asset(x, "assets/transformation_banks/native_e8/assets/slice_out.i64", 692992);
    if (!a->slice.out) return 1;
    a->slice.widths = asset(x, "assets/transformation_banks/native_e8/assets/slice_widths.i64", 86624);
    if (!a->slice.widths) return 1;
    a->slice.act = asset(x, "assets/transformation_banks/native_e8/assets/slice_act.i64", 692992);
    if (!a->slice.act) return 1;
    a->slice.alias = asset(x, "assets/transformation_banks/native_e8/assets/slice_alias.i64", 692992);
    if (!a->slice.alias) return 1;
    a->slice.newop = asset(x, "assets/transformation_banks/native_e8/assets/slice_newop.i64", 692992);
    if (!a->slice.newop) return 1;
    a->slice.newref = asset(x, "assets/transformation_banks/native_e8/assets/slice_newref.i64", 1385984);
    if (!a->slice.newref) return 1;
    a->slice.nu = asset(x, "assets/transformation_banks/native_e8/assets/slice_nu.i64", 692992);
    if (!a->slice.nu) return 1;
    a->slice.nr = asset(x, "assets/transformation_banks/native_e8/assets/slice_nr.i64", 1385984);
    if (!a->slice.nr) return 1;
    a->slice.lv = asset(x, "assets/transformation_banks/native_e8/assets/slice_lv.i64", 692992);
    if (!a->slice.lv) return 1;
    a->root_net.input = 3350;
    a->root_net.hidden = 128;
    a->root_net.hidden2 = 128;
    a->root_net.classes = 643;
    a->root_net.w0 = asset(x, "assets/weights/native_e8/assets/root_net.0.weight.f32", 1715200);
    if (!a->root_net.w0) return 1;
    a->root_net.b0 = asset(x, "assets/weights/native_e8/assets/root_net.0.bias.f32", 512);
    if (!a->root_net.b0) return 1;
    a->root_net.nw = asset(x, "assets/weights/native_e8/assets/root_net.1.weight.f32", 512);
    if (!a->root_net.nw) return 1;
    a->root_net.nb = asset(x, "assets/weights/native_e8/assets/root_net.1.bias.f32", 512);
    if (!a->root_net.nb) return 1;
    a->root_net.w1 = asset(x, "assets/weights/native_e8/assets/root_net.3.weight.f32", 65536);
    if (!a->root_net.w1) return 1;
    a->root_net.b1 = asset(x, "assets/weights/native_e8/assets/root_net.3.bias.f32", 512);
    if (!a->root_net.b1) return 1;
    a->root_net.w2 = asset(x, "assets/weights/native_e8/assets/root_net.5.weight.f32", 329216);
    if (!a->root_net.w2) return 1;
    a->root_net.b2 = asset(x, "assets/weights/native_e8/assets/root_net.5.bias.f32", 2572);
    if (!a->root_net.b2) return 1;
    a->full_net.input = 4513;
    a->full_net.hidden = 192;
    a->full_net.hidden2 = 128;
    a->full_net.classes = 762;
    a->full_net.w0 = asset(x, "assets/weights/native_e8/assets/full_net.0.weight.f32", 3465984);
    if (!a->full_net.w0) return 1;
    a->full_net.b0 = asset(x, "assets/weights/native_e8/assets/full_net.0.bias.f32", 768);
    if (!a->full_net.b0) return 1;
    a->full_net.nw = asset(x, "assets/weights/native_e8/assets/full_net.1.weight.f32", 768);
    if (!a->full_net.nw) return 1;
    a->full_net.nb = asset(x, "assets/weights/native_e8/assets/full_net.1.bias.f32", 768);
    if (!a->full_net.nb) return 1;
    a->full_net.w1 = asset(x, "assets/weights/native_e8/assets/full_net.3.weight.f32", 98304);
    if (!a->full_net.w1) return 1;
    a->full_net.b1 = asset(x, "assets/weights/native_e8/assets/full_net.3.bias.f32", 512);
    if (!a->full_net.b1) return 1;
    a->full_net.w2 = asset(x, "assets/weights/native_e8/assets/full_net.5.weight.f32", 390144);
    if (!a->full_net.w2) return 1;
    a->full_net.b2 = asset(x, "assets/weights/native_e8/assets/full_net.5.bias.f32", 3048);
    if (!a->full_net.b2) return 1;
    a->slice_net.input = 4513;
    a->slice_net.hidden = 192;
    a->slice_net.hidden2 = 128;
    a->slice_net.classes = 2673;
    a->slice_net.w0 = asset(x, "assets/weights/native_e8/assets/slice_net.0.weight.f32", 3465984);
    if (!a->slice_net.w0) return 1;
    a->slice_net.b0 = asset(x, "assets/weights/native_e8/assets/slice_net.0.bias.f32", 768);
    if (!a->slice_net.b0) return 1;
    a->slice_net.nw = asset(x, "assets/weights/native_e8/assets/slice_net.1.weight.f32", 768);
    if (!a->slice_net.nw) return 1;
    a->slice_net.nb = asset(x, "assets/weights/native_e8/assets/slice_net.1.bias.f32", 768);
    if (!a->slice_net.nb) return 1;
    a->slice_net.w1 = asset(x, "assets/weights/native_e8/assets/slice_net.3.weight.f32", 98304);
    if (!a->slice_net.w1) return 1;
    a->slice_net.b1 = asset(x, "assets/weights/native_e8/assets/slice_net.3.bias.f32", 512);
    if (!a->slice_net.b1) return 1;
    a->slice_net.w2 = asset(x, "assets/weights/native_e8/assets/slice_net.5.weight.f32", 1368576);
    if (!a->slice_net.w2) return 1;
    a->slice_net.b2 = asset(x, "assets/weights/native_e8/assets/slice_net.5.bias.f32", 10692);
    if (!a->slice_net.b2) return 1;
    return 0;
}

