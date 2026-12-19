/* Inside compile(). Model descriptors are stack-owned for the entire job. */
void*base = asset(x, "assets/transformation_banks/blocks_emit_masks/assets/frontend.i64", ASSET_BYTES);
void*w = asset(x, "assets/weights/native_e6/assets/n18_weights.f32", 5380), *sa = asset(x, "assets/transformation_banks/native_e6/assets/ssa_program.i64",
64), *mi = asset(x, "assets/transformation_banks/native_e6/assets/mir_program.i64", 1152), *md = asset(x,
"assets/transformation_banks/native_e6/assets/mir_drop.i64", 32);
const E2I*pow = asset(x, "assets/transformation_banks/decimal_power_table/power_table.bin", 45504);
if (!base || !w || !sa || !mi || !md || !pow) {
    fprintf(stderr, "input or asset upload failed\n");
    goto done;
}

#define T(k) ((const E2I*)((uintptr_t)base+ASSET_##k))
ChartGrammar g = {T(g0), T(g1), T(g2), T(g3), T(g4), T(g5), T(g6), T(g7), !x->full_chart, x->cooperative} ;
TypeForestGrammar f = {T(f0), T(f1), T(f2), T(f3), T(f4), T(f5), T(f6)} ;
PartitionOptions opts = {32, 64, 128, 513, 16640, 4096, 96, ASSET_ROOT, 96} ;
#undef T
BackendOptimizationAssets a = {w, sa, mi, md, 0} ;
RecoveredOptimizationAssets recovery = {0} ;
GraphRewriteAssets k5 = {0} ;
InstructionSelectionAssets g3c = {0} ;
AllocationRefinementModel r6 = {0} ;
FunctionDecisionAssets r13 = {0} ;
E2I *rs[8] = {0} , *ps[8] = {0} , *ks[8] = {0} ;
unsigned *whole_used[8] = {0} ;
E2I *r13_used[8] = {0} ;
if (x->recover) {
    if (!win && !sched) goto done;
    for (int k = 0; k<count; k++) {
        rs[k] = reserve(x, 16);
        ps[k] = reserve(x, 112);
        if (x->k5live) {
            ks[k] = reserve(x, 24);
            if (!ks[k]) goto done;
        }
        if (!rs[k] || !ps[k]) goto done;
    }
    recovery.epilogue = asset(x, "assets/transformation_banks/native_e7/assets/native.i64", 224);
    recovery.forward = asset(x, "assets/transformation_banks/native_e7/assets/forward.i64", 32);
    recovery.delete_program = asset(x, "assets/transformation_banks/native_e7/assets/delete.i64", 32);
    if (!recovery.epilogue || !recovery.forward || !recovery.delete_program) goto done;
    {
        const char*names[] = {"r6_locator.enc.0.weight.f32", "r6_locator.enc.0.bias.f32", "r6_locator.enc.2.weight.f32",
        "r6_locator.enc.2.bias.f32", "r6_locator.att.in_proj_weight.f32", "r6_locator.att.in_proj_bias.f32",
        "r6_locator.att.out_proj.weight.f32", "r6_locator.att.out_proj.bias.f32", "r6_locator.out.weight.f32",
        "r6_locator.out.bias.f32", "r6_selector.net.0.weight.f32", "r6_selector.net.0.bias.f32", "r6_selector.net.2.weight.f32",
        "r6_selector.net.2.bias.f32", "r6_selector.net.4.weight.f32", "r6_selector.net.4.bias.f32"} ;
        size_t sizes[] = {27264, 192, 6144, 128, 12288, 384, 4096, 128, 256, 4, 36608, 256, 12288, 192, 2880,
        60} ;
        const float**dst[] = {&r6.e0w, &r6.e0b, &r6.e1w, &r6.e1b, &r6.qkvw, &r6.qkvb, &r6.aw, &r6.ab, &r6.ow,
        &r6.ob, &r6.s0w, &r6.s0b, &r6.s1w, &r6.s1b, &r6.s2w, &r6.s2b} ;
        for (int i = 0; i<16; i++) {
            char path[128];
            snprintf(path, sizeof path, "assets/weights/native_e8/assets/%s", names[i]);
            *dst[i] = asset(x, path, sizes[i]);
            if (!*dst[i]) goto done;
        }
        r6.bank = asset(x, "assets/transformation_banks/native_e8/assets/r6_bank.i64", 120);
        r6.C = 15;
        if (!r6.bank) goto done;
        recovery.r6 = &r6;
        if (!win || x->k5win) {
            if (load_k5(x, &k5)) goto done;
            recovery.k5 = &k5;
        }
        if (load_r13(x, &r13)) goto done;
        recovery.r13 = &r13;
    }
    g3c.templates = asset(x, "assets/transformation_banks/isel_ids_templates/assets/templates.i64", 2880);
    g3c.cost = asset(x, "assets/weights/isel_ids_templates/assets/cost.f32", 53764);
    if (!g3c.templates || !g3c.cost) goto done;
    recovery.g3c = &g3c;
    recovery.address = asset(x, "assets/weights/address_weights/assets/weights.f32", 317828);
    if (!recovery.address) goto done;
    recovery.g2_ranker = asset(x, "assets/weights/copies_global_phi/assets/g2_ranker.f32", 580);
    recovery.g4b12_cost = asset(x, "assets/weights/copies_global_phi/assets/g4b12_cost.f32", 3588);
    if (!recovery.g2_ranker || !recovery.g4b12_cost) goto done;
    if (win) {
        recovery.fixed = asset(x, "assets/transformation_banks/loop_fixed_fuse_runtime/assets/fixed.bin", BU_BYTES);
        recovery.whole_region = asset(x, "assets/transformation_banks/regions_layout_dispatch/assets/regions.bin",
        BV_BYTES);
        if (!recovery.fixed || !recovery.whole_region) goto done;
    }
    a.recovery = &recovery;
}

ControlFlowRewriteAssets cfg = {0} ;
cfg.bank = asset(x, "assets/transformation_banks/native_e14/assets/cfg_bank.i64", 128);
cfg.neural = 1;
cfg.rounds = 4;
if (!cfg.bank) goto done;
const char*netnames[] = {"locator", "selector"} ;
DenseDecisionNetwork*nets[] = {&cfg.locator, &cfg.selector} ;
for (int k = 0; k<2; k++) {
    size_t w[] = {128*96*4, 96*96*4, 96*(k ? 4:1)*4} , b[] = {96*4, 96*4, (k ? 4:1)*4} ;
    for (int j = 0; j<3; j++) {
        char path[100];
        snprintf(path, sizeof path, "assets/weights/native_e14/assets/%s_weight%d.f32", netnames[k], j);
        nets[k]->w[j] = asset(x, path, w[j]);
        snprintf(path, sizeof path, "assets/weights/native_e14/assets/%s_bias%d.f32", netnames[k], j);
        nets[k]->b[j] = asset(x, path, b[j]);
        if (!nets[k]->w[j] || !nets[k]->b[j]) goto done;
    }
}

if (sched) {
    LiveSchedulingAssets q = {0} ;
    q.defuse_apply = apply;
    q.bank.count = asset(x, "assets/transformation_banks/features_counts_length/assets/counts.i64", 18*8);
    q.bank.length = asset(x, "assets/transformation_banks/features_counts_length/assets/length.i64", 18*4*8);
    q.bank.shape = asset(x, "assets/transformation_banks/features_counts_length/assets/shape.u8", 18*4*64);
    q.perm = asset(x, "assets/transformation_banks/features_counts_length/assets/perm.i64", 18*4*8);
    if (!q.bank.count || !q.bank.length || !q.bank.shape || !q.perm) goto done;
    PackedDecisionNetwork*nn[] = {&q.bank.locator, &q.bank.selector} ;
    for (int k = 0; k<2; k++) {
        size_t h = k ? 96:64, c = k ? 18:1;
        const char*name = k ? "selector":"locator";
        char path[100];
        const char*keys[] = {"w0", "b0", "w1", "b1"} ;
        size_t sizes[] = {h*192*4, h*4, c*h*4, c*4} ;
        const float**dst[] = {&nn[k]->w0, &nn[k]->b0, &nn[k]->w1, &nn[k]->b1} ;
        for (int i = 0; i<4; i++) {
            snprintf(path, sizeof path, "assets/weights/native_e13/assets/schedule_%s_%s.f32", name, keys[i]);
            *dst[i] = asset(x, path, sizes[i]);
            if (!*dst[i]) goto done;
        }
    }
    if (defuse) {
        q.defuse.bank = asset(x, "assets/transformation_banks/defuse_bank_bank_transactions/defuse_bank.i64",
        5*5*8);
        if (!q.defuse.bank) goto done;
        PackedDecisionNetwork*dn[] = {&q.defuse.locator, &q.defuse.selector} ;
        for (int k = 0; k<2; k++) {
            size_t h = k ? 96:64, c = k ? 6:1;
            const char*name = k ? "selector":"locator";
            char path[100];
            const char*keys[] = {"w0", "b0", "w1", "b1"} ;
            size_t sizes[] = {h*192*4, h*4, c*h*4, c*4} ;
            const float**dst[] = {&dn[k]->w0, &dn[k]->b0, &dn[k]->w1, &dn[k]->b1} ;
            for (int i = 0; i<4; i++) {
                snprintf(path, sizeof path, "assets/weights/native_e13/assets/defuse_%s_%s.f32", name, keys[i]);
                *dst[i] = asset(x, path, sizes[i]);
                if (!*dst[i]) goto done;
            }
        }
    }
    for (int j = 0; j<count; j++) {
        schedules[j] = q;
        schedules[j].stats = reserve(x, 4*8);
        if (!schedules[j].stats) goto done;
        if (defuse) {
            schedules[j].defuse_stats = reserve(x, 32);
            if (!schedules[j].defuse_stats) goto done;
        }
    }
}

