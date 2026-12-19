float ncc_ptx_as_f32(unsigned x);
unsigned ncc_ptx_as_u32(float x);
int ncc_ptx_atomic_add_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
float ncc_ptx_down_f32(unsigned mask,float x,unsigned lane);
int ncc_ptx_down_i32(unsigned mask,int x,unsigned lane);
float *ncc_ptx_job_f32(unsigned long long x);
int *ncc_ptx_job_i32(unsigned long long x);
long long *ncc_ptx_job_i64(unsigned long long x);
unsigned long long *ncc_ptx_job_u64(unsigned long long x);
unsigned char *ncc_ptx_job_u8(unsigned long long x);
unsigned int *ncc_ptx_shared_u32(unsigned count);
int ncc_ptx_shfl_i32(unsigned mask,int x,unsigned lane);
void ncc_ptx_syncwarp(unsigned mask);
unsigned ncc_ptx_tid_x(void);
typedef struct {float score;int pos,dep,ctx[4];} NccLiveMeta;
typedef struct {int action,state,last,opened,own,left,chosen;} Frame;
typedef struct {float score;int pos,dep,prev;Frame frame[128];} Beam;
Beam *ncc_ptx_job_beam(unsigned long long x);

typedef struct {float score;int parent,action,next,prec;} Candidate;
static const int b_op[590] = {0,0,0,0,0,0,0,0,2,2,2,2,0,1,1,1,1,1,1,1,0,0,0,0,0,5,5,5,0,0,0,0,0,0,0,0,3,3,0,0,0,0,0,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,6,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,5,5,5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,3,3,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,0,0,0,0,0,4,4,4,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,7,7,7,0,0,0,0,0,0,0,8,8,8,8,8,8,8,8,8,8,8,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,6,6,6,6,6,6,6,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_open[590] = {0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_bin[590] = {0,0,0,0,0,0,0,0,1,1,1,1,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_left[590] = {0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1,0,0,1,0,0,0,1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_right[590] = {0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_true[590] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int b_prec[577] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,13,2,8,5,2,0,0,13,2,12,0,2,1,12,0,2,0,0,0,13,2,0,0,10,11,2,10,2,9,10,10,11,2,3,0,0,0,0,0,0,0,0,7,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,2,4,0,0};
int ncc_dev_get(const unsigned char *g,int off,int index){const unsigned char *p=g+off+(unsigned long long)index*8;unsigned v=(unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);return (int)v;}
int ncc_dev_initial(const unsigned char *g,int a){return ncc_dev_get(g,1798865,a);}
int ncc_dev_first(const unsigned char *g,int st,int t){return g[28266281+st*99+t];}
int ncc_dev_nullable(const unsigned char *g,int st){return g[28303604+st];}
int ncc_dev_minimum(const unsigned char *g,int st){return ncc_dev_get(g,28303981,st);}
int ncc_dev_remap(const unsigned char *g,int a){return ncc_dev_get(g,0,a);}
int ncc_dev_term(int l){int t=l-478;return t<0?0:t>=99?99-1:t;}
int ncc_dev_comma_allowed(int st,int a){return !((st==147&&a==36)||((st==56||st==60)&&a==277));}
int ncc_dev_permit(const unsigned char *g,const Beam *b,int a,int nxt,int lx,int qlx,int len,int step,const long long *counts,const long long *spine,int chart_only){
    int d=b->dep,pos=b->pos;int st=d?b->frame[d-1].state:0;
    if(!d){if(a!=177||step)return 0;}else if(a==0){if(nxt<0||pos>=len||lx<0)return 0;}else if(a==1){if(!g[1798488+st]||(d==1&&pos!=len))return 0;}else if(a==177||nxt<0)return 0;
     
    if(d&&!ncc_dev_comma_allowed(st,a))return 0;
    if(chart_only>=3)return 1;
    if(!chart_only){
    int t=ncc_dev_term(lx),qt=ncc_dev_term(qlx),cur=lx>=478&&pos<len,following=qlx>=478&&pos+1<len;
    int outer=0,onext=0,onull=1,omin=0;
    for(int i=0;i<d-1;i++)omin+=ncc_dev_minimum(g,b->frame[i].state);
    for(int i=d-2;i>=0;i--){int s=b->frame[i].state;outer|=ncc_dev_first(g,s,t);onext|=ncc_dev_first(g,s,qt);if(!ncc_dev_nullable(g,s)){onull=0;break;}}
    int ook=(outer&&cur)||(onull&&pos==len),nok=(onext&&following)||(onull&&pos+1==len);
    int ns=nxt<0?0:nxt;
    if(a>=2){int child=ncc_dev_initial(g,a);if(!((ncc_dev_first(g,child,t)&&cur)||ncc_dev_nullable(g,child)))return 0;
        int cont=(ncc_dev_first(g,ns,t)&&cur)||(ncc_dev_nullable(g,ns)&&ook);
        int can=(ncc_dev_first(g,child,t)&&cur)||(ncc_dev_nullable(g,child)&&cont);
        int need=ncc_dev_minimum(g,child)+ncc_dev_minimum(g,ns)+omin;
        if(!d&&a==177){can=(ncc_dev_first(g,349,t)&&cur)||(ncc_dev_nullable(g,349)&&pos==len);need=ncc_dev_minimum(g,349);}
        if(!can||need>len-pos)return 0;
        int cls=b_op[a];if(cls){int used=0;for(int i=0;i<d;i++)if(b->frame[i].opened==pos&&b_op[b->frame[i].action]==cls)used++;if(counts[pos*9+cls]<=used)return 0;}
    }else if(a==0){if(!((ncc_dev_first(g,ns,qt)&&following)||(ncc_dev_nullable(g,ns)&&nok))||ncc_dev_minimum(g,ns)+omin>len-pos-1)return 0;}
    else if(!ook)return 0;
    int req=(int)spine[pos];if(req>=0){int have=0;for(int i=0;i<d;i++)if(b->frame[i].opened==pos&&b_open[b->frame[i].action])have++;if((a==0&&have!=req)||(a>=2&&b_open[a]&&have>=req))return 0;}
    }
    if(d){const Frame *f=&b->frame[d-1];int cp=f->own,lp=f->left,sp=lx<0?0:b_prec[lx];
        if(a==0&&b_bin[f->action]&&!cp&&sp>0&&lp>0&&(lp<sp||(lp==sp&&sp<=3&&sp>=2)))return 0;
        if(a==1&&d>1){const Frame *p=&b->frame[d-2];int pp=p->own;
            int bad=cp>0&&pp>0&&(cp<pp||(cp==pp&&(((pp==1||pp>=4)&&b_right[f->action])||((pp==2||pp==3)&&b_left[f->action]))));
            if(b_bin[p->action]&&!(pp==3&&b_true[f->action])&&bad)return 0;
        }
    }
    return 1;
}
void ncc_dev_advance(const unsigned char *g,Beam *b,const Candidate *c,int tk,int lx){
    int d=b->dep,a=c->action;b->score=c->score;b->prev=a;
    if(d){Frame *f=&b->frame[d-1];if(a==0){if(b_bin[f->action]&&!f->own)f->own=b_prec[lx<0?0:lx];f->state=c->next;f->last=478+tk;}
        else if(a>=2){f->state=c->next;f->last=a;}
        else if(d>1&&b_left[f->action])b->frame[d-2].left=f->own;}
    if(a>=2){b->frame[d].action=a;b->frame[d].state=ncc_dev_initial(g,a);b->frame[d].last=588;b->frame[d].opened=b->pos;b->frame[d].own=0;b->frame[d].left=0;b->frame[d].chosen=c->prec;b->dep++;}
    else if(a==1)b->dep--;else b->pos++;
}
void ncc_dev_live_candidate(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,const float *z,const int *active,int len,int step,int chart,float penalty,int j,int a,Candidate *out){
    const Beam *v=b+j;Candidate c={-ncc_ptx_as_f32(0x7f800000u),j,-1,0,0};
    if(active[j]>0){
        int pos=v->pos,d=v->dep,st=d?v->frame[d-1].state:0;
        int lx=(int)lex[pos],qlx=(int)lex[pos<len?pos+1:len],tk=(int)tok[pos];
        int nx=ncc_dev_get(g,58256,st*577+(a==0?(lx<0?0:lx):a));
        if(ncc_dev_permit(g,v,a,nx,lx,qlx,len,step,counts,spine,chart)){
            const float *r=z+j*186;float logv;
            if(a<186)logv=r[a];else{logv=-ncc_ptx_as_f32(0x7f800000u);for(int k=0;k<14;k++){int s=ncc_dev_get(g,4720,a*14+k);if(r[s]>logv)logv=r[s];}logv-=penalty;}
            int p=ncc_dev_remap(g,d?v->frame[d-1].action:588),l=ncc_dev_remap(g,d?v->frame[d-1].last:588);
            int sym=a==0?186+tk:a==1?186+111:ncc_dev_remap(g,a);
            if(!(a==177&&!d&&!step)&&!g[1802689+(p*298+l)*298+sym])logv-=0.5f;
            c.score=logv+v->score;c.action=a;c.next=nx;
        }
    }
    out->score=c.score;out->parent=c.parent;out->action=c.action;out->next=c.next;out->prec=c.prec;return;
}
float ncc_dev_live_from_bits(unsigned u){
    return ncc_ptx_as_f32(u);

}
unsigned ncc_dev_live_bits(float x){
    return ncc_ptx_as_u32(x);

}
float ncc_dev_live_exp_neg(float x){
    if(x < -80.f)return 0.f;
    int k=(int)(x*1.4426950408889634f-0.5f);
    float r=(x-(float)k*0.693145751953125f)-(float)k*0.000001428606765330187f;
    float p=1.f/5040.f;p=1.f/720.f+r*p;p=1.f/120.f+r*p;p=1.f/24.f+r*p;p=1.f/6.f+r*p;p=0.5f+r*p;p=1.f+r*p;p=1.f+r*p;
    return p*ncc_dev_live_from_bits((unsigned)(k+127)<<23);
}
float ncc_dev_live_log_sum(float x){
    unsigned u=ncc_dev_live_bits(x);int k=(int)((u>>23)&255)-127;
    float m=ncc_dev_live_from_bits((u&0x7fffffU)|0x3f800000U),t=(m-1.f)/(m+1.f),q=t*t;
    float p=1.f/15.f;p=1.f/13.f+q*p;p=1.f/11.f+q*p;p=1.f/9.f+q*p;p=1.f/7.f+q*p;p=1.f/5.f+q*p;p=1.f/3.f+q*p;p=1.f+q*p;
    return (float)k*0.6931471805599453f+2.f*t*p;
}
int ncc_dev_live_norm_row(float *z,int n){
    float mx=z[0];for(int i=0;i<n;i++){if(!(z[i]<=3.402823466e38f&&z[i]>=-3.402823466e38f))return 1;if(z[i]>mx)mx=z[i];}
    float sum=0.f;for(int i=0;i<n;i++)sum+=ncc_dev_live_exp_neg(z[i]-mx);
    float l=ncc_dev_live_log_sum(sum);for(int i=0;i<n;i++)z[i]=(z[i]-mx)-l;return 0;
}
int ncc_dev_live_precedes(const Candidate *a,const Candidate *b){
    if(a->action<0)return 0;if(b->action<0)return 1;
    return a->score>b->score||(a->score==b->score&&a->action<b->action);
}
void ncc_dev_live_compare_swap(Candidate *tile,int i,int q,int ascending){
    
    if(ascending?ncc_dev_live_precedes(tile+q,tile+i):ncc_dev_live_precedes(tile+i,tile+q)){float tmp_score=tile[i].score;tile[i].score=tile[q].score;tile[q].score=tmp_score;int tmp_parent=tile[i].parent;tile[i].parent=tile[q].parent;tile[q].parent=tmp_parent;int tmp_action=tile[i].action;tile[i].action=tile[q].action;tile[q].action=tmp_action;int tmp_next=tile[i].next;tile[i].next=tile[q].next;tile[q].next=tmp_next;int tmp_prec=tile[i].prec;tile[i].prec=tile[q].prec;tile[q].prec=tmp_prec;}
}
int ncc_dev_live_small_top(const Candidate *tile,Candidate *row,int k){
    int n=0;for(int a=0;a<478;a++){
        const Candidate *c=tile+a;if(c->action<0)continue;int i=n;
        if(i==k){if(c->score<=row[i-1].score)continue;i--;}else n++;
        while(i>0&&c->score>row[i-1].score){{row[i].score=row[i-1].score;row[i].parent=row[i-1].parent;row[i].action=row[i-1].action;row[i].next=row[i-1].next;row[i].prec=row[i-1].prec;}i--;}
        {row[i].score=(*c).score;row[i].parent=(*c).parent;row[i].action=(*c).action;row[i].next=(*c).next;row[i].prec=(*c).prec;}
    }
    for(int a=n;a<k;a++){row[a].score=0;row[a].parent=0;row[a].action=-1;row[a].next=0;row[a].prec=0;}return n;
}

int ncc_dev_live_classes(int st){if(st>=24&&st<=27)return 1<<2;if(st>=33&&st<=36)return ((1<<14)-1)&~15;if(st>=74&&st<=77)return 1<<1;if(st>=88&&st<=93)return 1<<3;return 1;}
int ncc_dev_live_relation(int p,int c,int a){if(!p||!c||(p==3&&b_true[a]))return 1;if(c<p)return 0;if(c>p)return 1;return (p==2||p==3)?!b_left[a]:!b_right[a];}
int ncc_dev_live_lexical(const unsigned char *scope,int enabled,int pos,int n,int st){if(!enabled||pos>=n)return 1;if(st==358)return scope[pos]&1;if(st==209)return scope[pos]&2;return 1;}
int ncc_dev_live_bit(const unsigned long long *a,int p){return (int)((a[p/64]>>(p%64))&1);}
int ncc_dev_live_intersects(const unsigned long long *a,const unsigned long long *b,int w){for(int i=0;i<w;i++)if(a[i]&b[i])return 1;return 0;}
int ncc_dev_live_chart_mask(const unsigned char *g,const Beam *v,const Candidate *c,const long long *lex,const unsigned long long *bits,const int *map,const unsigned char *scope,int scope_on,const unsigned long long *tail,int n,int ns,int w,int mode){
    int a=c->action,nx=c->next,p=v->pos,d=v->dep;
    if(a<0)return 0;
    if(mode!=4){
        if(a==181&&scope_on&&(p>=n||!scope[p]))return 0;
        if(!d)return a==177&&ncc_dev_live_bit((bits+((unsigned long long)(p)*(ns)+(ncc_dev_initial(g,177)))*(w)),n);
        if(a==1)return ncc_dev_live_bit(tail,p);
        if(a==0)return p<n&&ncc_dev_live_intersects((bits+((unsigned long long)(p+1)*(ns)+(nx))*(w)),tail,w);
        const unsigned long long *row=(bits+((unsigned long long)(p)*(ns)+(ncc_dev_initial(g,a)))*(w));
        for(int q=p;q<=n;q++)if(ncc_dev_live_bit(row,q)&&ncc_dev_live_intersects((bits+((unsigned long long)(q)*(ns)+(nx))*(w)),tail,w))return 1;
        return 0;
    }
    if(!d)return a==177&&ncc_dev_live_bit((bits+((unsigned long long)(p)*(ns)+(map[ncc_dev_initial(g,177)*14]))*(w)),n);
    if(a==1)return ncc_dev_live_bit(tail,p);
    int pp=v->frame[d-1].chosen,nz=map[nx*14+pp];if(nz<0)return 0;
    if(a==0){int lx=(int)lex[p];if(pp&&b_prec[lx]&&b_prec[lx]!=pp)return 0;return p<n&&ncc_dev_live_lexical(scope,scope_on,p,n,v->frame[d-1].state)&&ncc_dev_live_intersects((bits+((unsigned long long)(p+1)*(ns)+(nz))*(w)),tail,w);}
    int st=ncc_dev_initial(g,a),mask=ncc_dev_live_classes(st),out=0;
    if(!ncc_dev_live_lexical(scope,scope_on,p,n,st))return 0;
    for(int cp=0;cp<14;cp++)if(mask&(1<<cp)){
        int cs=map[st*14+cp];if(cs<0||!ncc_dev_live_relation(pp,cp,a))continue;
        const unsigned long long *row=(bits+((unsigned long long)(p)*(ns)+(cs))*(w));
        for(int q=p;q<=n;q++)if(ncc_dev_live_bit(row,q)&&ncc_dev_live_intersects((bits+((unsigned long long)(q)*(ns)+(nz))*(w)),tail,w)){out|=1<<cp;break;}
    }
    return out;
}
void ncc_dev_live_chart_candidate(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,const float *z,const int *active,int len,int step,int chart,float penalty,int j,int a,const unsigned long long *bits,const int *map,const unsigned char *scope,int scope_on,const unsigned long long *tails,int ns,int w,int full_tails,Candidate *c){
    ncc_dev_live_candidate(g,b,tok,lex,counts,spine,z,active,len,step,chart,penalty,j,a,c);
    int mask=ncc_dev_live_chart_mask(g,b+j,c,lex,bits,map,scope,scope_on,tails+((unsigned long long)j*(full_tails?128:1)+(full_tails&&b[j].dep?b[j].dep-1:0))*25,len,ns,w,chart);if(!mask)c->action=-1;c->prec=mask;return;
}
int ncc_dev_live_chart_topk(const Candidate *tile,Candidate *row,int k){
    int n=0;
    for(int a=0;a<478;a++){
        const Candidate *c=tile+a;if(c->action<0)continue;int mask=c->prec;
        for(int cp=0;cp<14;cp++)if(mask&(1<<cp)){
            int i=n;
            if(i==k){if(c->score<=row[i-1].score)continue;i--;}else n++;
            while(i>0&&c->score>row[i-1].score){{row[i].score=row[i-1].score;row[i].parent=row[i-1].parent;row[i].action=row[i-1].action;row[i].next=row[i-1].next;row[i].prec=row[i-1].prec;}i--;}
            {row[i].score=(*c).score;row[i].parent=(*c).parent;row[i].action=(*c).action;row[i].next=(*c).next;row[i].prec=(*c).prec;}row[i].prec=cp;
        }
    }
    for(int a=n;a<k;a++){row[a].score=0;row[a].parent=0;row[a].action=-1;row[a].next=0;row[a].prec=0;}return n;
}






float ncc_dev_neural_lut_gelu(float x,const float *table){if(x<=-8.f)return 0.f;if(x>=8.f)return x;float t=(x+8.f)*512.f;int i=(int)t;if(i>=8192)return table[8192];float f=t-(float)i;return table[i]+f*(table[i+1]-table[i]);}
unsigned ncc_dev_neural_tr_slot(const int *key){unsigned h=(unsigned)key[0];for(int i=1;i<5;i++)h=h*16777619u+(unsigned)key[i];return h&(8192-1);}
void ncc_dev_neural_tr_key(const unsigned char *g,const Beam *v,int *key){int d=v->dep;key[0]=v->pos;key[1]=ncc_dev_remap(g,d?v->frame[d-1].action:588);key[2]=ncc_dev_remap(g,d?v->frame[d-1].last:588);key[3]=ncc_dev_remap(g,v->prev);key[4]=d;}
int ncc_dev_neural_tr_equal(const int *a,const int *b){for(int i=0;i<5;i++)if(a[i]!=b[i])return 0;return 1;}
float ncc_dev_neural_tr_input(const float *f,const float *w,const int *key,int i){if(i<96)return f[key[0]*96+i];if(i<168){int j=(i-96)/24;return w[key[j+1]*24+(i-96)%24];}return w[7152+(key[4]>127?127:key[4])*8+i-168];}
float ncc_dev_neural_tr_hidden(const float *x,const float *w,const float *t,int j,int layout){float v=w[30704+j];for(int k=0;k<176;k++)v+=x[k]*w[8176+(layout?k*128+j:j*176+k)];return v!=v?v:ncc_dev_neural_lut_gelu(v,t);}
float ncc_dev_neural_tr_output(const float *h,const float *w,int j,int layout){float v=w[54640+j];for(int k=0;k<128;k++)v+=h[k]*w[30832+(layout?k*186+j:j*128+k)];return v;}



void ncc_dev_live_advance_row(const unsigned char *g,const Beam *cur,const Candidate *sel,const long long *tok,const long long *lex,Beam *next,int n,int *history,int step,int width,NccLiveMeta *meta,const unsigned long long *tail_cur,unsigned long long *tail_next,unsigned long long *tail_top,const unsigned long long *bits,const int *map,int chart,int ns,int w,int len,const int *device_n,unsigned j,int copied){
    if(device_n){
        if(j>=(unsigned)n)return;  
        n=*device_n;
        if(n<=0||n>width||j>=(unsigned)n){meta[j].score=0;meta[j].pos=0;meta[j].dep=0;for(int z=0;z<4;z++)meta[j].ctx[z]=0;return;}
    }else if(n<=0||j>=(unsigned)n)return;
    const Candidate *c=sel+j;Beam *v=next+j;if(!copied){const Beam *src=cur+c->parent;v->score=src->score;v->pos=src->pos;v->dep=src->dep;v->prev=src->prev;for(int i=0;i<128;i++){v->frame[i].action=src->frame[i].action;v->frame[i].state=src->frame[i].state;v->frame[i].last=src->frame[i].last;v->frame[i].opened=src->frame[i].opened;v->frame[i].own=src->frame[i].own;v->frame[i].left=src->frame[i].left;v->frame[i].chosen=src->frame[i].chosen;}}int p=v->pos;
    if(history){int i=(step*width+(int)j)*3;history[i]=c->parent;history[i+1]=c->action;history[i+2]=p;}
    if(tail_cur){
        int d=v->dep;unsigned long long *dst=tail_next+(unsigned long long)j*128*25;
        const unsigned long long *src=tail_cur+(unsigned long long)c->parent*128*25;
        int used=d?d:1;if(!copied)for(int i=0;i<used*25;i++)dst[i]=src[i];
        if(c->action>=2&&d){
            unsigned long long *out=dst+d*25;const unsigned long long *outer=out-25;
            for(int i=0;i<25;i++)out[i]=0;
            int nz=chart==4?map[c->next*14+v->frame[d-1].chosen]:c->next;
            for(int q=p;q<=len;q++)if(ncc_dev_live_intersects((bits+((unsigned long long)(q)*(ns)+(nz))*(w)),outer,w))out[q/64]|=1ull<<(q%64);
        }
        int nd=d+(c->action>=2?1:c->action==1?-1:0);
        if(tail_top)for(int i=0;i<25;i++)tail_top[j*25+i]=dst[(nd?nd-1:0)*25+i];
    }
    ncc_dev_advance(g,v,c,(int)tok[p],(int)lex[p]);
    if(meta){int d=v->dep;meta[j].score=v->score;meta[j].pos=v->pos;meta[j].dep=d;meta[j].ctx[0]=ncc_dev_remap(g,d?v->frame[d-1].action:588);meta[j].ctx[1]=ncc_dev_remap(g,d?v->frame[d-1].last:588);meta[j].ctx[2]=ncc_dev_remap(g,v->prev);meta[j].ctx[3]=d;}
}
int ncc_dev_live_merge_before(const Candidate *rows,int a,int b){
    if(a<0)return 0;if(b<0)return 1;
    float x=rows[a].score,y=rows[b].score;
    return x>y||(x==y&&a<b);
}
typedef struct {
    unsigned long long grammar, tokens, lex, counts, spine, features, weights, table;
    unsigned long long beam0, beam1, tail0, tail1, bits, map, scope, history;
    int len, width, live, step, cap, chart, ns, words, scope_on, layout;
    float best, penalty;
} NccChunkJob;
typedef struct {
    int advanced, live, status, furthest, max_live, misses;
    NccLiveMeta meta[16];
} NccChunkResult;
typedef struct {float best;int beststep,bestparent;} NccFirstState;
typedef struct {float x[704],h[512],z[744];int key[20],active[4],ns[4];Candidate rows[16],sel[4];int live,stop,advanced,furthest,max_live,misses;NccFirstState first;} ChunkScratch;
int ncc_dev_chunk_before(const Candidate *a,const Candidate *b){
    if(a->action<0)return 0;if(b->action<0)return 1;
    return a->score>b->score||(a->score==b->score&&(a->action<b->action||(a->action==b->action&&a->prec<b->prec)));
}
void ncc_dev_chunk_invalid(Candidate *c){c->score=-ncc_ptx_as_f32(0x7f800000u);c->parent=0;c->action=-1;c->next=0;c->prec=0;}
void ncc_dev_chunk_insert(Candidate *row,int k,const Candidate *c){
    if(c->action<0||!ncc_dev_chunk_before(c,row+k-1))return;
    int i=k-1;while(i>0&&ncc_dev_chunk_before(c,row+i-1)){{row[i].score=row[i-1].score;row[i].parent=row[i-1].parent;row[i].action=row[i-1].action;row[i].next=row[i-1].next;row[i].prec=row[i-1].prec;}i--;}{row[i].score=(*c).score;row[i].parent=(*c).parent;row[i].action=(*c).action;row[i].next=(*c).next;row[i].prec=(*c).prec;}
}
void ncc_dev_chunk_lane(const NccChunkJob *d,const Beam *b,const unsigned long long *tails,ChunkScratch *s,int j,int lane,Candidate *q,int step){
    for(int i=0;i<d->width;i++)ncc_dev_chunk_invalid(q+i);
    if(s->active[j]<=0)return;
    const unsigned char *g=ncc_ptx_job_u8(d->grammar);
    const long long *tok=ncc_ptx_job_i64(d->tokens),*lex=ncc_ptx_job_i64(d->lex),*counts=ncc_ptx_job_i64(d->counts),*spine=ncc_ptx_job_i64(d->spine);
    for(int a=lane;a<478;a+=32){
        Candidate c; if(d->chart)ncc_dev_live_chart_candidate(g,b,tok,lex,counts,spine,s->z,s->active,d->len,step,d->chart,d->penalty,j,a,ncc_ptx_job_u64(d->bits),ncc_ptx_job_i32(d->map),ncc_ptx_job_u8(d->scope),d->scope_on,tails,d->ns,d->words,1,&c);else ncc_dev_live_candidate(g,b,tok,lex,counts,spine,s->z,s->active,d->len,step,0,d->penalty,j,a,&c);
        if(c.action<0)continue;
        if(d->chart){int mask=c.prec;for(int cp=0;cp<14;cp++)if(mask&(1<<cp)){c.prec=cp;ncc_dev_chunk_insert(q,d->width,&c);}}
        else ncc_dev_chunk_insert(q,d->width,&c);
    }
}
void ncc_dev_chunk_key(const NccChunkJob *d,const Beam *b,ChunkScratch *s,int j,float best){
    const Beam *v=b+j;s->active[j]=v->score>best&&v->dep<128;
    if(s->active[j]){
        if(v->pos<0||v->pos>d->len||v->dep<0){s->active[j]=-1;return;}
        ncc_dev_neural_tr_key(ncc_ptx_job_u8(d->grammar),v,(s->key+j*5));
        for(int i=1;i<=3;i++)if(s->key[j*5+(i)]<0||s->key[j*5+(i)]>=298)s->active[j]=-1;
    }
}
void ncc_dev_chunk_shuffle(const Candidate *c,int delta,Candidate *r){
    r->score=ncc_ptx_down_f32(0xffffffffu,c->score,(unsigned)delta);r->parent=ncc_ptx_down_i32(0xffffffffu,c->parent,(unsigned)delta);r->action=ncc_ptx_down_i32(0xffffffffu,c->action,(unsigned)delta);r->next=ncc_ptx_down_i32(0xffffffffu,c->next,(unsigned)delta);r->prec=ncc_ptx_down_i32(0xffffffffu,c->prec,(unsigned)delta);
}
void ncc_dev_chunk_beam(const NccChunkJob *d,const Beam *b,const unsigned long long *tails,ChunkScratch *s,int j,int lane,int step,float best){
    if(!lane)ncc_dev_chunk_key(d,b,s,j,best);ncc_ptx_syncwarp(0xffffffffu);
    if(s->active[j]>0){
        const float *f=ncc_ptx_job_f32(d->features),*w=ncc_ptx_job_f32(d->weights),*t=ncc_ptx_job_f32(d->table);
        for(int i=lane;i<176;i+=32)s->x[j*176+(i)]=ncc_dev_neural_tr_input(f,w,(s->key+j*5),i);ncc_ptx_syncwarp(0xffffffffu);
        for(int i=lane;i<128;i+=32)s->h[j*128+(i)]=ncc_dev_neural_tr_hidden((s->x+j*176),w,t,i,d->layout);ncc_ptx_syncwarp(0xffffffffu);
        for(int i=lane;i<186;i+=32)s->z[j*186+i]=ncc_dev_neural_tr_output((s->h+j*128),w,i,d->layout);ncc_ptx_syncwarp(0xffffffffu);
        if(!lane){if(ncc_dev_live_norm_row(s->z+j*186,186))s->active[j]=-1;ncc_ptx_atomic_add_i32(&s->misses,1);}ncc_ptx_syncwarp(0xffffffffu);
    }
    if(s->active[j]<0){if(!lane)s->ns[j]=-1;return;}
    Candidate q[4];ncc_dev_chunk_lane(d,b,tails,s,j,lane,q,step);
    int n=0;
    for(;n<d->width;n++){
        Candidate c;{c.score=q[0].score;c.parent=q[0].parent;c.action=q[0].action;c.next=q[0].next;c.prec=q[0].prec;}int winner=lane;
        for(int gap=16;gap;gap/=2){Candidate r;ncc_dev_chunk_shuffle(&c,gap,&r);int other=ncc_ptx_down_i32(0xffffffffu,winner,(unsigned)gap);if(lane+gap<32&&ncc_dev_chunk_before(&r,&c)){{c.score=r.score;c.parent=r.parent;c.action=r.action;c.next=r.next;c.prec=r.prec;}winner=other;}}
        int valid=ncc_ptx_shfl_i32(0xffffffffu,c.action,0u)>=0;
        winner=ncc_ptx_shfl_i32(0xffffffffu,winner,0u);
        if(!valid)break;
        if(!lane){s->rows[j*d->width+n].score=c.score;s->rows[j*d->width+n].parent=c.parent;s->rows[j*d->width+n].action=c.action;s->rows[j*d->width+n].next=c.next;s->rows[j*d->width+n].prec=c.prec;}
        if(lane==winner){for(int i=1;i<d->width;i++){q[i-1].score=q[i].score;q[i-1].parent=q[i].parent;q[i-1].action=q[i].action;q[i-1].next=q[i].next;q[i-1].prec=q[i].prec;}ncc_dev_chunk_invalid(q+d->width-1);}
    }
    if(!lane)s->ns[j]=n;
}
int ncc_dev_chunk_merge(const NccChunkJob *d,const Beam *b,ChunkScratch *s){
    for(int j=0;j<s->live;j++)if(s->ns[j]<0)return -2;
    for(int j=0;j<s->live;j++)if(b[j].dep==1&&b[j].pos==d->len)
        for(int a=0;a<s->ns[j];a++)if(s->rows[j*d->width+a].action==1)return -1;
    int cursor[4]={0},n=0;
    for(;n<d->width;n++){
        int winner=-1;
        for(int j=0;j<s->live;j++)if(cursor[j]<s->ns[j]){int i=j*d->width+cursor[j];if(ncc_dev_live_merge_before(s->rows,i,winner))winner=i;}
        if(winner<0)break;{s->sel[n].score=s->rows[winner].score;s->sel[n].parent=s->rows[winner].parent;s->sel[n].action=s->rows[winner].action;s->sel[n].next=s->rows[winner].next;s->sel[n].prec=s->rows[winner].prec;}cursor[winner/d->width]++;
    }return n;
}
void ncc_dev_chunk_publish(const Beam *b,const NccChunkJob *d,ChunkScratch *s,NccChunkResult *r){
    r->advanced=s->advanced;r->live=s->live;r->status=s->stop;r->furthest=s->furthest;r->max_live=s->max_live;r->misses=s->misses;
    for(int j=0;j<s->live;j++){const Beam *v=b+j;int dep=v->dep;const unsigned char *g=ncc_ptx_job_u8(d->grammar);r->meta[j].score=v->score;r->meta[j].pos=v->pos;r->meta[j].dep=dep;r->meta[j].ctx[0]=ncc_dev_remap(g,dep?v->frame[dep-1].action:588);r->meta[j].ctx[1]=ncc_dev_remap(g,dep?v->frame[dep-1].last:588);r->meta[j].ctx[2]=ncc_dev_remap(g,v->prev);r->meta[j].ctx[3]=dep;}
}
int ncc_dev_chunk_first_merge(const NccChunkJob *d,const Beam *b,ChunkScratch *s,int step){
    int n=0;
    for(int j=0;j<s->live;j++){
        if(b[j].score<=s->first.best||b[j].dep>=128)continue;
        for(int k=0;k<s->ns[j];k++){
            const Candidate *c=s->rows+j*d->width+k;
            if(c->action==1&&b[j].dep==1&&b[j].pos==d->len){
                if(c->score>s->first.best){s->first.best=c->score;s->first.beststep=step;s->first.bestparent=j;}
            }else{
                int i=n;if(i==d->width){if(c->score<=s->sel[i-1].score)continue;i--;}else n++;
                while(i>0&&c->score>s->sel[i-1].score){{s->sel[i].score=s->sel[i-1].score;s->sel[i].parent=s->sel[i-1].parent;s->sel[i].action=s->sel[i-1].action;s->sel[i].next=s->sel[i-1].next;s->sel[i].prec=s->sel[i-1].prec;}i--;}
                {s->sel[i].score=(*c).score;s->sel[i].parent=(*c).parent;s->sel[i].action=(*c).action;s->sel[i].next=(*c).next;s->sel[i].prec=(*c).prec;}
            }
        }
    }return n;
}
void ncc_dev_chunk_execute(const NccChunkJob *jobs,NccChunkResult *results,int njobs,const NccFirstState *first,NccFirstState *first_out,ChunkScratch *s){
    if((int)ncc_ptx_ctaid_x()>=njobs)return;
    const NccChunkJob *d=jobs+ncc_ptx_ctaid_x();NccChunkResult *r=results+ncc_ptx_ctaid_x();
    
    int lane=(int)ncc_ptx_tid_x();
    if(d->width<1||d->width>4||d->live<1||d->live>d->width||d->cap<1||d->cap>64||d->step<0||d->len<1||d->len>4095||d->step+d->cap>12*(d->len+1)+64){if(!lane){r->status=-3;r->advanced=0;}return;}
    if(!lane){s->live=d->live;s->advanced=0;s->stop=0;s->furthest=0;s->max_live=d->live;s->misses=0;if(first){s->first.best=first[ncc_ptx_ctaid_x()].best;s->first.beststep=first[ncc_ptx_ctaid_x()].beststep;s->first.bestparent=first[ncc_ptx_ctaid_x()].bestparent;}}
    ncc_ptx_barrier();
    Beam *b=ncc_ptx_job_beam(d->beam0),*next=ncc_ptx_job_beam(d->beam1);
    unsigned long long *tails=ncc_ptx_job_u64(d->tail0),*nt=ncc_ptx_job_u64(d->tail1);
    for(int iter=0;iter<d->cap;iter++){
        float best=first?s->first.best:d->best;
        if(!lane)for(int j=0;j<s->live;j++)if(b[j].pos>s->furthest)s->furthest=b[j].pos;
        if(lane/32<s->live)ncc_dev_chunk_beam(d,b,tails,s,lane/32,lane%32,d->step+iter,best);ncc_ptx_barrier();
        if(!lane){int n=ncc_dev_chunk_merge(d,b,s);if(first&&n==-1)n=ncc_dev_chunk_first_merge(d,b,s,d->step+iter);if(n<=0)s->stop=n==-2?-2:n==-1?1:2;else {s->live=n;if(n>s->max_live)s->max_live=n;}}
        ncc_ptx_barrier();
        if(s->stop)break;
        {int j=lane/32,k=lane%32;if(j<s->live){
            int parent=s->sel[j].parent;const Beam *src=b+parent;Beam *dst=next+j;
            if(!k){dst->score=src->score;dst->pos=src->pos;dst->dep=src->dep;dst->prev=src->prev;}
            for(int f=k;f<128;f+=32){dst->frame[f].action=src->frame[f].action;dst->frame[f].state=src->frame[f].state;dst->frame[f].last=src->frame[f].last;dst->frame[f].opened=src->frame[f].opened;dst->frame[f].own=src->frame[f].own;dst->frame[f].left=src->frame[f].left;dst->frame[f].chosen=src->frame[f].chosen;}
            if(tails){const unsigned long long *a=tails+(unsigned long long)parent*128*25;unsigned long long *o=nt+(unsigned long long)j*128*25;int used=src->dep?src->dep:1;for(int i=k;i<used*25;i+=32)o[i]=a[i];}
            ncc_ptx_syncwarp(0xffffffffu);
        }}
        if(lane%32==0&&lane/32<s->live){int j=lane/32;
            ncc_dev_live_advance_row(ncc_ptx_job_u8(d->grammar),b,s->sel,ncc_ptx_job_i64(d->tokens),ncc_ptx_job_i64(d->lex),next,s->live,ncc_ptx_job_i32(d->history),d->step+iter,d->width,0,tails,nt,0,ncc_ptx_job_u64(d->bits),ncc_ptx_job_i32(d->map),d->chart,d->ns,d->words,d->len,0,j
            ,1
            );
        }
        ncc_ptx_barrier();
        if(!lane)s->advanced++;
        Beam *tmp=b;b=next;next=tmp;unsigned long long *tt=tails;tails=nt;nt=tt;
    }
    if(!lane){ncc_dev_chunk_publish(b,d,s,r);if(first){first_out[ncc_ptx_ctaid_x()].best=s->first.best;first_out[ncc_ptx_ctaid_x()].beststep=s->first.beststep;first_out[ncc_ptx_ctaid_x()].bestparent=s->first.bestparent;}}
}
void ncc_live_chunk4(const NccChunkJob *jobs,NccChunkResult *results,int njobs){unsigned *scratch=ncc_ptx_shared_u32(2097u);ncc_dev_chunk_execute(jobs,results,njobs,0,0,(ChunkScratch *)scratch);}
void ncc_live_first_batch(const NccChunkJob *jobs,NccChunkResult *results,int njobs,const NccFirstState *first,NccFirstState *first_out){unsigned *scratch=ncc_ptx_shared_u32(2097u);ncc_dev_chunk_execute(jobs,results,njobs,first,first_out,(ChunkScratch *)scratch);}

