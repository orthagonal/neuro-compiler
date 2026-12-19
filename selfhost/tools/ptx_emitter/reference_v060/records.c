int ncc_ptx_atomic_or_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
unsigned ncc_ptx_ntid_x(void);
int *ncc_ptx_shared_i32(unsigned count);
unsigned ncc_ptx_tid_x(void);
typedef struct {int action,state,last,opened,own,left,chosen;} Frame;
typedef struct {float score;int pos,dep,prev;Frame frame[128];} Beam;
typedef struct {float score;int parent,action,next,prec;} Candidate;
void ncc_live_local(const Candidate *in,Candidate *out,int *counts,int live,int k){
    unsigned j=ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x();if(j>=(unsigned)live)return;
    Candidate *row=out+j*k;const Candidate *src=in+j*478;int n=0;
    for(int a=0;a<478;a++){
        const Candidate *c=src+a;if(c->action<0)continue;int i=n;
        if(i==k){if(c->score<=row[i-1].score)continue;i--;}else n++;
        while(i>0&&c->score>row[i-1].score){{row[i].score=row[i-1].score;row[i].parent=row[i-1].parent;row[i].action=row[i-1].action;row[i].next=row[i-1].next;row[i].prec=row[i-1].prec;}i--;}
        {row[i].score=(*c).score;row[i].parent=(*c).parent;row[i].action=(*c).action;row[i].next=(*c).next;row[i].prec=(*c).prec;}
    }
    counts[j]=n;
    for(int a=n;a<k;a++){row[a].score=0;row[a].parent=0;row[a].action=-1;row[a].next=0;row[a].prec=0;}
}
int ncc_dev_live_merge_before(const Candidate *rows,int a,int b){
    if(a<0)return 0;if(b<0)return 1;
    float x=rows[a].score,y=rows[b].score;
    return x>y||(x==y&&a<b);
}
void ncc_live_global_merge(const Beam *beams,const Candidate *rows,const int *ns,Candidate *selected,int *result,int live,int k,int width,int len){
    int *cursor=ncc_ptx_shared_i32(512u); int *reduce=ncc_ptx_shared_i32(256u); int *terminal=ncc_ptx_shared_i32(1u); int *n=ncc_ptx_shared_i32(1u);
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

