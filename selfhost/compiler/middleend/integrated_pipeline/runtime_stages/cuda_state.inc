#include "../runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#define CALL __stdcall
static void *library_open(const char *p){
    return (void*)LoadLibraryA(p?p:"nvcuda.dll");
}
static void *library_symbol(void *h,const char *n){
    return (void*)GetProcAddress((HMODULE)h,n);
}
static void library_close(void *h){
    FreeLibrary((HMODULE)h);
}
#else
#include <dlfcn.h>
#define CALL
static void *library_open(const char *p){
    return dlopen(p?p:"libcuda.so.1",RTLD_NOW|RTLD_LOCAL);
}
static void *library_symbol(void *h,const char *n){
    return dlsym(h,n);
}
static void library_close(void *h){
    dlclose(h);
}
#endif
typedef uint64_t DP;
struct CudaRuntime{
    int (CALL *cooperative)(void*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,void*,void**);
    void *agenda[3];
    unsigned blocks[3];

    E2Runtime api;
    void *lib,*context,**modules;
    size_t nm,nf,fcap;
    struct {char name[96];
        void *function;
    }
    *functions;
 /* Fixed open-addressed index, at most 8192 entries / 16384 slots.
  * Store index+1, not pointers into reallocatable storage. */
    unsigned short function_index[16384];
    CudaRuntimeStats stats;
 /* Pool is opt-in for owned contexts only; no reuse before a successful
  * context synchronization. Only exact sizes; cached bytes are bounded. */
    struct PoolBlock {DP ptr;
        size_t size;
        unsigned state;
    }
    *pool;
    size_t pool_len,pool_bytes,pool_limit;
    int (CALL *init)(unsigned);
    int (CALL *get)(int*,int);
    int (CALL *create)(void**,unsigned,int);
    int (CALL *destroy)(void*);
    int owned;
    int (CALL *upload)(DP,const void*,size_t);
    int (CALL *download)(void*,DP,size_t);
    int (CALL *current)(void**);
    int (CALL *alloc)(DP*,size_t);
    int (CALL *release)(DP);
    int (CALL *copy)(DP,DP,size_t);
    int (CALL *sync)(void);
    int (CALL *load)(void**,const char*);
    int (CALL *unload)(void*);
    int (CALL *function)(void**,void*,const char*);
    void *stream;
    int capturing;
 /* D5.12 lane runtimes borrow the parent's CUDA context and modules.
  * Each owns its nonblocking stream, scratch pool and function cache. */
    void *lane_stream;
    CudaRuntime *lanes[8];
    unsigned lane_limit,lane_busy;
    int lane_poisoned;
    unsigned long long graph_nodes;
    int (CALL *stream_create)(void**,unsigned);
    int (CALL *stream_destroy)(void*);
    int (CALL *begin_capture)(void*,int);
    int (CALL *end_capture)(void*,void**);
    int (CALL *instantiate)(void**,void*,unsigned long long);
    int (CALL *destroy_graph)(void*);
    int (CALL *destroy_exec)(void*);
    int (CALL *graph_launch)(void*,void*);
    int (CALL *stream_sync)(void*);
    int (CALL *copy_async)(DP,DP,size_t,void*);
    int (CALL *launch)(void*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,void*,void**,void**);
};
