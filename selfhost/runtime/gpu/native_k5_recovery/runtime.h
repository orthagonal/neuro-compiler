#ifndef NCC_K5_RECOVERY_RUNTIME_H
#define NCC_K5_RECOVERY_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
#define NCC_K5_GRAPH_FIELDS 197
#define NCC_K5_PROOF_WORDS (3*4096+8192+4*8192+5*256+2*32*64+3*64)
/* Normalized tensors for ONE function. All pointers refer to device memory;
 * counts are allocation capacities, not data-dependent logical lengths.
 * `row_block` is the block index of each ordered row, not a row-ID map.
 * All offsets/indices must have been validated by the ResidentSSA adapter. */
typedef struct {E2I N,R,BC;const E2I *rows,*block_offsets,*block_rows,*row_block,*user_offsets,*users;} K5Source;
typedef struct {E2I *graphs,*valid,*selected,*input_kind,*input_id,*output_id;} K5Regions;
/* Caller owns buffers for N*3 lanes. Register extract.ptx and proof.ptx
 * with the CUDA runtime module loader before using these launchers. */
int k5_extract_launch(const E2Runtime*,const K5Source*,const K5Regions*);
/* Candidate pairing/compaction belongs to the existing graph scheduler.
 * Each pair needs NCC_K5_PROOF_WORDS ints of 8-byte-aligned scratch. */
int k5_proof_launch(const E2Runtime*,E2I pairs,const E2I*,const E2I*,E2I*,int*);
#endif
