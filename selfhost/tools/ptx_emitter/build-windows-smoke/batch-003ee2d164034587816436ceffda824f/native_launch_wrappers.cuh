// Generated typed launch wrappers.
inline int ncc_launch_r9_compact_marks(unsigned grid, unsigned block, long long V, const long long*owner, long long*out) {

    void *args[] = { &V, &owner, &out };
    return ncc_native_launch("ncc_native_r9_compact_marks", grid, block, args);
}

inline int ncc_launch_r9_compact_finish(unsigned grid, unsigned block, long long V, const long long*owner, const long long*scan, long long*out) {

    void *args[] = { &V, &owner, &scan, &out };
    return ncc_native_launch("ncc_native_r9_compact_finish", grid, block, args);
}

inline int ncc_launch_r9_compact_inverse(unsigned grid, unsigned block, long long V, long long cap, const long long*packed, const long long*owner, long long*out) {

    void *args[] = { &V, &cap, &packed, &owner, &out };
    return ncc_native_launch("ncc_native_r9_compact_inverse", grid, block, args);
}

inline int ncc_launch_r9_compact_i64(unsigned grid, unsigned block, long long cap, long long V, const long long*inverse, const long long*src, long long*dst, long long fill) {

    void *args[] = { &cap, &V, &inverse, &src, &dst, &fill };
    return ncc_native_launch("ncc_native_r9_compact_i64", grid, block, args);
}

inline int ncc_launch_r9_compact_u8(unsigned grid, unsigned block, long long cap, long long V, const long long*inverse, const unsigned char*src, unsigned char*dst, unsigned char fill) {
    unsigned int wide_fill = (unsigned int)fill;
    void *args[] = { &cap, &V, &inverse, &src, &dst, &wide_fill };
    return ncc_native_launch("ncc_native_r9_compact_u8", grid, block, args);
}

inline int ncc_launch_r9_compact_bits(unsigned grid, unsigned block, long long K, long long cap, long long Wfull, long long Wcompact, const long long*inverse, const unsigned*src, unsigned*dst) {

    void *args[] = { &K, &cap, &Wfull, &Wcompact, &inverse, &src, &dst };
    return ncc_native_launch("ncc_native_r9_compact_bits", grid, block, args);
}

inline int ncc_launch_r9_compact_phi(unsigned grid, unsigned block, long long V, long long cap, const long long*packed, const long long*counts, const long long*src, long long*dst) {

    void *args[] = { &V, &cap, &packed, &counts, &src, &dst };
    return ncc_native_launch("ncc_native_r9_compact_phi", grid, block, args);
}

inline int ncc_launch_r9_compact_home(unsigned grid, unsigned block, long long V, long long cap, const long long*packed, const long long*owner, const long long*compact, long long*home) {

    void *args[] = { &V, &cap, &packed, &owner, &compact, &home };
    return ncc_native_launch("ncc_native_r9_compact_home", grid, block, args);
}

inline int ncc_launch_r9_bounds(unsigned grid, unsigned block, long long K, long long V, long long O, const long long*key, long long*bound) {

    void *args[] = { &K, &V, &O, &key, &bound };
    return ncc_native_launch("ncc_native_r9_bounds", grid, block, args);
}

inline int ncc_launch_r9_base_order(unsigned grid, unsigned block, long long V, const long long*ids, const long long*endkey, const long long*candidate, const long long*existing, long long*ordered_end, long long*ordered_candidate, long long*ordered_existing) {

    void *args[] = { &V, &ids, &endkey, &candidate, &existing, &ordered_end, &ordered_candidate, &ordered_existing };
    return ncc_native_launch("ncc_native_r9_base_order", grid, block, args);
}

inline int ncc_launch_r9_base_filter_values(unsigned grid, unsigned block, long long V, const long long*ids, const long long*ordered_end, const long long*ordered_candidate, const long long*home, long long*out) {

    void *args[] = { &V, &ids, &ordered_end, &ordered_candidate, &home, &out };
    return ncc_native_launch("ncc_native_r9_base_filter_values", grid, block, args);
}

inline int ncc_launch_r9_base_filter_apply(unsigned grid, unsigned block, long long V, const long long*ids, long long*ordered_end, const long long*ordered_candidate, const long long*suffix, long long*candidate) {

    void *args[] = { &V, &ids, &ordered_end, &ordered_candidate, &suffix, &candidate };
    return ncc_native_launch("ncc_native_r9_base_filter_apply", grid, block, args);
}

inline int ncc_launch_r9_commit(unsigned grid, unsigned block, long long V, long long K, const long long*ids, const long long*hs, const unsigned char*good, long long*home) {

    void *args[] = { &V, &K, &ids, &hs, &good, &home };
    return ncc_native_launch("ncc_native_r9_commit", grid, block, args);
}

inline int ncc_launch_r9_mark_phi(unsigned grid, unsigned block, long long P, const long long*phi, const long long*counts, long long V, unsigned*mark) {

    void *args[] = { &P, &phi, &counts, &V, &mark };
    return ncc_native_launch("ncc_native_r9_mark_phi", grid, block, args);
}

inline int ncc_launch_r9_compact_hulls(unsigned grid, unsigned block, long long V, long long K, long long W, long long Wc, const long long*owner, const long long*packed, const unsigned*li, const unsigned*lo, const long long*first, const long long*last, long long*begin, long long*end, long long cap) {

    void *args[] = { &V, &K, &W, &Wc, &owner, &packed, &li, &lo, &first, &last, &begin, &end, &cap };
    return ncc_native_launch("ncc_native_r9_compact_hulls", grid, block, args);
}

inline int ncc_launch_r9_exclude(unsigned grid, unsigned block, long long V, long long C, const long long*rows, const unsigned char*live, const long long*owner, const long long*home, const long long*bank, const long long*width, const long long*object_size, const long long*object_owner, const unsigned*mark, unsigned char*out) {

    void *args[] = { &V, &C, &rows, &live, &owner, &home, &bank, &width, &object_size, &object_owner, &mark, &out };
    return ncc_native_launch("ncc_native_r9_exclude", grid, block, args);
}

inline int ncc_launch_r9_base_prepare(unsigned grid, unsigned block, long long V, long long O, long long pass, const long long*headers, const long long*count, const long long*owner, const long long*begin, const long long*end, const long long*bank, const long long*home, long long*key, long long*ids, long long*endkey, long long*candidate, long long*existing) {

    void *args[] = { &V, &O, &pass, &headers, &count, &owner, &begin, &end, &bank, &home, &key, &ids, &endkey, &candidate, &existing };
    return ncc_native_launch("ncc_native_r9_base_prepare", grid, block, args);
}

inline int ncc_launch_r9_base_choose(unsigned grid, unsigned block, long long O, long long V, const long long*ids, const long long*sorted_key, const long long*prefix, const long long*suffix, const long long*endkey, const long long*begin, const long long*owner, const long long*candidate, long long*home) {

    void *args[] = { &O, &V, &ids, &sorted_key, &prefix, &suffix, &endkey, &begin, &owner, &candidate, &home };
    return ncc_native_launch("ncc_native_r9_base_choose", grid, block, args);
}

inline int ncc_launch_r9_safe(unsigned grid, unsigned block, long long V, long long O, long long F, const long long*headers, const long long*operands, const long long*count, const long long*owner, const long long*begin, const long long*end, unsigned char*out) {

    void *args[] = { &V, &O, &F, &headers, &operands, &count, &owner, &begin, &end, &out };
    return ncc_native_launch("ncc_native_r9_safe", grid, block, args);
}

inline int ncc_launch_r9_prepare(unsigned grid, unsigned block, long long V, long long K, long long O, long long W, const long long*owner, const long long*block, const long long*begin, const long long*end, const long long*packed, const long long*first, const long long*last, const long long*home, const long long*bank, const unsigned*li, const unsigned*lo, const unsigned*use, const unsigned*defs, const unsigned*eu, const unsigned*mark, long long*key, long long*ids, long long*original, unsigned char*local, unsigned char*safe, unsigned char*excluded, unsigned*active) {

    void *args[] = { &V, &K, &O, &W, &owner, &block, &begin, &end, &packed, &first, &last, &home, &bank, &li, &lo, &use, &defs, &eu, &mark, &key, &ids, &original, &local, &safe, &excluded, &active };
    return ncc_native_launch("ncc_native_r9_prepare", grid, block, args);
}

inline int ncc_launch_r9_gather(unsigned grid, unsigned block, long long V, long long O, const long long*ids, const long long*key, const long long*block, const long long*end, const long long*home, const long long*bank, const unsigned char*local, const unsigned char*safe, const unsigned char*excluded, const long long*lower, const long long*upper, long long*start, long long*stop, long long*up, long long*hs, long long*bs, unsigned char*ls, unsigned char*ss, unsigned char*es) {

    void *args[] = { &V, &O, &ids, &key, &block, &end, &home, &bank, &local, &safe, &excluded, &lower, &upper, &start, &stop, &up, &hs, &bs, &ls, &ss, &es };
    return ncc_native_launch("ncc_native_r9_gather", grid, block, args);
}

inline int ncc_launch_r20_fixed_finish(unsigned grid, unsigned block, const long long*good, const unsigned*bad, long long*out) {

    void *args[] = { &good, &bad, &out };
    return ncc_native_launch("ncc_native_r20_fixed_finish", grid, block, args);
}

inline int ncc_launch_r7_r13_unmap(unsigned grid, unsigned block, long long N, const long long*ids, const long long*accepted, long long*full) {

    void *args[] = { &N, &ids, &accepted, &full };
    return ncc_native_launch("ncc_native_r7_r13_unmap", grid, block, args);
}

inline int ncc_launch_r7_region_free(unsigned grid, unsigned block, long long C, const long long*flags, const long long*prefix, long long*freeid) {

    void *args[] = { &C, &flags, &prefix, &freeid };
    return ncc_native_launch("ncc_native_r7_region_free", grid, block, args);
}

inline int ncc_launch_choose_next(unsigned grid, unsigned block, const long long *list, int n, const int *valid, const int *lp, const int *sp, const int *ids, unsigned char *used, long long *p) {

    void *args[] = { &list, &n, &valid, &lp, &sp, &ids, &used, &p };
    return ncc_native_launch("ncc_native_choose_next", grid, block, args);
}

inline int ncc_launch_r7_region_flags(unsigned grid, unsigned block, long long C, long long O, const long long*n, const long long*cand, const long long*tab, long long*flags, long long*freeflags) {

    void *args[] = { &C, &O, &n, &cand, &tab, &flags, &freeflags };
    return ncc_native_launch("ncc_native_r7_region_flags", grid, block, args);
}

inline int ncc_launch_r7_region_choose(unsigned grid, unsigned block, long long O, const long long*n, const long long*cand, const long long*rank, const long long*freeid, const long long*freecount, const unsigned*bad, long long*map, long long*keep, long long*stats) {

    void *args[] = { &O, &n, &cand, &rank, &freeid, &freecount, &bad, &map, &keep, &stats };
    return ncc_native_launch("ncc_native_r7_region_choose", grid, block, args);
}

inline int ncc_launch_r7_r13_flags(unsigned grid, unsigned block, long long F, const long long*meta, long long*flags) {

    void *args[] = { &F, &meta, &flags };
    return ncc_native_launch("ncc_native_r7_r13_flags", grid, block, args);
}

inline int ncc_launch_r7_r13_scatter(unsigned grid, unsigned block, long long F, const long long*meta, const long long*prefix, long long*packed, long long*ids) {

    void *args[] = { &F, &meta, &prefix, &packed, &ids };
    return ncc_native_launch("ncc_native_r7_r13_scatter", grid, block, args);
}

inline int ncc_launch_r20_region_mask(unsigned grid, unsigned block, long long Q, long long F, const long long*meta, const unsigned*changed, const unsigned*bad, long long*length) {

    void *args[] = { &Q, &F, &meta, &changed, &bad, &length };
    return ncc_native_launch("ncc_native_r20_region_mask", grid, block, args);
}

inline int ncc_launch_biasrelu(unsigned grid, unsigned block, float *x, const float *bias, int rows, int n) {

    void *args[] = { &x, &bias, &rows, &n };
    return ncc_native_launch("ncc_native_biasrelu", grid, block, args);
}

inline int ncc_launch_locator_decision(unsigned grid, unsigned block, const float*x, const float*b, int*result, int n) {

    void *args[] = { &x, &b, &result, &n };
    return ncc_native_launch("ncc_native_locator_decision", grid, block, args);
}

inline int ncc_launch_selector_decision(unsigned grid, unsigned block, const float*x, const float*b, int*result, int n) {

    void *args[] = { &x, &b, &result, &n };
    return ncc_native_launch("ncc_native_selector_decision", grid, block, args);
}

inline int ncc_launch_g15_keep(unsigned grid, unsigned block, long long O, const long long*n, const int*take, int*keep) {

    void *args[] = { &O, &n, &take, &keep };
    return ncc_native_launch("ncc_native_g15_keep", grid, block, args);
}

inline int ncc_launch_g15b_imm_drop(unsigned grid, unsigned block, long long O, const int*take, const long long*idef, int*drop) {

    void *args[] = { &O, &take, &idef, &drop };
    return ncc_native_launch("ncc_native_g15b_imm_drop", grid, block, args);
}

inline int ncc_launch_g15b_imm_keep(unsigned grid, unsigned block, long long O, const long long*n, const int*drop, int*keep) {

    void *args[] = { &O, &n, &drop, &keep };
    return ncc_native_launch("ncc_native_g15b_imm_keep", grid, block, args);
}

inline int ncc_launch_g15b_imm_pack(unsigned grid, unsigned block, long long O, const int*take, const long long*ival, const int*keep, const int*prefix, const unsigned*stats, const long long*h, const long long*o, long long*dh, long long*do_) {

    void *args[] = { &O, &take, &ival, &keep, &prefix, &stats, &h, &o, &dh, &do_ };
    return ncc_native_launch("ncc_native_g15b_imm_pack", grid, block, args);
}

inline int ncc_launch_ncc_g4b16c_keep_kernel(unsigned grid, unsigned block, long long rows, const long long *count, const unsigned *drop, long long *keep) {

    void *args[] = { &rows, &count, &drop, &keep };
    return ncc_native_launch("ncc_native_ncc_g4b16c_keep_kernel", grid, block, args);
}
