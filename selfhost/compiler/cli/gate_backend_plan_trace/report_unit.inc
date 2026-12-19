/* Inside the output loop. Owns the downloaded history until it is printed. */
E2I *hist = NULL;
if (!x->diagnostic_no_cfg) {
    hist = malloc((size_t) caps[j].F*cfg.rounds*8);
    if (!hist) goto done;
    if (cuda_download(x->cuda, hist, jobs[j].history, (size_t) caps[j].F*cfg.rounds*8)) {
        free(hist);
        goto done;
    }
}

if (x->recover) {
    E2I v[14], r6s[2] = {0} ;
    if (cuda_download(x->cuda, v, ps[j], 112) || cuda_download(x->cuda, r6s, rs[j], 16)) {
        free(hist);
        goto done;
    }
    printf("Recovered unit %d R6 legacy eligible=%lld combined changed=%lld; E7 stats:", j, r6s[0], r6s[1]);
    for (int k = 0; k<14; k++) printf(" %lld", v[k]);
    printf("\n");
}

if (x->optimizer_report) {
    E2I Q = 3*(caps[j].LC+caps[j].E), *chosen = malloc((size_t) Q*8);
    unsigned*used = calloc((size_t) caps[j].F, 4);
    if (!chosen || !used) {
        free(chosen);
        free(used);
        free(hist);
        goto done;
    }
    if (cuda_download(x->cuda, chosen, works[j].chosen, (size_t) Q*8) || (whole_used[j] && cuda_download(x->cuda,
    used, whole_used[j], (size_t) caps[j].F*4))) {
        free(chosen);
        free(used);
        free(hist);
        goto done;
    }
    E2I regions = 0, whole = 0;
    for (E2I k = 0; k<Q; k++) regions += chosen[k] == 1;
    for (E2I k = 0; k<caps[j].F; k++) whole += used[k] == 1;
    free(chosen);
    free(used);
    printf("R19 unit %d regional_commits=%lld whole_function_commits=%lld scheduled_tiles=%lld capacity_tiles=%lld\n",
    j, regions, whole, (E2I) jobs[j].tiles, (Q+jobs[j].tile-1)/jobs[j].tile);
    if (r13_used[j]) {
        E2I n = caps[j].F, *v = malloc((size_t) n*8), accepted = 0;
        if (!v) {
            free(hist);
            goto done;
        }
        if (cuda_download(x->cuda, v, r13_used[j], (size_t) n*8)) {
            free(v);
            free(hist);
            goto done;
        }
        for (E2I k = 0; k<n; k++) accepted += v[k] == 1 || v[k] == 2;
        free(v);
        printf("R13 unit %d certified_commits=%lld\n", j, accepted);
    }
}

printf("unit %d %s bytes=%lld; CFG history:", j, win ? "COFF":"ELF", size);
if (hist) for (E2I k = 0; k<caps[j].F*cfg.rounds; k++) printf(" %lld", hist[k]);
else printf(" omitted (diagnostic only)");
free(hist);
printf("\n");
if (sched) {
    E2I stats[4];
    if (cuda_download(x->cuda, stats, schedules[j].stats, 32)) goto done;
    printf("R11 unit %d eligible=%lld compatible=%lld selected=%lld applied=%lld\n", j, stats[0], stats[1],
    stats[2], stats[3]);
}

if (defuse) {
    E2I stats[4];
    if (cuda_download(x->cuda, stats, schedules[j].defuse_stats, 32)) goto done;
    printf("R11 defuse unit %d eligible=%lld certified=%lld selected=%lld applied=%lld (%s)\n", j, stats[0],
    stats[1], stats[2], stats[3], apply ? "experimental commit":"discovery only");
}

