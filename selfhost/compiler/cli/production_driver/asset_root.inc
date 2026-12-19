static int prod_assets(void) {
#ifdef _WIN32
    char exe[32768];
    DWORD n = GetModuleFileNameA(NULL, exe, (DWORD) sizeof exe);
    if (!n || n >= sizeof exe) return 1;
    char*p = strrchr(exe, '\\');
    if (!p) return 1;
    *p = 0;
    /* Locate the export root from the executable, independent of caller cwd. */
    for (int j = 0; j<8; j++) {
        char assets[32768];
        int z = snprintf(assets, sizeof assets, "%s\\..\\selfhost", exe);
        if (z>0 && (size_t) z<sizeof assets) {
            char file[32768];
            z = snprintf(file, sizeof file, "%s\\assets\\transformation_banks\\blocks_emit_masks\\assets\\frontend.i64",
            assets);
            if (z>0 && (size_t) z<sizeof file && _access(file, 0) == 0) return _chdir(assets) != 0;
        }
        p = strrchr(exe, '\\');
        if (!p) break;
        *p = 0;
    }
    return 1;
#else
    /* The clean export's native build is Windows. For qualification hosts,
  * support running from the asset root or the clean workspace root. */
    FILE*f = fopen("assets/transformation_banks/blocks_emit_masks/assets/frontend.i64", "rb");
    if (f) {
        fclose(f);
        return 0;
    }
    return chdir("selfhost") != 0;
#endif
}

