#ifndef NCC_E17BW_RUNTIME_H
#define NCC_E17BW_RUNTIME_H
#include "compiler/optimizer/register_allocation/runtime.h"
#include "compiler/optimizer/bank_first_kinds/runtime.h"
int e17bw_r6(const E2Runtime*,const E2SSA*,E2Result*,const E8R6Model*,E2I*,int);
typedef struct {E17BTBank bank; const float *features; const E2I *queries,*kinds,*lengths,*expected,*expected_lengths,*alternative,*alternative_lengths; } E17BWR13;
int e17bw_r13(const E2Runtime*,E2FinalSSA*,const E17BWR13*);
int e17bw_r13_report(const E2Runtime*,E2FinalSSA*,const E17BWR13*,E2I*);
#endif
