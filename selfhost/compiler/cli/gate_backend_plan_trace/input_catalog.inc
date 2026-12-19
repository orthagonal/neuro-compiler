/* Preprocessing, link inputs and import catalogs. */
static int catalog(IO*x, const unsigned char*src, size_t n, int win, E17BIPreprocess*out) {
    enum {
        MAX = 1048576, NAME = 256
    } ;
    E2I files = 1+x->headers, len[65] = {0} ;
    unsigned char names[65*NAME] = {0} ;
    void*data[65] = {0} ;
    size_t stride = n, total = n;
    int rc = 1;
    unsigned char*raw = NULL;
    if (!n || n>MAX) return 1;
    data[0] = (void*) src;
    len[0] = (E2I) n;
    for (int j = 0; j<x->headers; j++) {
        const char*name = x->header_name[j];
        size_t z = strlen(name), sz = 0;
        if (!z || z >= NAME) goto done;
        for (int k = 0; k<j; k++) if (!strcmp(name, x->header_name[k])) goto done;
        memcpy(names+(j+1)*NAME, name, z);
        data[j+1] = readfile(x->header_path[j], MAX, &sz);
        if (!data[j+1]) goto done;
        len[j+1] = (E2I) sz;
        if (sz>stride) stride = sz;
        if (total>MAX-sz) goto done;
        total += sz;
    }
    /* Allow repeated includes within a bounded flat workspace. Expansion is
  * device-side and fails closed if this conservative bound is exhausted. */
    /* Reserve macro expansion bytes in PP_BYTES (currently 1 MiB). */
    E2I flat = (E2I) total*4+4096;
    if (flat<2048) flat = 2048;
    if (flat>MAX-65536) flat = MAX-65536;
    raw = calloc((size_t) files, stride);
    if (!raw) goto done;
    for (E2I j = 0; j<files; j++) memcpy(raw+(size_t) j*stride, data[j], (size_t) len[j]);
    void*d = upload(x, raw, (size_t) files*stride), *l = upload(x, len, (size_t) files*sizeof(E2I)), *nm = upload(x,
    names, (size_t) files*NAME);
    if (d && l && nm) rc = e17bk_preprocess(x->rt, d, l, nm, files, (E2I) stride, flat, x->source_cap ? x->source_cap:512,
    win, out);
    done:for (int j = 1; j<files; j++) free(data[j]);
    free(raw);
    return rc;
}

/* Explicit prebuilt objects are input data. No parsing/relocation on host.
 * Metadata below are allocation bounds, not decoded symbol/section counts. */
static int load_link_object(IO*x, const char*path, const char*member, int win, E2Compilation*c) {
    size_t n;
    void*p = readfile(path, member ? 4194304:262144, &n);
    if (!p) return 1;
    E2I size = (E2I) n, cap = member && size>262144 ? 262144:size;
    unsigned st = 0;
    unsigned char valid = 1;
    memset(c, 0, sizeof *c);
    c->object.B = 1;
    c->object.capacity = cap;
    void*d = upload(x, p, n);
    free(p);
    if (!d) return 1;
    if (member) {
        E2I en = (E2I) strlen(member);
        if (en<1 || en>255) return 1;
        void*nm = upload(x, member, (size_t) en);
        E2I*off = reserve(x, 8);
        c->object.bytes = reserve(x, (size_t) cap);
        c->object.count = reserve(x, 8);
        c->object.valid = reserve(x, 1);
        c->object.status = reserve(x, 4);
        if (!nm || !off || !c->object.bytes || !c->object.count || !c->object.valid || !c->object.status) return 1;
        void*find[] = {&size, &cap, &en, &d, &nm, &off, &c->object.count, &c->object.valid, &c->object.status} ;
        if (x->rt->launch(x->rt->user, "ncc_bk_archive_find", 1, 1, find)) return 1;
        void*copy[] = {&cap, &d, &off, &c->object.count, &c->object.status, &c->object.bytes} ;
        if (x->rt->launch(x->rt->user, "ncc_bk_archive_copy", (unsigned) cap, 1, copy)) return 1;
    } else {
        c->object.bytes = d;
        c->object.count = upload(x, &size, 8);
        c->object.valid = upload(x, &valid, 1);
        c->object.status = upload(x, &st, 4);
        if (!c->object.count || !c->object.valid || !c->object.status) return 1;
    }
    c->completed = 5;
    if (win) {
        c->symbols.S = cap/18;
        c->symbols.NR = cap/10;
        c->machine.M = cap/10;
        c->machine.F = cap/12;
    }
    return 0;
}

static void*import_catalog(IO*x) {
    unsigned char rows[32*256] = {0} ;
    for (int j = 0; j<x->imports; j++) {
        size_t dn = strlen(x->import_dll[j]), fn = strlen(x->import_name[j]);
        if (!dn || dn >= 128 || !fn || fn >= 128) return NULL;
        memcpy(rows+j*256, x->import_dll[j], dn);
        memcpy(rows+j*256+128, x->import_name[j], fn);
    }
    return upload(x, rows, (size_t) x->imports*256);
}

