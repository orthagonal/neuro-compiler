/* Qualification only: explicitly enabled by NCC_LIBRARY_TRACE_DIR.
 * Called AFTER a rejected unit; no downloaded tensor influences compilation. */
static void prod_trace_dump(IO*x, const char*name, const void*p, size_t bytes) {
    const char*dir = getenv("NCC_LIBRARY_TRACE_DIR");
    if (!dir || !*dir || !p || !bytes || bytes>64u*1024u*1024u) return ;
    char path[4096];
    int len = snprintf(path, sizeof path, "%s/%s.bin", dir, name);
    if (len<0 || len >= (int) sizeof path) return ;
    void*buf = malloc(bytes);
    if (!buf) return ;
    int rc = prod_read_scalar(x, buf, p, bytes);
    if (!rc) {
        FILE*f = fopen(path, "wb");
        if (f) {
            if (fwrite(buf, 1, bytes, f) != bytes) fprintf(stderr, "trace write failed: %s\n", name);
            fclose(f);
        }
    } else fprintf(stderr, "trace read failed: %s %d\n", name, rc);
    free(buf);
}

static void prod_trace_plan(IO*x, const FrontendInput*i, const PlannedSourceCompilation*p) {
    if (!getenv("NCC_LIBRARY_TRACE_DIR")) return ;
    const FrontendResult*f = &p->front;
    const SemanticAnalysis*a = &p->analysis;
    const ControlStatementAnalysis*c = &p->control;
    E2I n = 0, t = 0;
    if (prod_read_scalar(x, &n, f->ast.count, 8) || prod_read_scalar(x, &t, f->lex.count, 8) || n<1 || n>f->ast.N || t<1 || t>i->T) return ;
    fprintf(stderr, "trace plan: ast=%lld tokens=%lld\n", (long long) n, (long long) t);
#define D(name,ptr,size) prod_trace_dump(x,name,ptr,(size_t)(size))
    D("source", i->source, i->N);
    D("terms", f->meta.terms, (t+1)*8);
    D("lex", f->lex.rows, t*4*8);
    D("base_types", f->types.types, n*9*8);
    D("ast_nodes", f->ast.nodes, n*9*8);
    D("ast_desc", f->ast.desc, n*4*8);
    D("partition_rows", f->partition.rows, (size_t) f->partition.NC*6u*8u);
    D("token_binding", f->structure.token_binding, (size_t) t*8u);
    D("first", f->structure.ast.first, n*8);
    D("next", f->structure.ast.next, n*8);
    D("arity", f->structure.ast.arity, n*8);
    D("cst", f->partition.rows, (size_t) f->partition.NC*6u*8u);
    D("cst_first", f->structure.cst.first, (size_t) f->partition.NC*8);
    D("cst_next", f->structure.cst.next, (size_t) f->partition.NC*8);
    D("tag_lookup", f->types.tag_lookup, (size_t) f->partition.NC*2u*8u);
    D("decl", f->structure.decl, n*11*8);
    D("refs", f->structure.reference, n*3*8);
    D("tags", f->types.tags, n*10*8);
    D("types", a->fp.types, n*9*8);
    D("fp_complete", a->fp.complete, 8);
    D("fp_count", a->fp.count, 8);
    D("fp_qualifiers", a->fp.qualifiers, 256u*32u*8u);
    D("fp_roots", a->fp.roots, (size_t)(n<1024 ? n:1024)*8u);
    D("fp_live", a->fp.live, (size_t)(n<1024 ? n:1024)*8u);
    D("fp_sig", a->fp.sig, (size_t)(n<1024 ? n:1024)*67u*8u);
    D("fp_codes", a->fp.codes, (size_t) n*8u);
    D("typedefs", a->arrays.typedefs, n*5*8);
    D("expr_info", p->expressions.info, n*14*8);
    D("expr_rows", p->expressions.rows, n*8*8);
    D("semantic", p->semantic, n*3*8);
    D("static_rows", p->static_data.rows, n*7*8);
    D("switch_rows", c->switches.rows, n*18*8);
    D("terminates", c->terminates, n*8);
    D("layout", a->layout.rows, n*11*8);
    D("layout_fields", a->layout.fields, n*11*8);
    D("layout_counts", a->layout.counts, n*5*8);
    D("signatures", a->sig.rows, n*10*8);
    D("arrays", a->arrays.rows, n*3*8);
    D("ast_status", f->ast.status, 4);
    D("meta_status", f->meta.status, 4);
    D("token_status", f->token.status, 4);
    D("structure_status", f->structure.status, 4);
    D("layout_status", a->layout.status, 4);
    D("signature_status", a->sig.status, 4);
    D("expr_status", p->expressions.status, 4);
    D("static_status", p->static_data.status, 4);
    D("switch_complete", c->switches.complete, 8);
    D("readonly_complete", c->readonly.complete, 8);
    D("plan_counts", p->plan.plan.counts, 6*8);
    D("plan_status", p->plan.status, 4);
#undef D
}

static void prod_trace_ra(IO*x, const E2Result*r) {
    if (!getenv("NCC_LIBRARY_TRACE_DIR") || r->B != 1 || r->F<1 || r->F>4096) return ;
    prod_trace_dump(x, "frame", r->frame, r->F*8);
    prod_trace_dump(x, "saved", r->saved, r->F*8);
    prod_trace_dump(x, "ra_status", r->ra_status, 4);
    prod_trace_dump(x, "phys_count", r->phys_count, 8);
}

