#ifndef E2_PIPELINE_H
#define E2_PIPELINE_H
#include <stddef.h>
typedef long long E2I;
/* Device addresses are opaque to the launcher; only capacity metadata is host visible.
 * All callbacks return zero on success. Launches/copies must share one ordered stream. */
typedef struct {void *user;int (*alloc)(void*,void**,size_t);int (*release)(void*,void*);int (*copy)(void*,void*,const void*,size_t);int (*launch)(void*,const char*,unsigned,unsigned,void**);int (*sync)(void*);int cooperative;int chain_ssa; /* Optional synchronized read of scalar allocation bounds only. */ int (*read_capacity)(void*,E2I*,const E2I*); /* Diagnostic-only arbitrary device download. */ int (*read_bytes)(void*,void*,const void*,size_t);} E2Runtime;
typedef struct {E2I B,C,E,K,F,G,P,O;const E2I *counts,*rows,*args,*targets,*mem,*call,*order,*edges,*blocks,*phi;const unsigned char *live;const unsigned *producer;} E2SSA;
typedef struct {E2I B,C,O,V,K,F,P,R,W;
 E2I *headers,*operands,*abi,*count,*block_offsets,*row_order,*row_offsets;
 unsigned *mir_status,*ra_status;unsigned char *valid;
 E2I *home,*begin,*end,*owner,*bank,*width,*record,*frame,*saved,*moves;
 unsigned *live_in,*live_out;unsigned char *tied,*move_mask;
 E2I Gphys,H;E2I *phys_headers,*phys_operands,*phys_count,*phys_blocks,*phys_functions,*edge_routes,*edge_active;unsigned char *phys_valid,*active_blocks;
 void *allocations[128];size_t allocation_count,allocated;unsigned launches;int error;
} E2Result;
int e2_run(const E2Runtime*,const E2SSA*,int passes,E2Result*);
int e2_release(const E2Runtime*,E2Result*);
/* Symbols are provided by the preceding resident symbol producer. Its
 * implementation is not part of this backend stage. All fields are device pointers. */
typedef struct {const E2I *references,*functions;const unsigned char *valid;const unsigned *status;} E2MachineSymbols;
typedef struct {E2Result storage;E2I B,N,M,F,K,TEXT;E2I *headers,*operands,*count,*fn_offsets,*fn_size,*relocations,*rel_prefix;unsigned char *text,*valid;unsigned *status;} E2Machine;
int e2_machine_run(const E2Runtime*,const E2SSA*,const E2Result*,const E2MachineSymbols*,E2I input_capacity,E2I machine_capacity,E2I text_capacity,int relaxation_rounds,E2Machine*);
int e2_machine_release(const E2Runtime*,E2Machine*);
/* Device-owned symbol/AST/data inputs. Counts are [ng,nd,nr] per unit. */
typedef struct {E2I G,NR,AC,SC,Q,L,DC,D;int has_names;const E2I *data_counts,*globals,*origins,*datarel,*fn_bind,*origin_ids;const unsigned char *ast,*source,*fn_names,*origin_names,*raw_data;} E2SymbolInput;
typedef struct {E2Result storage;E2I S,N,G,NR,L,D;E2I *counts,*meta,*locals,*globals,*stringprefix,*nameprefix,*head,*map,*fnmap,*refs,*alignment;unsigned char *names,*data,*valid;unsigned *status;} E2Symbols;
typedef struct {E2Result storage;E2I B,capacity;E2I *sections,*count;unsigned char *bytes,*valid;unsigned *status;} E2Object;
int e2_symbols_run(const E2Runtime*,const E2SSA*,const E2Result*,const E2SymbolInput*,E2I input_capacity,E2Symbols*);
int e2_symbols_release(const E2Runtime*,E2Symbols*);
int e2_object_run(const E2Runtime*,const E2Machine*,const E2Symbols*,const E2SymbolInput*,E2I capacity,E2Object*);
int e2_object_release(const E2Runtime*,E2Object*);
/* E37 resident Plan producer interface. No counts copied to host. */
typedef struct {E2I B,K,F,V,E,G,A,LC,P,D,O;const E2I *counts,*blocks,*vp,*vt,*ev,*args,*targets,*mem,*edges,*order,*origins;} E2Plan;
typedef struct {E2Result storage;E2SSA ssa;E2I *rep,*lp;unsigned char *active,*reach,*accepted;} E2FinalSSA;
int e2_plan_run(const E2Runtime*,const E2Plan*,int reach_rounds,int undef_rounds,int live_rounds,E2FinalSSA*);
int e2_plan_release(const E2Runtime*,E2FinalSSA*);
typedef struct {E2FinalSSA final;E2Result allocated;E2Symbols symbols;E2Machine machine;E2Object object;int completed;} E2Compilation;
/* All logical results and status remain device-resident until final retrieval.
 * n,m,text,obj are capacity limits; callers do not inspect intermediate rows. */
int e2_compile_plan(const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I n,E2I m,E2I text,E2I obj,E2Compilation*);
int e2_compile_release(const E2Runtime*,E2Compilation*);
int e17aw_lower_data_only(const E2Runtime*,const E2SymbolInput*,E2I,E2I,E2I,E2Compilation*);
#endif
