#ifndef E7_RUNTIME_H
#define E7_RUNTIME_H
#include "compiler/middleend/native_e6/runtime.h"
/* Original Windows recipe and physical-MIR tensor contracts. */
typedef struct {E2I B,M,L,G,F;E2I *headers,*operands;const E2I *count;E2I *labels;const E2I *blockmap,*function_ranges;const unsigned char*valid;const unsigned*status;} E7Native;
typedef struct {E2I P;const E2I *headers,*operands,*count,*frame_bytes,*callee_saved_mask;const unsigned char*valid;const unsigned*status;} E7Physical;
int e7_moves_run(const E2Runtime*,E7Native*,const E7Physical*,const float*,const E2I*,const E2I*,int,E2Result*,E2I**);
int e7_dataflow_run(const E2Runtime*,E7Native*,const E7Physical*,const E2I*,const E2I*,E2Result*,E2I**);
int e7_epilogue_run(const E2Runtime*,E7Native*,const E7Physical*,const E2I*rowmap,const float*,const E2I*,int,E2Result*,E2I**);
int e7_spills_run(const E2Runtime*,E7Native*,const E7Physical*,const float*,const E2I*,int,E2Result*,E2I**);
typedef struct {E2Result stages[4];E2I *stats[4];int completed;} E7Post;
int e7_post_run(const E2Runtime*,E7Native*,const E7Physical*,const E2I*rowmap,const float*,const E2I*epilogue,const E2I*forward,const E2I*del,int version,int lookup,int unread,E7Post*);
int e7_post_release(const E2Runtime*,E7Post*);
#endif
