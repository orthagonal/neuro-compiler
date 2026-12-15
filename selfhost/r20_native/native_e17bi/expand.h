/* Per-lane device scratch. Workspaces are reused across independent spans. */
#define PP_TOK 8192
#define PP_FRAMES 8
#define PP_BYTES 1048576
#define PP_ARGS 32
#define PP_HIDE_WORDS 4
#define PP_TOKEN_BYTES (16+8*PP_HIDE_WORDS)
#define PP_WORK_BYTES (PP_BYTES + PP_FRAMES*(3*PP_TOK*PP_TOKEN_BYTES + 4096) + PP_TOK*PP_TOKEN_BYTES + 64)
#define PP_FLAT_MAX (PP_BYTES/2)
#define PP_LANES 32
