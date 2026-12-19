#ifndef NCC_B3_SSA_H
#define NCC_B3_SSA_H
#include <stdint.h>
#include <stddef.h>
/* Numeric plan and SSA contracts; all ids are signed int64, -1 absent. */
typedef int64_t I;
#define AW 64
#define WIRE_AW1 16
#define B3_CAP 2000000
/* Generated from frozen S15 opcode vocabulary. */
#include "ops.h"
typedef struct { I nf,nb,ne,nv,nedge,nu; I *blocks,*vp,*vt,*ev,*args,*targets,*mem,*edges,*order,*origins; I ng,nd,nr,*globals,*relocs; unsigned char *data; } Plan;
typedef struct { I n,nl,nb,ne,nphi,nedge,nu; I *rows,*args,*targets,*mem,*phi,*edges,*rep,*lp,*order,*call; unsigned char *reach,*active,*live,*accepted; } SSA;
int b3_ssa(const Plan *p,SSA *s);
void b3_free(SSA *s);
int b3_write(const char *path,const SSA *s);
int b3_plan_read(const char *path,Plan *p);
void b3_plan_free(Plan *p);
int b3_verify(const Plan *p,const SSA *s);
#endif
