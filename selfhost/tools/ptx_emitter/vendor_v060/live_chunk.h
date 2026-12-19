#ifndef NCC_LIVE_CHUNK_H
#define NCC_LIVE_CHUNK_H
#include <stdint.h>
#include "live_search.h"
#define NCC_CHUNK_WIDTH 16
#define NCC_CHUNK_LIMIT 64
#define NCC_FIRST_BATCH_MAX 32
/* Explicit LP64 device-pointer ABI; independent job owns its mutable buffers.
 * Inputs may be shared read-only across jobs. A block never waits on another. */
typedef struct {
    uint64_t grammar, tokens, lex, counts, spine, features, weights, table;
    uint64_t beam0, beam1, tail0, tail1, bits, map, scope, history;
    int len, width, live, step, cap, chart, ns, words, scope_on, layout;
    float best, penalty;
} NccChunkJob;
typedef struct {
    int advanced, live, status, furthest, max_live, misses;
    NccLiveMeta meta[NCC_CHUNK_WIDTH];
} NccChunkResult;
#ifdef __cplusplus
static_assert(sizeof(NccChunkJob)==176 && sizeof(NccChunkResult)==472,"chunk ABI");
#else
_Static_assert(sizeof(NccChunkJob)==176 && sizeof(NccChunkResult)==472,"chunk ABI");
#endif
/* Only for the callback-free first search attempt. Completion acceptance
 * is unconditional at the beam layer; independent CST/scope checks follow. */
typedef struct {float best;int beststep,bestparent;} NccFirstState;
#ifdef __cplusplus
static_assert(sizeof(NccFirstState)==12,"first state ABI");
#else
_Static_assert(sizeof(NccFirstState)==12,"first state ABI");
#endif
typedef struct {
    const int64_t *tokens,*lex,*counts,*spine;
    const float *features;
    int len,steps;
    int64_t *actions,*positions;
} NccFirstInput;
int ncc_live_batch_first(const unsigned char *,const float *,const float *,NccFirstInput *,int,int);
int ncc_front_batch_first(const float *,const unsigned char *,NccFirstInput *,int,int);
/* status: 0 budget reached, 1 terminal (uncommitted), 2 empty (uncommitted),
 * negative invalid input or math. Metadata describes last committed state. */
#endif
