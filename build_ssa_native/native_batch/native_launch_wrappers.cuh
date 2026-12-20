// Generated typed launch wrappers.
inline int ncc_launch_r9_compact_marks(unsigned ncc_grid, unsigned ncc_block, long long V, const long long*owner, long long*out) {

    void *ncc_args[] = { &V, &owner, &out };
    return ncc_native_launch("ncc_native_r9_compact_marks", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_finish(unsigned ncc_grid, unsigned ncc_block, long long V, const long long*owner, const long long*scan, long long*out) {

    void *ncc_args[] = { &V, &owner, &scan, &out };
    return ncc_native_launch("ncc_native_r9_compact_finish", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_inverse(unsigned ncc_grid, unsigned ncc_block, long long V, long long cap, const long long*packed, const long long*owner, long long*out) {

    void *ncc_args[] = { &V, &cap, &packed, &owner, &out };
    return ncc_native_launch("ncc_native_r9_compact_inverse", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_i64(unsigned ncc_grid, unsigned ncc_block, long long cap, long long V, const long long*inverse, const long long*src, long long*dst, long long fill) {

    void *ncc_args[] = { &cap, &V, &inverse, &src, &dst, &fill };
    return ncc_native_launch("ncc_native_r9_compact_i64", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_u8(unsigned ncc_grid, unsigned ncc_block, long long cap, long long V, const long long*inverse, const unsigned char*src, unsigned char*dst, unsigned char fill) {
    unsigned int ncc_wide_fill = (unsigned int)fill;
    void *ncc_args[] = { &cap, &V, &inverse, &src, &dst, &ncc_wide_fill };
    return ncc_native_launch("ncc_native_r9_compact_u8", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_bits(unsigned ncc_grid, unsigned ncc_block, long long K, long long cap, long long Wfull, long long Wcompact, const long long*inverse, const unsigned*src, unsigned*dst) {

    void *ncc_args[] = { &K, &cap, &Wfull, &Wcompact, &inverse, &src, &dst };
    return ncc_native_launch("ncc_native_r9_compact_bits", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_phi(unsigned ncc_grid, unsigned ncc_block, long long V, long long cap, const long long*packed, const long long*counts, const long long*src, long long*dst) {

    void *ncc_args[] = { &V, &cap, &packed, &counts, &src, &dst };
    return ncc_native_launch("ncc_native_r9_compact_phi", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_home(unsigned ncc_grid, unsigned ncc_block, long long V, long long cap, const long long*packed, const long long*owner, const long long*compact, long long*home) {

    void *ncc_args[] = { &V, &cap, &packed, &owner, &compact, &home };
    return ncc_native_launch("ncc_native_r9_compact_home", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_bounds(unsigned ncc_grid, unsigned ncc_block, long long K, long long V, long long O, const long long*key, long long*bound) {

    void *ncc_args[] = { &K, &V, &O, &key, &bound };
    return ncc_native_launch("ncc_native_r9_bounds", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_base_order(unsigned ncc_grid, unsigned ncc_block, long long V, const long long*ids, const long long*endkey, const long long*candidate, const long long*existing, long long*ordered_end, long long*ordered_candidate, long long*ordered_existing) {

    void *ncc_args[] = { &V, &ids, &endkey, &candidate, &existing, &ordered_end, &ordered_candidate, &ordered_existing };
    return ncc_native_launch("ncc_native_r9_base_order", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_base_filter_values(unsigned ncc_grid, unsigned ncc_block, long long V, const long long*ids, const long long*ordered_end, const long long*ordered_candidate, const long long*home, long long*out) {

    void *ncc_args[] = { &V, &ids, &ordered_end, &ordered_candidate, &home, &out };
    return ncc_native_launch("ncc_native_r9_base_filter_values", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_base_filter_apply(unsigned ncc_grid, unsigned ncc_block, long long V, const long long*ids, long long*ordered_end, const long long*ordered_candidate, const long long*suffix, long long*candidate) {

    void *ncc_args[] = { &V, &ids, &ordered_end, &ordered_candidate, &suffix, &candidate };
    return ncc_native_launch("ncc_native_r9_base_filter_apply", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_commit(unsigned ncc_grid, unsigned ncc_block, long long V, long long K, const long long*ids, const long long*hs, const unsigned char*good, long long*home) {

    void *ncc_args[] = { &V, &K, &ids, &hs, &good, &home };
    return ncc_native_launch("ncc_native_r9_commit", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_mark_phi(unsigned ncc_grid, unsigned ncc_block, long long P, const long long*phi, const long long*counts, long long V, unsigned*mark) {

    void *ncc_args[] = { &P, &phi, &counts, &V, &mark };
    return ncc_native_launch("ncc_native_r9_mark_phi", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_compact_hulls(unsigned ncc_grid, unsigned ncc_block, long long V, long long K, long long W, long long Wc, const long long*owner, const long long*packed, const unsigned*li, const unsigned*lo, const long long*first, const long long*last, long long*begin, long long*end, long long cap) {

    void *ncc_args[] = { &V, &K, &W, &Wc, &owner, &packed, &li, &lo, &first, &last, &begin, &end, &cap };
    return ncc_native_launch("ncc_native_r9_compact_hulls", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_exclude(unsigned ncc_grid, unsigned ncc_block, long long V, long long C, const long long*rows, const unsigned char*live, const long long*owner, const long long*home, const long long*bank, const long long*width, const long long*object_size, const long long*object_owner, const unsigned*mark, unsigned char*out) {

    void *ncc_args[] = { &V, &C, &rows, &live, &owner, &home, &bank, &width, &object_size, &object_owner, &mark, &out };
    return ncc_native_launch("ncc_native_r9_exclude", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_base_prepare(unsigned ncc_grid, unsigned ncc_block, long long V, long long O, long long pass, const long long*headers, const long long*count, const long long*owner, const long long*begin, const long long*end, const long long*bank, const long long*home, long long*key, long long*ids, long long*endkey, long long*candidate, long long*existing) {

    void *ncc_args[] = { &V, &O, &pass, &headers, &count, &owner, &begin, &end, &bank, &home, &key, &ids, &endkey, &candidate, &existing };
    return ncc_native_launch("ncc_native_r9_base_prepare", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_base_choose(unsigned ncc_grid, unsigned ncc_block, long long O, long long V, const long long*ids, const long long*sorted_key, const long long*prefix, const long long*suffix, const long long*endkey, const long long*begin, const long long*owner, const long long*candidate, long long*home) {

    void *ncc_args[] = { &O, &V, &ids, &sorted_key, &prefix, &suffix, &endkey, &begin, &owner, &candidate, &home };
    return ncc_native_launch("ncc_native_r9_base_choose", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_safe(unsigned ncc_grid, unsigned ncc_block, long long V, long long O, long long F, const long long*headers, const long long*operands, const long long*count, const long long*owner, const long long*begin, const long long*end, unsigned char*out) {

    void *ncc_args[] = { &V, &O, &F, &headers, &operands, &count, &owner, &begin, &end, &out };
    return ncc_native_launch("ncc_native_r9_safe", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_prepare(unsigned ncc_grid, unsigned ncc_block, long long V, long long K, long long O, long long W, const long long*owner, const long long*block, const long long*begin, const long long*end, const long long*packed, const long long*first, const long long*last, const long long*home, const long long*bank, const unsigned*li, const unsigned*lo, const unsigned*use, const unsigned*defs, const unsigned*eu, const unsigned*mark, long long*key, long long*ids, long long*original, unsigned char*local, unsigned char*safe, unsigned char*excluded, unsigned*active) {

    void *ncc_args[] = { &V, &K, &O, &W, &owner, &block, &begin, &end, &packed, &first, &last, &home, &bank, &li, &lo, &use, &defs, &eu, &mark, &key, &ids, &original, &local, &safe, &excluded, &active };
    return ncc_native_launch("ncc_native_r9_prepare", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_gather(unsigned ncc_grid, unsigned ncc_block, long long V, long long O, const long long*ids, const long long*key, const long long*block, const long long*end, const long long*home, const long long*bank, const unsigned char*local, const unsigned char*safe, const unsigned char*excluded, const long long*lower, const long long*upper, long long*start, long long*stop, long long*up, long long*hs, long long*bs, unsigned char*ls, unsigned char*ss, unsigned char*es) {

    void *ncc_args[] = { &V, &O, &ids, &key, &block, &end, &home, &bank, &local, &safe, &excluded, &lower, &upper, &start, &stop, &up, &hs, &bs, &ls, &ss, &es };
    return ncc_native_launch("ncc_native_r9_gather", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r9_run_block(unsigned ncc_grid, unsigned ncc_block, long long V, long long W, const long long*bound, const long long*start, const long long*stop, const long long*up, long long*home, const long long*bank, const unsigned char*safe, const unsigned char*exc, const long long*orig, const unsigned char*local, const long long*inverse, const unsigned*active, long long*a, long long*b, unsigned char*cand, unsigned char*good, void*scratch) {

    void *ncc_args[] = { &V, &W, &bound, &start, &stop, &up, &home, &bank, &safe, &exc, &orig, &local, &inverse, &active, &a, &b, &cand, &good, &scratch };
    return ncc_native_launch("ncc_native_r9_run_block", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r20_fixed_finish(unsigned ncc_grid, unsigned ncc_block, const long long*good, const unsigned*bad, long long*out) {

    void *ncc_args[] = { &good, &bad, &out };
    return ncc_native_launch("ncc_native_r20_fixed_finish", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_r13_unmap(unsigned ncc_grid, unsigned ncc_block, long long N, const long long*ids, const long long*accepted, long long*full) {

    void *ncc_args[] = { &N, &ids, &accepted, &full };
    return ncc_native_launch("ncc_native_r7_r13_unmap", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_region_free(unsigned ncc_grid, unsigned ncc_block, long long C, const long long*flags, const long long*prefix, long long*freeid) {

    void *ncc_args[] = { &C, &flags, &prefix, &freeid };
    return ncc_native_launch("ncc_native_r7_region_free", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_choose_next(unsigned ncc_grid, unsigned ncc_block, const long long *list, int n, const int *valid, const int *lp, const int *sp, const int *ids, unsigned char *used, long long *p) {

    void *ncc_args[] = { &list, &n, &valid, &lp, &sp, &ids, &used, &p };
    return ncc_native_launch("ncc_native_choose_next", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_region_flags(unsigned ncc_grid, unsigned ncc_block, long long C, long long O, const long long*n, const long long*cand, const long long*tab, long long*flags, long long*freeflags) {

    void *ncc_args[] = { &C, &O, &n, &cand, &tab, &flags, &freeflags };
    return ncc_native_launch("ncc_native_r7_region_flags", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_region_choose(unsigned ncc_grid, unsigned ncc_block, long long O, const long long*n, const long long*cand, const long long*rank, const long long*freeid, const long long*freecount, const unsigned*bad, long long*map, long long*keep, long long*stats) {

    void *ncc_args[] = { &O, &n, &cand, &rank, &freeid, &freecount, &bad, &map, &keep, &stats };
    return ncc_native_launch("ncc_native_r7_region_choose", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_r13_flags(unsigned ncc_grid, unsigned ncc_block, long long F, const long long*meta, long long*flags) {

    void *ncc_args[] = { &F, &meta, &flags };
    return ncc_native_launch("ncc_native_r7_r13_flags", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r7_r13_scatter(unsigned ncc_grid, unsigned ncc_block, long long F, const long long*meta, const long long*prefix, long long*packed, long long*ids) {

    void *ncc_args[] = { &F, &meta, &prefix, &packed, &ids };
    return ncc_native_launch("ncc_native_r7_r13_scatter", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_r20_region_mask(unsigned ncc_grid, unsigned ncc_block, long long Q, long long F, const long long*meta, const unsigned*changed, const unsigned*bad, long long*length) {

    void *ncc_args[] = { &Q, &F, &meta, &changed, &bad, &length };
    return ncc_native_launch("ncc_native_r20_region_mask", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates>
inline int ncc_launch_collect_calls(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, long long *list, unsigned *num) {

    void *ncc_args[] = { &s.producer, &s.C, &s.counts, &s.live, &s.rows, &list, &num };
    return ncc_native_launch("ncc_native_collect_calls", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates>
inline int ncc_launch_capacity_gate(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, void* p, const unsigned char*active, const long long*rep) {

    void *ncc_args[] = { &s.counts, &s.C, &s.E, &p, &active, &rep };
    return ncc_native_launch("ncc_native_capacity_gate", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates, typename NccAggregated>
inline int ncc_launch_stage_write(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, NccAggregated d, const void* p, unsigned char*active, long long*rep) {

    void *ncc_args[] = { &s.counts, &s.producer, &s.C, &s.rows, &s.args, &s.targets, &s.mem, &s.call, &s.live, &s.phi, &s.P, &s.E, &s.order, &d.counts, &d.producer, &d.C, &d.rows, &d.args, &d.targets, &d.mem, &d.call, &d.live, &d.P, &d.phi, &d.E, &d.order, &p, &active, &rep };
    return ncc_native_launch("ncc_native_stage_write", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregatea, typename NccAggregateb>
inline int ncc_launch_stage_commit(unsigned ncc_grid, unsigned ncc_block, NccAggregatea a, NccAggregateb b, const void* p, unsigned*stats) {

    void *ncc_args[] = { &a.counts, &a.C, &a.rows, &a.args, &a.targets, &a.mem, &a.call, &a.live, &a.P, &a.phi, &a.E, &a.order, &b.counts, &b.rows, &b.args, &b.targets, &b.mem, &b.call, &b.live, &b.phi, &b.order, &p, &stats };
    return ncc_native_launch("ncc_native_stage_commit", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_ncc_unified_ssa_cfg_literal(unsigned ncc_grid, unsigned ncc_block, long long C, long long K, long long*rows, long long*args, long long*targets, const unsigned char*live) {

    void *ncc_args[] = { &C, &K, &rows, &args, &targets, &live };
    return ncc_native_launch("ncc_native_ncc_unified_ssa_cfg_literal", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_ncc_unified_ssa_r13_flags(unsigned ncc_grid, unsigned ncc_block, long long F, const long long*meta, long long*accepted) {

    void *ncc_args[] = { &F, &meta, &accepted };
    return ncc_native_launch("ncc_native_ncc_unified_ssa_r13_flags", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregatec>
inline int ncc_launch_r20_region_flags(unsigned ncc_grid, unsigned ncc_block, long long Q, NccAggregatec c, long long*flags) {

    void *ncc_args[] = { &Q, &c.reason, &c.meta, &flags };
    return ncc_native_launch("ncc_native_r20_region_flags", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates, typename NccAggregatem>
inline int ncc_launch_r20_region_diff(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, NccAggregatem m, const long long*old_n, const long long*old_order, const long long*old_ro, const long long*old_h, const long long*old_o, unsigned*changed, unsigned*bad) {

    void *ncc_args[] = { &s.C, &s.counts, &s.producer, &s.live, &s.rows, &s.F, &m.count, &m.mir_status, &m.O, &m.row_offsets, &m.row_order, &m.headers, &m.operands, &old_n, &old_order, &old_ro, &old_h, &old_o, &changed, &bad };
    return ncc_native_launch("ncc_native_r20_region_diff", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates>
inline int ncc_launch_r20_fixed_check(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, const long long*good, const long long*bind, unsigned*bad) {

    void *ncc_args[] = { &s.counts, &s.producer, &s.C, &s.P, &s.live, &s.rows, &s.args, &s.mem, &s.phi, &good, &bind, &bad };
    return ncc_native_launch("ncc_native_r20_fixed_check", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_biasrelu(unsigned ncc_grid, unsigned ncc_block, float *x, const float *bias, int rows, int n) {

    void *ncc_args[] = { &x, &bias, &rows, &n };
    return ncc_native_launch("ncc_native_biasrelu", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_locator_decision(unsigned ncc_grid, unsigned ncc_block, const float*x, const float*b, int*result, int n) {

    void *ncc_args[] = { &x, &b, &result, &n };
    return ncc_native_launch("ncc_native_locator_decision", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_selector_decision(unsigned ncc_grid, unsigned ncc_block, const float*x, const float*b, int*result, int n) {

    void *ncc_args[] = { &x, &b, &result, &n };
    return ncc_native_launch("ncc_native_selector_decision", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15_keep(unsigned ncc_grid, unsigned ncc_block, long long O, const long long*n, const int*take, int*keep) {

    void *ncc_args[] = { &O, &n, &take, &keep };
    return ncc_native_launch("ncc_native_g15_keep", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15_pack(unsigned ncc_grid, unsigned ncc_block, long long O, const int*take, const int*keep, const int*prefix, const unsigned*stats, const long long*h, const long long*o, long long*dh, long long*do_) {

    void *ncc_args[] = { &O, &take, &keep, &prefix, &stats, &h, &o, &dh, &do_ };
    return ncc_native_launch("ncc_native_g15_pack", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15_commit(unsigned ncc_grid, unsigned ncc_block, long long O, long long C, long long K, const int*keep, const int*prefix, const unsigned*stats, const long long*dh, const long long*do_, long long*h, long long*o, long long*ro, long long*bo, long long*n) {

    void *ncc_args[] = { &O, &C, &K, &keep, &prefix, &stats, &dh, &do_, &h, &o, &ro, &bo, &n };
    return ncc_native_launch("ncc_native_g15_commit", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15b_imm_drop(unsigned ncc_grid, unsigned ncc_block, long long O, const int*take, const long long*idef, int*drop) {

    void *ncc_args[] = { &O, &take, &idef, &drop };
    return ncc_native_launch("ncc_native_g15b_imm_drop", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15b_imm_keep(unsigned ncc_grid, unsigned ncc_block, long long O, const long long*n, const int*drop, int*keep) {

    void *ncc_args[] = { &O, &n, &drop, &keep };
    return ncc_native_launch("ncc_native_g15b_imm_keep", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_g15b_imm_pack(unsigned ncc_grid, unsigned ncc_block, long long O, const int*take, const long long*ival, const int*keep, const int*prefix, const unsigned*stats, const long long*h, const long long*o, long long*dh, long long*do_) {

    void *ncc_args[] = { &O, &take, &ival, &keep, &prefix, &stats, &h, &o, &dh, &do_ };
    return ncc_native_launch("ncc_native_g15b_imm_pack", ncc_grid, ncc_block, ncc_args);
}

template<typename NccAggregates>
inline int ncc_launch_g15_refs(unsigned ncc_grid, unsigned ncc_block, NccAggregates s, long long O, const long long*n, const unsigned*status, const long long*h, const long long*o, const long long*guard, unsigned*su, unsigned*mu, unsigned*prot, unsigned*defs) {

    void *ncc_args[] = { &s.C, &s.counts, &s.producer, &s.P, &s.live, &s.args, &s.mem, &s.call, &s.phi, &O, &n, &status, &h, &o, &guard, &su, &mu, &prot, &defs };
    return ncc_native_launch("ncc_native_g15_refs", ncc_grid, ncc_block, ncc_args);
}

inline int ncc_launch_ncc_g4b16c_keep_kernel(unsigned ncc_grid, unsigned ncc_block, long long rows, const long long *count, const unsigned *drop, long long *keep) {

    void *ncc_args[] = { &rows, &count, &drop, &keep };
    return ncc_native_launch("ncc_native_ncc_g4b16c_keep_kernel", ncc_grid, ncc_block, ncc_args);
}
