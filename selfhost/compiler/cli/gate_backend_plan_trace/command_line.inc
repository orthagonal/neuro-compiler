/* Entry point, ordinary commands and advanced option dispatch. */
int main(int argc, char**argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    IO io = {0} ;
    const char*override = NULL;
    int j = 1, rc = 1;
    if (argc == 3 && argv[1][0] != '-' && argv[2][0] != '-') {
        char *args[] = {"-c", argv[1], "-o", argv[2]} ;
        return compile_object(&io, 4, args, 0, NULL);
    }
    if (argc == 1 || (argc == 2 && !strcmp(argv[1], "--help"))) {
        usage(stdout);
        return argc == 1 ? 2:0;
    }
#ifdef NCC_E17AT_TEST_DRIVER
    if (argc>3 && !strcmp(argv[j], "--test-driver")) {
        override = argv[j+1];
        j += 2;
        fprintf(stderr, "QUALIFICATION DRIVER DOUBLE, NOT GPU EXECUTION\n");
    }
#endif
    /* Canonical optional optimization profile, shared by ordinary and advanced
  * entry points. Keep the old default until physical GPU qualification. */
    if (j<argc && !strcmp(argv[j], "--optimized")) {
        io.recover = io.k5win = io.k5regions = io.optimizer_report = 1;
        io.pool = 1;
        j++;
        if (j<argc && !strcmp(argv[j], "--all-regions")) {
            io.all_regions = 1;
            j++;
        }
    }
    if (j<argc && !strcmp(argv[j], "-c")) return compile_object(&io, argc-j, argv+j, 0, override);
    if (j<argc && !strcmp(argv[j], "--wide")) return compile_object(&io, argc-j-1, argv+j+1, 1, override);
    if (io.all_regions) {
        fprintf(stderr, "--all-regions is for the ordinary -c entry point; use TILES=0 with advanced commands\n");
        return 2;
    } while (argc>j) {
        if (!strcmp(argv[j], "--optimizer-report")) {
            io.optimizer_report = 1;
            j++;
        } else if (!strcmp(argv[j], "--recover-optimizers")) {
            io.recover = 1;
            j++;
        } else if (!strcmp(argv[j], "--region-tile")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            if (*end || v<1 || v>24) return 2;
            io.region_tile = v;
            j += 2;
        } else if (!strcmp(argv[j], "--parser-window")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            if (*end || (v<64 || v>16384 || v%2)) return 2;
            io.parser_window = v;
            if (v>1984) io.cooperative = 1;
            j += 2;
        } else if (!strcmp(argv[j], "--large-unit")) {
            io.large = 1;
            j++;
        } else if (!strcmp(argv[j], "--cooperative-frontend")) {
            io.cooperative = 1;
            j++;
        } else if (!strcmp(argv[j], "--chain-ssa")) {
            io.chain_ssa = 1;
            j++;
        } else if (!strcmp(argv[j], "--batch-lanes")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            if (*end || v<1 || v>8) return 2;
            io.batch_lanes = (int) v;
            j += 2;
        } else if (!strcmp(argv[j], "--full-chart")) {
            io.full_chart = 1;
            j++;
        } else if (!strcmp(argv[j], "--recover-k5-win64-regions")) {
            io.k5regions = io.k5win = io.recover = 1;
            j++;
        } else if (!strcmp(argv[j], "--recover-k5-live")) {
            io.k5live = io.k5win = io.recover = 1;
            j++;
        } else if (!strcmp(argv[j], "--recover-k5-win64")) {
            io.k5win = 1;
            io.recover = 1;
            j++;
        } else if (!strcmp(argv[j], "--ssa-local-capacity")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            if (*end || v<1 || v>1000000) return 2;
            io.ssa_local_cap = v;
            j += 2;
        } else if (!strcmp(argv[j], "--cst-capacity") || !strcmp(argv[j], "--cfg-capacity")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            int cst = !strcmp(argv[j], "--cst-capacity");
            if (*end || v<1 || v>(cst ? 125000:4096)) return 2;
            if (cst) io.cst_cap = v;
            else io.cfg_cap = v;
            j += 2;
        } else if (!strcmp(argv[j], "--source-capacity") || !strcmp(argv[j], "--token-capacity")) {
            if (argc <= j+1) return 2;
            char*end;
            long v = strtol(argv[j+1], &end, 10);
            if (*end || v<1 || v>4000000) return 2;
            if (!strcmp(argv[j], "--source-capacity")) io.source_cap = v;
            else io.token_cap = v;
            j += 2;
        } else if (!strcmp(argv[j], "--replay-frontend-graphs")) {
            io.graphs = 1;
            j++;
        } else if (!strcmp(argv[j], "--reuse-device-buffers")) {
            io.pool = 1;
            j++;
        } else if (!strcmp(argv[j], "--diagnostic-no-cfg")) {
            io.diagnostic_no_cfg = 1;
            io.profile = 1;
            j++;
        } else if (!strcmp(argv[j], "--profile")) {
            io.profile = 1;
            j++;
        } else if (!strcmp(argv[j], "--macro-source")) {
            io.raw = io.macro_source = 1;
            j++;
        } else if (!strcmp(argv[j], "--raw-source")) {
            io.raw = 1;
            j++;
        } else if (!strcmp(argv[j], "--header")) {
            if (argc <= j+2 || io.headers >= 64) return 2;
            io.header_name[io.headers] = argv[j+1];
            io.header_path[io.headers++] = argv[j+2];
            io.raw = 1;
            j += 3;
        } else if (!strcmp(argv[j], "--link-object")) {
            if (argc <= j+1 || io.links >= 7) return 2;
            io.link_path[io.links++] = argv[j+1];
            j += 2;
        } else if (!strcmp(argv[j], "--link-member")) {
            if (argc <= j+2 || io.links >= 7) return 2;
            io.link_path[io.links] = argv[j+1];
            io.link_member[io.links++] = argv[j+2];
            j += 3;
        } else if (!strcmp(argv[j], "--import")) {
            if (argc <= j+2 || io.imports >= 32) return 2;
            io.import_dll[io.imports] = argv[j+1];
            io.import_name[io.imports++] = argv[j+2];
            j += 3;
        } else break;
    }
    if (io.diagnostic_no_cfg && (argc != j+5 || strcmp(argv[j], "--compile-packed") || io.recover || io.raw || io.graphs || io.batch_lanes || io.links || io.imports)) {
        fprintf(stderr, "--diagnostic-no-cfg is restricted to one preprocessed ELF --compile-packed job\n");
        return 2;
    }
    if (io.batch_lanes && io.graphs) {
        fprintf(stderr, "batch lanes and graph replay are separate modes pending physical qualification\n");
        return 2;
    }
    if (io.cooperative && io.graphs) {
        fprintf(stderr, "cooperative frontend and graph replay are separate modes pending physical qualification\n");
        return 2;
    }
    /* Explicit diagnostic export. Ordinary compilation still consumes the
  * preprocessing result on device, without reading intermediate lengths. */
    if (argc == j+3 && !strcmp(argv[j], "--preprocess-only")) {
        if (!strcmp(argv[j+1], argv[j+2])) return 2;
        io.raw = io.macro_source = 1;
        size_t n = 0;
        unsigned char*src = readfile(argv[j+1], 524288, &n);
        E17BIPreprocess pp = {0} ;
        if (!src) {
            fprintf(stderr, "preprocess input missing or too large\n");
            return 2;
        }
        if (!verify() && !open_cuda(&io, override, 0, 0, 0, 0)) {
            rc = catalog(&io, src, n, 0, &pp);
            if (!rc) {
                unsigned st = 0;
                E2I len = -1;
                rc = cuda_download(io.cuda, &st, pp.status, sizeof st) || cuda_download(io.cuda, &len, pp.length,
                sizeof len);
                printf("preprocess status=0x%x bytes=%lld allocated=%zu\n", st, (long long) len, pp.storage.allocated);
                if (!rc && (st || len<0 || len>pp.capacity)) rc = 3;
                if (!rc) {
                    unsigned char*buf = malloc((size_t) len+1);
                    if (!buf) rc = 1;
                    else {
                        rc = len ? cuda_download(io.cuda, buf, pp.source, (size_t) len):0;
                        if (!rc) {
                            FILE*f = fopen(argv[j+2], "wb");
                            if (!f) rc = 1;
                            else {
                                size_t wrote = fwrite(buf, 1, (size_t) len, f);
                                int e = fclose(f);
                                if (wrote != (size_t) len || e) rc = 1;
                            }
                        }
                        free(buf);
                    }
                }
            }
            int e = e17bi_release(io.rt, &pp);
            if (!rc && e) rc = 1;
        }
        free(src);
        int e = close_cuda(&io);
        if (!rc && e) rc = 1;
        return rc;
    }
    if (io.token_cap>(io.large ? 125000:512)) {
        fprintf(stderr, "token capacity exceeds selected profile\n");
        return 2;
    }
    if ((io.parser_window || io.cst_cap || io.cfg_cap || io.ssa_local_cap) && !io.large) {
        fprintf(stderr, "parser-window requires large-unit\n");
        return 2;
    }
    if (io.large && !io.token_cap) {
        fprintf(stderr, "large-unit requires explicit --token-capacity\n");
        return 2;
    }
    if (io.source_cap>512 && !io.token_cap) {
        fprintf(stderr, "larger source capacity requires explicit --token-capacity\n");
        return 2;
    }
    if (argc == j+2 && !strcmp(argv[j], "--plan-only")) return plan_only(&io, override, argv[j+1]);
    if (argc == j+1 && !strcmp(argv[j], "--verify")) {
        if (prod_assets()) {
            fprintf(stderr, "cannot locate compiler runtime assets/n");
            return 1;
        }
        return verify();
    }
    if (argc>j && (!strcmp(argv[j], "--persistent-win64") || !strcmp(argv[j], "--persistent-elf"))) {
        if (argc != j+3 || io.links || io.imports) return 2;
        char*end;
        long tiles = strtol(argv[j+1], &end, 10);
        if (*end || tiles<0 || tiles>64) return 2;
        return persistent_compile(&io, override, !strcmp(argv[j], "--persistent-win64"), tiles, argv[j+2]);
    }
    /* Full resident compiler -> COFF -> PE. No object leaves the device.
  * --compile-integrated-pe TILES ENTRY OUTPUT INPUT FUNCTIONS [...] */
    if (argc>j && (!strcmp(argv[j], "--compile-integrated-pe") || !strcmp(argv[j], "--compile-integrated-exe-elf"))) {
        int win = !strcmp(argv[j], "--compile-integrated-pe");
        if (argc<j+6 || (argc-j-4)%2 || (argc-j-4)/2+io.links>8 || (!win && io.imports)) return 2;
        char*end;
        long tiles = strtol(argv[j+1], &end, 10);
        if (*end || tiles<0 || tiles>64) return 2;
        int n = (argc-j-4)/2;
        char*args[24];
        for (int k = 0; k<n; k++) {
            args[k*3] = argv[j+4+k*2];
            args[k*3+1] = NULL;
            args[k*3+2] = argv[j+5+k*2];
        }
        if (!verify() && !open_cuda(&io, override, win, 1, 1, win ? 1:2)) rc = compile(&io, n, args, 1, tiles,
        win, 1, 1, 1, argv[j+2], argv[j+3]);
        int e = close_cuda(&io);
        if (!rc && e) rc = 1;
        return rc;
    }
    if (io.links || io.imports || argc<j+5 || (argc-j-2)%3 || (strcmp(argv[j], "--compile") && strcmp(argv[j],
    "--compile-packed") && strcmp(argv[j], "--compile-win64") && strcmp(argv[j], "--compile-win64-packed") && strcmp(argv[j],
    "--compile-win64-r11") && strcmp(argv[j], "--compile-win64-r11-packed") && strcmp(argv[j], "--compile-r11") && strcmp(argv[j],
    "--compile-r11-packed") && strcmp(argv[j], "--compile-r11-defuse") && strcmp(argv[j], "--compile-r11-defuse-packed") && strcmp(argv[j],
    "--compile-win64-r11-defuse") && strcmp(argv[j], "--compile-win64-r11-defuse-packed") && strcmp(argv[j],
    "--compile-win64-r11-defuse-apply") && strcmp(argv[j], "--compile-win64-r11-defuse-apply-packed") && strcmp(argv[j],
    "--compile-r11-defuse-apply") && strcmp(argv[j], "--compile-r11-defuse-apply-packed") && strcmp(argv[j],
    "--compile-integrated-elf") && strcmp(argv[j], "--compile-integrated-win64"))) return 2;
    int integrated = !strncmp(argv[j], "--compile-integrated-", 21);
    int win = !strncmp(argv[j], "--compile-win64", 15) || !strcmp(argv[j], "--compile-integrated-win64"),
    sched = integrated || strstr(argv[j], "-r11") != NULL, defuse = integrated || strstr(argv[j], "-defuse") != NULL,
    apply = integrated || strstr(argv[j], "-apply") != NULL, packed = integrated || strstr(argv[j], "-packed") != NULL;
    j++;
    char*end;
    long tiles = strtol(argv[j++], &end, 10);
    if (*end || tiles<0 || tiles>64) return 2;
    if (!verify() && !open_cuda(&io, override, win, sched, defuse, 0)) rc = compile(&io, (argc-j)/3, argv+j,
    packed, tiles, win, sched, defuse, apply, NULL, NULL);
    profile_stats(&io);
    {
        int e = close_cuda(&io);
        if (!rc && e) rc = 1;
    }
    return rc;
}

