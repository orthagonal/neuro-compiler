static int e6_run_internal(const E2Runtime *rt,const E2SSA*s,
    int passes,E2Result*r,const BackendOptimizationAssets*asset,int win64,const LiveSchedulingAssets*schedule,
    const ResidentTensorPacket*original,const RegionalCandidates*regional,
    InlineTileWorkspace*region_work){
