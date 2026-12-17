#include <stdio.h>
#define GFN static
#include "body.h"
#include "pack.h"
#include "parallel.h"
int main(void){printf("rows=%d blocks=%d edges=%d phi/reduction=%d events=%d plan_bytes=%zu scratch_bytes=%zu total_bytes=%zu\n",R20G_N,R20G_K,R20G_G,R20G_P,R20G_E,sizeof(R20GPlan),sizeof(GParallel),2*sizeof(R20GPlan)+sizeof(GParallel));return 0;}
