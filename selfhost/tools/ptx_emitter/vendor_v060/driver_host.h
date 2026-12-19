#ifndef NCC_DRIVER_HOST_H
#define NCC_DRIVER_HOST_H
/* Minimal Linux LP64 hosted ABI for Stage 0 preprocessing only. */
typedef unsigned long size_t;
#define NULL 0
#define RTLD_NOW 2
#define RTLD_LOCAL 0
void *dlopen(const char *,int);
void *dlsym(void *,const char *);
int dlclose(void *);
char *getenv(const char *);
typedef void (*ncc_exit_cb)(void *arg);
int __cxa_atexit(ncc_exit_cb fn,void *arg,void *dso);
void exit(int);
int strcmp(const char *,const char *);
void *malloc(size_t bytes);
void free(void *);
int memcmp(const void *,const void *,size_t);
void *memcpy(void *,const void *,size_t);
void *memset(void *,int,size_t);
struct ncc_host_FILE;
extern struct ncc_host_FILE *stderr;
int fprintf(struct ncc_host_FILE *,const char *,...);
#endif
