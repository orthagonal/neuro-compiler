#ifndef NCC_LIVE_SEARCH_H
#define NCC_LIVE_SEARCH_H
#include <stdint.h>
/* Live experimental device ABI: frozen A22 grammar, LP64, 128 frames.
 * The host retains normalization, chart/scope checks and final acceptance. */
#define NCC_LIVE_GRAMMAR_BYTES 28306997UL
#define NCC_LIVE_BEAM_BYTES 3600UL
#define NCC_LIVE_CAND_BYTES 20UL
#define NCC_LIVE_META_BYTES 28UL
typedef struct {float score;int pos,dep,ctx[4];} NccLiveMeta;
int ncc_live_end(void);
int ncc_live_packet_steps(void);
void ncc_live_report_io(void);
void ncc_live_pin_grammar(const unsigned char *);
int ncc_live_begin(const unsigned char *, const void *, const void *, const void *, const void *, int, int, const void *, int);
void ncc_live_chart_discard(void);
int ncc_live_chart_build(const int *,const void *,int,const int *,const int *,int,int,int,void *);
int ncc_live_chart_begin(const void *,int,int,int,const int *,const unsigned char *,int);
int ncc_live_score(const float *, const int *, int, int, int, float, void *, int *, float *, const void *, void *, int *);
int ncc_live_advance(const void *, int, int, void *, int);
int ncc_live_trace(int,int,int64_t *,int64_t *);
int ncc_live_metadata(NccLiveMeta *,int);
int ncc_live_neural_begin(const float *,const float *,const float *,int);
int ncc_front_live_neural_begin(const float *,const float *,int);
int ncc_live_neural_step(int,float);
int ncc_live_chunk_run(int,int,int,float,float,int*,int*,int*,int*,int*);
int ncc_live_neural_report(void);
#endif
