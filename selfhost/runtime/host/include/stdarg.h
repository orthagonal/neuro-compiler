#ifndef NCC_RUNTIME_STDARG_H
#define NCC_RUNTIME_STDARG_H

/* The backend lowers variadic calls; this declaration preserves the C ABI
 * surface without importing the host compiler's implementation headers. */
typedef char *va_list;

#endif
