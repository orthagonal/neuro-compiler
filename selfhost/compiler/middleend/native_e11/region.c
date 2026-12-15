/* G4B19J collect.graph: memoized operand-order DFS, depth 2/4/8,
 * postorder numbering, first-encounter live-ins, <=2 leaves, 128 tokens.
 * ResidentSSA adapter narrows to the frozen R19 homogeneous scalar domain.
 * No new rewrite rules. Each root/depth has independent bounded scratch.
 * Outputs are candidate graphs, NOT permission to splice machine code. */
#include "legacy/e17_history/native_e2/device.h"
#include "../../b3/ops.h"
typedef unsigned long long W;
static int ncc_dev_e11_width(I ty){return ty==6||ty==7?32:ty==8||ty==9?64:0;}
static int ncc_dev_e11_r19(I o){return o==OP_add||o==OP_sub||o==OP_mul||o==OP_and||o==OP_or||o==OP_xor||o==OP_shl||o==OP_lshr||o==OP_ashr;}
/* These are in collect.OPS, but outside R19. A depth-limited leaf is still
 * permitted, as in the original collector. Do not silently truncate expansion. */
static int ncc_dev_e11_expand(I o){return ncc_dev_e11_r19(o)||o==OP_udiv||o==OP_urem||(o>=OP_eq&&o<=OP_uge)||o==OP_cast;}
static int ncc_dev_e11_find(const I*id,int n,I row){for(int j=0;j<n;j++)if(id[j]==row)return j;return -1;}
static int ncc_dev_e11_hex(W v){int n=1;while(v>=16){v>>=4;n++;}return n;}
/* reason 0=not a live scalar root, 1=accepted, 2=width/invalid input,
 * 3=leaf limit, 4=unsupported expansion, 5=capacity/token limit,
 * 6=shift outside conservative proven domain, 7=bad dependency. */
void ncc_e11_regions(I B,I S,int C,const I*counts,const I*rows,const I*args,const I*mem,const unsigned char*live,const U*producer,int*op,int*width,I*value,int*ref,int*count,I*id,I*leaf,I*reason,I*scratch){
 I q=lane_id();if(q>=B*S*3)return;I b=q/(S*3),root=(q/3)%S;int dep=q%3==0?2:q%3==1?4:8;I n=counts[b*8],nl=counts[b*8+1],nf=counts[b*8+7];
 int *o=op+q*C,*w=width+q*C,*a=ref+q*C*2;I *v=value+q*C,*m=id+q*C,*l=leaf+q*2,*s=scratch+q*40;reason[q]=0;count[q]=0;l[0]=-1;l[1]=-1;
 for(int k=0;k<C;k++){o[k]=0;w[k]=32;v[k]=0;a[2*k]=-1;a[2*k+1]=-1;m[k]=-1;}
 if(producer[b]||n<0||n>S||nl<0||nl>n||root<nl||root>=n)return;
 const I*r=rows+b*S*7,*ar=args+b*S*32,*mm=mem+b*S;const unsigned char*lv=live+b*S;
 if(!lv[root]||!ncc_dev_e11_r19(r[7*root]))return;
 int Wd=ncc_dev_e11_width(r[7*root+1]);I f=r[7*root+3];if(!Wd||f<0||f>=nf){reason[q]=2;return;}
 I *stack=s,*phase=s+10,*left=s+20,*right=s+30;int sp=1,sz=0,leaves=0,tokens=5,ops=0;stack[0]=root;phase[0]=0;
 while(sp){I row=stack[sp-1],st=phase[sp-1];int depth=dep-sp+1;
  if(row<0||row>=n||!lv[row]||r[row*7+3]!=f||r[row*7]==OP_undef){reason[q]=7;return;}
  if(st==0){if(ncc_dev_e11_find(m,sz,row)>=0){sp--;continue;}for(int k=0;k<sp-1;k++)if(stack[k]==row){reason[q]=7;return;}
   if(ncc_dev_e11_width(r[7*row+1])!=Wd){reason[q]=2;return;}
   if(sz>=C-1){reason[q]=5;return;}I x=r[7*row];
   if(x==OP_const){W bits=(W)r[row*7+5];if(Wd==32)bits=bits&4294967295UL;o[sz]=OP_const;w[sz]=Wd;v[sz]=(I)bits;m[sz++]=row;tokens+=3+ncc_dev_e11_hex(bits);sp--;continue;}
   if(depth&&ncc_dev_e11_expand(x)){
    if(!ncc_dev_e11_r19(x)||mm[row]!=-1){reason[q]=4;return;}
    I u=ar[32*row],z=ar[32*row+1];for(int k=2;k<32;k++)if(ar[32*row+k]!=-1){reason[q]=7;return;}
    if(u<0||z<0||u>=n||z>=n||sp>=10){reason[q]=7;return;}
    left[sp-1]=u;right[sp-1]=z;phase[sp-1]=1;stack[sp]=u;phase[sp++]=0;continue;
   }
   if(leaves>=2){reason[q]=3;return;}l[leaves]=row;o[sz]=OP_arg;w[sz]=Wd;v[sz]=leaves++;m[sz++]=row;tokens+=2;sp--;
  }else if(st==1){phase[sp-1]=2;stack[sp]=right[sp-1];phase[sp++]=0;}
  else{int u=ncc_dev_e11_find(m,sz,left[sp-1]),z=ncc_dev_e11_find(m,sz,right[sp-1]);I x=r[7*row];if(u<0||z<0){reason[q]=7;return;}if(sz>=C-1){reason[q]=5;return;}
   if((x==OP_shl||x==OP_ashr||x==OP_lshr)&&(o[z]!=OP_const||(W)v[z]>=(W)Wd)){reason[q]=6;return;}
   o[sz]=(int)x;w[sz]=Wd;a[2*sz]=u;a[2*sz+1]=z;m[sz++]=row;tokens+=5;ops++;sp--;
  }
 }
 if(!ops||tokens>128||sz>=C||sz<2||m[sz-1]!=root){reason[q]=5;return;}
 o[sz]=OP_ret;w[sz]=Wd;a[2*sz]=sz-1;count[q]=sz+1;reason[q]=1;
}
/* Direct SSA use counts, including memory dependencies and PHI inputs.
 * Used only for conservative boundary metadata, never permission to delete. */
void ncc_e11_clear(I N,I*out){I j=lane_id();if(j<N)out[j]=0;}
void ncc_e11_uses(I B,I S,const I*counts,const I*args,const I*mem,const unsigned char*live,const U*producer,I*uses){I q=lane_id();if(q>=B*S)return;I b=q/S,j=q%S,n=counts[b*8];if(producer[b]||n<0||n>S||j>=n||!live[q])return;for(int k=0;k<33;k++){I v=k==32?mem[q]:args[32*q+k];if(v>=0&&v<n)ncc_ptx_atomic_add_u64((W*)(uses+b*S+v),1);}}
void ncc_e11_phi_uses(I B,I S,I P,const I*counts,const I*phi,const unsigned char*live,const U*producer,I*uses){I q=lane_id();if(q>=B*P)return;I b=q/P,j=q%P,n=counts[b*8],np=counts[b*8+4];if(producer[b]||n<0||n>S||np<0||np>P||j>=np)return;I a=phi[3*q],v=phi[3*q+2];if(a>=0&&a<n&&v>=0&&v<n&&live[b*S+a])ncc_ptx_atomic_add_u64((W*)(uses+b*S+v),1);}
/* meta: [root, function, block, expanded ops, shared internal ops,
 * potentially replaceable ops, crosses blocks]. keep[] conservatively marks
 * expanded definitions needed by other uses and their expanded dependencies. */
void ncc_e11_boundary(I B,I S,int C,const I*rows,const I*uses,const int*op,const int*ref,const int*count,const I*id,const I*reason,I*meta,I*keep,I*prefix){I q=lane_id();if(q>=B*S*3)return;I b=q/(S*3),root=(q/3)%S;I *h=meta+q*7,*k=keep+q*C;prefix[q]=reason[q]==1;for(int j=0;j<C;j++)k[j]=0;for(int j=0;j<7;j++)h[j]=0;h[0]=root;if(reason[q]!=1)return;const I*r=rows+b*S*7,*m=id+q*C,*u=uses+b*S;const int*o=op+q*C,*a=ref+q*C*2;int n=count[q]-1;h[1]=r[7*root+3];h[2]=r[7*root+2];for(int j=0;j<n;j++)if(ncc_dev_e11_r19(o[j])){h[3]++;if(r[7*m[j]+2]!=h[2])h[6]=1;I inside=0;for(int t=j+1;t<n;t++)if(ncc_dev_e11_r19(o[t])){inside+=a[2*t]==j;inside+=a[2*t+1]==j;}if(j!=n-1&&u[m[j]]!=inside){h[4]++;k[j]=1;}}
 for(int j=n-2;j>=0;j--)if(k[j]&&ncc_dev_e11_r19(o[j])){int x=a[2*j],y=a[2*j+1];if(ncc_dev_e11_r19(o[x]))k[x]=1;if(ncc_dev_e11_r19(o[y]))k[y]=1;}
 for(int j=0;j<n;j++)if(ncc_dev_e11_r19(o[j])&&!k[j])h[5]++;
}
/* Inclusive, stable device prefix. All dispatch depends on fixed capacity. */
void ncc_e11_scan(I N,I step,const I*in,I*out){I j=lane_id();if(j<N)out[j]=in[j]+(j>=step?in[j-step]:0);}
/* Fixed-size output tiles for the unchanged R19 schedule. Padded slots have
 * a safe constant-return graph and source slot -1. No CPU count reads. */
void ncc_e11_gather(I N,int C,I start,int G,const I*prefix,const int*op,const int*width,const I*value,const int*ref,const int*count,int*oo,int*ww,I*vv,int*rr,int*cc,U*eligible,I*slot){I q=lane_id();if(q>=G)return;I rank=start+q,lo=0,hi=N;while(lo<hi){I m=lo+(hi-lo)/2;if(prefix[m]<=rank)lo=m+1;else hi=m;}int valid=lo<N;eligible[q]=valid;slot[q]=valid?lo:-1;cc[q]=valid?count[lo]:2;for(int j=0;j<C;j++){I k=q*C+j,z=lo*C+j;oo[k]=valid?op[z]:j==0?OP_const:j==1?OP_ret:0;ww[k]=valid?width[z]:32;vv[k]=valid?value[z]:0;rr[2*k]=valid?ref[2*z]:j==1?0:-1;rr[2*k+1]=valid?ref[2*z+1]:-1;}}
