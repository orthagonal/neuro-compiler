float ncc_ptx_as_f32(unsigned x);
unsigned ncc_ptx_as_u32(float x);
int ncc_ptx_atomic_add_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
unsigned ncc_ptx_ntid_x(void);
float *ncc_ptx_shared_f32(unsigned count);
unsigned int *ncc_ptx_shared_u32(unsigned count);
unsigned ncc_ptx_tid_x(void);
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
void ncc_dev_live_local_block(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,float *z,int *active,Candidate *out,int *ns,int len,int live,int step,float penalty,int k,int norm,Candidate *tile){
    int j=(int)ncc_ptx_ctaid_x();if(j>=live)return;
    
    if(norm){if(ncc_ptx_tid_x()==0&&active[j]>0&&ncc_dev_live_norm_row(z+j*186,186))active[j]=-1;ncc_ptx_barrier();}
    if(active[j]<0){if(ncc_ptx_tid_x()==0)ns[j]=-1;return;}
    for(int a=(int)ncc_ptx_tid_x();a<512;a+=(int)ncc_ptx_ntid_x()){tile[a].score=-ncc_ptx_as_f32(0x7f800000u);tile[a].parent=j;tile[a].action=-1;tile[a].next=0;tile[a].prec=0;if(a<478)ncc_dev_live_candidate(g,b,tok,lex,counts,spine,z,active,len,step,0,penalty,j,a,tile+a);}
    ncc_ptx_barrier();
    if(k<32){if(ncc_ptx_tid_x()==0)ns[j]=ncc_dev_live_small_top(tile,out+j*k,k);return;}
    for(int size=2;size<=512;size*=2)for(int gap=size/2;gap;gap/=2){
        for(int i=(int)ncc_ptx_tid_x();i<512;i+=(int)ncc_ptx_ntid_x()){int q=i^gap;if(q>i)ncc_dev_live_compare_swap(tile,i,q,(i&size)==0);}
        ncc_ptx_barrier();
    }
    if(ncc_ptx_tid_x()==0){int n=0;while(n<k&&tile[n].action>=0)n++;ns[j]=n;}
    for(int i=(int)ncc_ptx_tid_x();i<k;i+=(int)ncc_ptx_ntid_x()){out[j*k+i].score=tile[i].score;out[j*k+i].parent=tile[i].parent;out[j*k+i].action=tile[i].action;out[j*k+i].next=tile[i].next;out[j*k+i].prec=tile[i].prec;}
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
void ncc_dev_live_chart_block(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,float *z,int *active,Candidate *out,int *nsout,int len,int live,int step,float penalty,int k,int norm,int chart,const unsigned long long *bits,const int *map,const unsigned char *scope,int scope_on,const unsigned long long *tails,int ns,int w,int full_tails,Candidate *tile){
    int j=(int)ncc_ptx_ctaid_x();if(j>=live)return;
    
    if(norm){if(ncc_ptx_tid_x()==0&&active[j]>0&&ncc_dev_live_norm_row(z+j*186,186))active[j]=-1;ncc_ptx_barrier();}
    if(active[j]<0){if(ncc_ptx_tid_x()==0)nsout[j]=-1;return;}
    for(int a=(int)ncc_ptx_tid_x();a<478;a+=(int)ncc_ptx_ntid_x())ncc_dev_live_chart_candidate(g,b,tok,lex,counts,spine,z,active,len,step,chart,penalty,j,a,bits,map,scope,scope_on,tails,ns,w,full_tails,tile+a);
    ncc_ptx_barrier();if(ncc_ptx_tid_x()==0)nsout[j]=ncc_dev_live_chart_topk(tile,out+j*k,k);
}

void ncc_live_fused(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,float *z,int *active,Candidate *out,int *ns,int len,int live,int step,float penalty,int k,int norm){unsigned *tile_storage=ncc_ptx_shared_u32(2560u);Candidate *tile=(Candidate *)tile_storage;
    ncc_dev_live_local_block(g,b,tok,lex,counts,spine,z,active,out,ns,len,live,step,penalty,k,norm,tile);
}

void ncc_live_chart_fused(const unsigned char *g,const Beam *b,const long long *tok,const long long *lex,const long long *counts,const long long *spine,float *z,int *active,Candidate *out,int *nsout,int len,int live,int step,float penalty,int k,int norm,int chart,const unsigned long long *bits,const int *map,const unsigned char *scope,int scope_on,const unsigned long long *tails,int ns,int w,int full_tails){unsigned *tile_storage=ncc_ptx_shared_u32(2390u);Candidate *tile=(Candidate *)tile_storage;
    ncc_dev_live_chart_block(g,b,tok,lex,counts,spine,z,active,out,nsout,len,live,step,penalty,k,norm,chart,bits,map,scope,scope_on,tails,ns,w,full_tails,tile);
}

float ncc_dev_neural_lut_gelu(float x,const float *table){if(x<=-8.f)return 0.f;if(x>=8.f)return x;float t=(x+8.f)*512.f;int i=(int)t;if(i>=8192)return table[8192];float f=t-(float)i;return table[i]+f*(table[i+1]-table[i]);}
unsigned ncc_dev_neural_tr_slot(const int *key){unsigned h=(unsigned)key[0];for(int i=1;i<5;i++)h=h*16777619u+(unsigned)key[i];return h&(8192-1);}
void ncc_dev_neural_tr_key(const unsigned char *g,const Beam *v,int *key){int d=v->dep;key[0]=v->pos;key[1]=ncc_dev_remap(g,d?v->frame[d-1].action:588);key[2]=ncc_dev_remap(g,d?v->frame[d-1].last:588);key[3]=ncc_dev_remap(g,v->prev);key[4]=d;}
int ncc_dev_neural_tr_equal(const int *a,const int *b){for(int i=0;i<5;i++)if(a[i]!=b[i])return 0;return 1;}
float ncc_dev_neural_tr_input(const float *f,const float *w,const int *key,int i){if(i<96)return f[key[0]*96+i];if(i<168){int j=(i-96)/24;return w[key[j+1]*24+(i-96)%24];}return w[7152+(key[4]>127?127:key[4])*8+i-168];}
float ncc_dev_neural_tr_hidden(const float *x,const float *w,const float *t,int j,int layout){float v=w[30704+j];for(int k=0;k<176;k++)v+=x[k]*w[8176+(layout?k*128+j:j*176+k)];return v!=v?v:ncc_dev_neural_lut_gelu(v,t);}
float ncc_dev_neural_tr_output(const float *h,const float *w,int j,int layout){float v=w[54640+j];for(int k=0;k<128;k++)v+=h[k]*w[30832+(layout?k*186+j:j*128+k)];return v;}
void ncc_dev_neural_block(const unsigned char *g,const Beam *beams,const float *f,const float *w,const float *t,int *keys,const int *cache_keys,const float *cache_z,float *z,int *active,int *miss,int *stats,int live,int len,float best,int caching,int layout,float *x,float *h){
    int j=(int)ncc_ptx_ctaid_x(),lane=(int)ncc_ptx_tid_x();if(j>=live)return;
    const Beam *v=beams+j;float *row=z+j*186;int *key=keys+j*5;
    
    if(!lane){active[j]=v->score>best&&v->dep<128;miss[j]=0;
        if(active[j]){if(v->pos<0||v->pos>len||v->dep<0)active[j]=-1;else {ncc_dev_neural_tr_key(g,v,key);for(int k=1;k<=3;k++)if(key[k]<0||key[k]>=298)active[j]=-1;}}
        if(active[j]>0){int hit=caching&&ncc_dev_neural_tr_equal(key,cache_keys+ncc_dev_neural_tr_slot(key)*5);miss[j]=!hit;
            ncc_ptx_atomic_add_i32(stats+(hit?0:1),1);
        }
    }
    ncc_ptx_barrier();
    if(active[j]<=0)return;
    if(!miss[j]){
        if(lane<186)row[lane]=cache_z[ncc_dev_neural_tr_slot(key)*186+lane];
        return;
    }
    if(lane<176)x[lane]=ncc_dev_neural_tr_input(f,w,key,lane);ncc_ptx_barrier();
    if(lane<128)h[lane]=ncc_dev_neural_tr_hidden(x,w,t,lane,layout);ncc_ptx_barrier();
    if(lane<186)row[lane]=ncc_dev_neural_tr_output(h,w,lane,layout);ncc_ptx_barrier();
    if(!lane&&ncc_dev_live_norm_row(row,186))active[j]=-1;
}
void ncc_live_neural_local(const unsigned char *g,const Beam *b,const float *f,const float *weights,const float *t,int *keys,const int *cache_keys,const float *cache_z,float *z,int *active,int *miss,int *stats,int live,int len,float best,const long long *tok,const long long *lex,const long long *counts,const long long *spine,Candidate *out,int *nsout,int step,float penalty,int k,int chart,const unsigned long long *bits,const int *map,const unsigned char *scope,int scope_on,const unsigned long long *tails,int ns,int w,int full_tails,int layout){float *x=ncc_ptx_shared_f32(176u);float *h=ncc_ptx_shared_f32(128u);unsigned *tile_storage=ncc_ptx_shared_u32(2560u);Candidate *tile=(Candidate *)tile_storage;
    ncc_dev_neural_block(g,b,f,weights,t,keys,cache_keys,cache_z,z,active,miss,stats,live,len,best,0,layout,x,h);
    ncc_ptx_barrier();
    if(chart)ncc_dev_live_chart_block(g,b,tok,lex,counts,spine,z,active,out,nsout,len,live,step,penalty,k,0,chart,bits,map,scope,scope_on,tails,ns,w,full_tails,tile);
    else ncc_dev_live_local_block(g,b,tok,lex,counts,spine,z,active,out,nsout,len,live,step,penalty,k,0,tile);
}

