#include "ssa.h"
#include <stdio.h>
int main(int argc,char **argv){if(argc!=3)return 1;remove(argv[2]);Plan p;SSA s;if(!b3_plan_read(argv[1],&p))return 2;int ok=b3_ssa(&p,&s);if(ok)ok=b3_write(argv[2],&s);b3_free(&s);b3_plan_free(&p);return ok?0:3;}
