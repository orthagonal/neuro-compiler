/* Header bytes and logical names are input tensors, not host-resolved directives.
 * A lane normalizes each input file. The ordered inclusion lane maintains the
 * same macro/conditional events as the existing preprocessor. */
#define BK_NAME 256
#define BK_DEPTH 64
void ncc_bk_normalize(I files,I stride,const B*raw,const I*lens,B*spliced,B*normal,I*nl,U*status){I f=lane_id();if(f>=files)return;I n=lens[f];if(n<0||n>stride){bad(status);return;}const B*s=raw+f*stride;B*d=spliced+f*stride;I k=0;for(I j=0;j<n;j++){if(!s[j]||s[j]>=128){bad(status);return;}if(s[j]=='?'&&j+2<n&&s[j+1]=='?'){int v=s[j+2];if(v=='='||v=='/'||v=='\''||v=='('||v==')'||v=='!'||v=='<'||v=='>'||v=='-'){bad(status);return;}}if(splice(s,j,n)){j+=s[j+1]=='\r'?2:1;continue;}d[k++]=s[j];}nl[f]=k;normalize(stride,d,k,normal+f*stride,status);}
static I nlen(const B*s){I n=0;while(n<BK_NAME&&s[n])n++;return n;}
static int matchname(const B*a,I an,const B*b,I bn){if(an!=bn)return 0;for(I i=0;i<an;i++)if(a[i]!=b[i])return 0;return 1;}
static I include_id(I files,const B*names,I current,const B*s,I p,I e){p=skip(s,p,e);if(p==e||(s[p]!='"'&&s[p]!='<'))return -1;int quote=s[p]=='"';int close=quote?'"':'>';I a=++p;while(p<e&&s[p]!=close)p++;I n=p-a;if(n<1||n>=BK_NAME||p==e||skip(s,p+1,e)!=e)return -1;
 /* Quoted relative lookup precedes catalog-root lookup. Caller supplies canonical logical names. */
 const B*parent=names+current*BK_NAME;I plen=nlen(parent),dir=0;for(I j=0;j<plen;j++)if(parent[j]=='/')dir=j+1;
 if(quote&&dir){for(I i=1;i<files;i++){const B*t=names+i*BK_NAME;I z=nlen(t);if(z==dir+n&&matchname(t,dir,parent,dir)&&matchname(t+dir,n,s+a,n))return i;}}
 for(I i=1;i<files;i++){const B*t=names+i*BK_NAME;if(matchname(t,nlen(t),s+a,n))return i;}return -1;}
void ncc_bk_flatten(I files,I stride,I capacity,int win,const B*normal,const I*nl,const B*names,B*flat,I*rows,U*status,B*scratch){if(lane_id()||*status)return;for(I j=0;j<capacity;j++){flat[j]=0;for(int k=0;k<ROW;k++)rows[j*ROW+k]=0;}PW*w=(PW*)scratch;PPState st={.active=1};I ids[BK_DEPTH],pos[BK_DEPTH];int floor[BK_DEPTH];ids[0]=0;pos[0]=0;floor[0]=0;int level=0;I used=0;
 for(;;){I id=ids[level],p=pos[level],end=nl[id];if(p==end){if(st.depth!=floor[level]){bad(status);return;}if(!level)break;level--;continue;}const B*s=normal+id*stride;I e=p;while(e<end&&s[e]!='\n')e++;pos[level]=e+(e<end);I size=e-p;if(size+1>capacity-used){bad(status);return;}I at=used;for(I j=0;j<size;j++)flat[used++]=s[p+j];flat[used++]='\n';I*r=rows+at*ROW;directive(flat,at,used,r);int rc=activation(&st,w,flat,capacity,rows,at,win,floor[level]);if(!rc){bad(status);return;}if(rc==2){I next=include_id(files,names,id,flat,r[5],r[6]);if(next<1||level+1>=BK_DEPTH){bad(status);return;}level++;ids[level]=next;pos[level]=0;floor[level]=st.depth;}}
}
