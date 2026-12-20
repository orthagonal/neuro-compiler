file(REMOVE_RECURSE
  "CMakeFiles/ncc_native_ptx_batch"
  "native_batch/address.cu"
  "native_batch/address.ptx"
  "native_batch/address_host.cu"
  "native_batch/address_ptx.h"
  "native_batch/b15b.cu"
  "native_batch/b15b.ptx"
  "native_batch/b15b_ptx.h"
  "native_batch/branch_host.cu"
  "native_batch/device_batch.cu"
  "native_batch/device_batch.ptx"
  "native_batch/g15.cu"
  "native_batch/g15.ptx"
  "native_batch/g15_ptx.h"
  "native_batch/inventory.json"
  "native_batch/model_host.cuh"
  "native_batch/native_batch_ptx.h"
  "native_batch/native_launch_wrappers.cuh"
  "native_batch/neural_wrappers.cuh"
  "native_batch/packed.cu"
  "native_batch/packed.ptx"
  "native_batch/packed_ptx.h"
  "native_batch/r20_host.cu"
  "native_batch/r9_host.cu"
)

# Per-language clean rules from dependency scanning.
foreach(lang )
  include(CMakeFiles/ncc_native_ptx_batch.dir/cmake_clean_${lang}.cmake OPTIONAL)
endforeach()
