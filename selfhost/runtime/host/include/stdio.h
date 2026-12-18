#ifndef NCC_RUNTIME_STDIO_H
#define NCC_RUNTIME_STDIO_H

/* Keep FILE a real incomplete type in the device-visible header catalog.
 * Lua's public luaL_Stream embeds a FILE pointer; using void* in the
 * prototypes alone leaves FILE unknown to the GPU parser. */
typedef struct ncc_runtime_FILE FILE;

int printf(const char*, ...);
int fprintf(FILE*, const char*, ...);
int puts(const char*);
int putchar(int);

#endif
