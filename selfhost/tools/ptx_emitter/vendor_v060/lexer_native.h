#ifndef NCC_LEXER_NATIVE_H
#define NCC_LEXER_NATIVE_H
#include <stdint.h>
/* Already-translated ASCII preprocessing tokens. Output rows: begin,end,
 * model token ID, grammar terminal ID (-1 for unresolved pp-number).
 * Negative status rejects input; output must then be discarded. */
int ncc_lex(const char *source,int length,int64_t *rows,int capacity);
#endif
