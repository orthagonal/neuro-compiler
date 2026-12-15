#ifndef E12_RUNTIME_H
#define E12_RUNTIME_H
#include "compiler/middleend/native_e11/runtime.h"
#include "compiler/middleend/native_e6/runtime.h"
/* One translation unit. Candidate code and lengths are trusted E11/R19
 * outputs (not externally provided native code). All buffers device-owned.
 * Q=3*ssa.C. code[Q,C*64], length[Q] initialized with e12_clear.
 * proposal[Q,5] and chosen[Q] are caller-owned diagnostics. */
typedef struct {E2I *length;unsigned char *code;E2I *proposal,*chosen;} E12Inline;
int e12_clear(const E2Runtime*,E2I Q,E12Inline*);
int e12_scatter(const E2Runtime*,E2I Q,int C,int G,const unsigned*,const E2I*,const E10Result*,E12Inline*);
int e12_machine_run(const E2Runtime*,const E2SSA*,const E2Result*,const E2MachineSymbols*,E2I N,E2I M,E2I TEXT,int rounds,const E11Candidates*,E12Inline*,E2Machine*);
/* Fixed host capacity schedule, never reads a logical device count. All three
 * runtimes must refer to the same device/context and ordered stream. Unvisited
 * candidate slots are deliberately left unoptimized. Pass ceil(Q/tile) for
 * complete coverage (expensive with current R19 fixed schedules). */
struct E17BPAssets;
int e12_prepare_tiles_target(const E2Runtime*,const E2Runtime*,const E2Runtime*,E2I,const E11Candidates*,int,E2I,E12Inline*,const struct E17BPAssets*,int);
int e12_prepare_tiles_k5(const E2Runtime*,const E2Runtime*,const E2Runtime*,E2I,const E11Candidates*,int,E2I,E12Inline*,const struct E17BPAssets*);
int e12_prepare_tiles(const E2Runtime*adapter,const E2Runtime*region,const E2Runtime*r19,E2I Q,const E11Candidates*,int tile,E2I tiles,E12Inline*);
/* Opt-in integrated E6 learned Plan -> E11/R19 -> E12 inline -> ELF.
 * Workspace arrays sized for Q=3*(plan.LC+plan.E), one translation unit.
 * Same context/ordered stream across runtimes; caller owns workspace. */
int e12_compile_plan(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const E6Assets*,E11Candidates*,E12Inline*,int,E2I,E2Compilation*);
int e12_machine_run_post(const E2Runtime*,const E2SSA*,const E2Result*,const E2MachineSymbols*,E2I,E2I,E2I,int,const E11Candidates*,E12Inline*,E2Machine*,const E6Assets*);
#endif
