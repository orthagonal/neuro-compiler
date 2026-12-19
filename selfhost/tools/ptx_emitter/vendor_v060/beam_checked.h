#ifndef NCC_BEAM_CHECKED_H
#define NCC_BEAM_CHECKED_H
#include "beam_native.h"
typedef int (*NccBeamAccept)(const int64_t *rows,int n,void *opaque);
int ncc_beam_checked(const float *weights,const unsigned char *grammar,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int length,int width,float penalty,int64_t *rows,int capacity,NccBeamAccept accept,void *opaque);
int ncc_beam_chart_checked(const float *weights,const unsigned char *grammar,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int length,int width,float penalty,int64_t *rows,int capacity,NccBeamAccept accept,void *opaque,const unsigned char *typedef_allowed,int relax);
#endif
