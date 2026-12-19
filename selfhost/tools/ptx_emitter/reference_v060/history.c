float ncc_ptx_as_f32(unsigned x);
int ncc_ptx_atomic_or_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
unsigned ncc_ptx_ntid_x(void);
int *ncc_ptx_shared_i32(unsigned count);
unsigned ncc_ptx_tid_x(void);
typedef struct {float score;int pos,dep,ctx[4];} NccLiveMeta;
typedef struct {int action,state,last,opened,own,left,chosen;} Frame;
typedef struct {float score;int pos,dep,prev;Frame frame[128];} Beam;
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
int ncc_dev_live_intersects(const unsigned long long *a,const unsigned long long *b,int w){for(int i=0;i<w;i++)if(a[i]&b[i])return 1;return 0;}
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
void ncc_live_advance_history_v2(const unsigned char *g,const Beam *cur,const Candidate *sel,const long long *tok,const long long *lex,Beam *next,int n,int *history,int step,int width,NccLiveMeta *meta,const unsigned long long *tail_cur,unsigned long long *tail_next,unsigned long long *tail_top,const unsigned long long *bits,const int *map,int chart,int ns,int w,int len,const int *device_n){
    ncc_dev_live_advance_row(g,cur,sel,tok,lex,next,n,history,step,width,meta,tail_cur,tail_next,tail_top,bits,map,chart,ns,w,len,device_n,ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x(),0);
}
int ncc_dev_live_merge_before(const Candidate *rows,int a,int b){
    if(a<0)return 0;if(b<0)return 1;
    float x=rows[a].score,y=rows[b].score;
    return x>y||(x==y&&a<b);
}
void ncc_dev_live_merge_block(const Beam *beams,const Candidate *rows,const int *ns,Candidate *selected,int *result,int live,int k,int width,int len,int *cursor,int *reduce,int *terminal,int *n){
    
    int lane=(int)ncc_ptx_tid_x();
    if(!lane){terminal[0]=0;n[0]=0;}
    for(int j=lane;j<live;j+=256)cursor[j]=0;
    ncc_ptx_barrier();
    for(int j=lane;j<live;j+=256){if(ns[j]<0)ncc_ptx_atomic_or_i32(terminal,2);else if(beams[j].dep==1&&beams[j].pos==len)
        for(int a=0;a<ns[j];a++)if(rows[j*k+a].action==1)ncc_ptx_atomic_or_i32(terminal,1); }
    ncc_ptx_barrier();
    if(terminal[0]){if(!lane)*result=(terminal[0]&2)?-2:-1;return;}
    for(int s=0;s<width;s++){
        int win=-1;
        for(int j=lane;j<live;j+=256)if(cursor[j]<ns[j]){int i=j*k+cursor[j];if(ncc_dev_live_merge_before(rows,i,win))win=i;}
        reduce[lane]=win;ncc_ptx_barrier();
        for(int gap=128;gap;gap/=2){if(lane<gap&&ncc_dev_live_merge_before(rows,reduce[lane+gap],reduce[lane]))reduce[lane]=reduce[lane+gap];ncc_ptx_barrier();}
        if(reduce[0]<0)break;
        if(!lane){int i=reduce[0];{selected[s].score=rows[i].score;selected[s].parent=rows[i].parent;selected[s].action=rows[i].action;selected[s].next=rows[i].next;selected[s].prec=rows[i].prec;}cursor[i/k]++;n[0]++;}
        ncc_ptx_barrier();
    }
    if(!lane)*result=n[0];
}
void ncc_live_merge_advance(const unsigned char *g,const Beam *cur,const Candidate *rows,const int *nsout,Candidate *selected,int *result,int live,int k,int width,int len,const long long *tok,const long long *lex,Beam *next,int *history,int step,NccLiveMeta *meta,const unsigned long long *tail_cur,unsigned long long *tail_next,unsigned long long *tail_top,const unsigned long long *bits,const int *map,int chart,int ns,int w){
    int *cursor=ncc_ptx_shared_i32(512u);int *reduce=ncc_ptx_shared_i32(256u);int *terminal=ncc_ptx_shared_i32(1u);int *n=ncc_ptx_shared_i32(1u);ncc_dev_live_merge_block(cur,rows,nsout,selected,result,live,k,width,len,cursor,reduce,terminal,n);
    ncc_ptx_barrier();
    for(unsigned j=ncc_ptx_tid_x();j<(unsigned)width;j+=ncc_ptx_ntid_x())
        ncc_dev_live_advance_row(g,cur,selected,tok,lex,next,width,history,step,width,meta,tail_cur,tail_next,tail_top,bits,map,chart,ns,w,len,result,j,0);
}

