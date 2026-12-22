cmake_minimum_required(VERSION 3.16)
project(NeuroCompilerE17az LANGUAGES C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
option(NCC_QUALIFICATION_DRIVER "Build explicit CUDA API test-double entry point" OFF)
add_library(ncc_front OBJECT "${ROOT}/compiler/frontend/semantic_frontend/pipeline_e5b.c")
set_property(TARGET ncc_front PROPERTY POSITION_INDEPENDENT_CODE ON)
foreach(fn release run machine_release machine_run symbols_release symbols_run object_release object_run plan_release plan_run compile_release)
  target_compile_definitions(ncc_front PRIVATE "e2_${fn}=e16_front_old_${fn}")
endforeach()
target_compile_definitions(ncc_front PRIVATE NCC_E17AZ_FRONTEND)
include_directories("${ROOT}" "${ROOT}/legacy/e17_history")
set(RUNTIME_SOURCES
  "${ROOT}/compiler/middleend/ssa_mir/runtime.c"
  "${ROOT}/compiler/optimizer/epilogue_moves_spills/runtime.c"
  "${ROOT}/compiler/middleend/core_4/runtime.c"
  "${ROOT}/compiler/middleend/graph_bdd/runtime.c"
  "${ROOT}/compiler/optimizer/isel_ids_templates/runtime.c"
  "${ROOT}/compiler/optimizer/fold_caller_frames/runtime.c"
  "${ROOT}/compiler/optimizer/bank_first_kinds/runtime.c"
  "${ROOT}/compiler/middleend/memory_cfg_placement_alternative/runtime.c"
  "${ROOT}/compiler/optimizer/loop_fixed_fuse_runtime/runtime.c"
  "${ROOT}/compiler/optimizer/loop_fixed_fuse_runtime/fuse_runtime.c"
  "${ROOT}/compiler/optimizer/regions_layout_dispatch/runtime.c"
  "${ROOT}/compiler/middleend/copies_global_phi/runtime.c"
  "${ROOT}/compiler/middleend/copies_global_phi/global_runtime.c"
  "${ROOT}/compiler/optimizer/register_allocation/runtime.c"
  "${ROOT}/compiler/optimizer/graph_roots/runtime.c"
  "${ROOT}/compiler/middleend/scheduling_splice/schedule.c"
  "${ROOT}/compiler/middleend/scheduling_splice/bridge_runtime.c"
  "${ROOT}/compiler/middleend/scheduling_splice/splice_runtime.c"
  "${ROOT}/compiler/middleend/scheduling_splice/whole.c"
  "${ROOT}/compiler/middleend/regions/runtime.c"
  "${ROOT}/compiler/middleend/inlining_tiles/runtime.c"
  "${ROOT}/compiler/middleend/inlining_tiles/tiles.c"
  "${ROOT}/compiler/middleend/banks_transactions/runtime.c"
  "${ROOT}/compiler/middleend/control_flow/runtime.c"
  "${ROOT}/compiler/middleend/adapters_r9/runtime.c"
  "${ROOT}/compiler/middleend/adapters_r9/pipeline_e15.c"
  "${ROOT}/compiler/middleend/integrated_pipeline/runtime.c"
  "${ROOT}/compiler/middleend/integrated_pipeline/integrated.c"
  "${ROOT}/compiler/middleend/core/runtime.c"
  "${ROOT}/compiler/middleend/layout_signatures/runtime.c"
  "${ROOT}/compiler/middleend/expressions_plan_emit_plan_masks/runtime.c"
  "${ROOT}/compiler/middleend/blocks_emit_masks/runtime.c"
  "${ROOT}/compiler/middleend/blocks_emit_masks/source.c"
  "${ROOT}/compiler/middleend/blocks_emit_masks/source_e15.c"
  "${ROOT}/compiler/middleend/members_plan_emit_plan_masks/runtime.c"
  "${ROOT}/compiler/middleend/static_2/runtime.c"
  "${ROOT}/compiler/middleend/array/runtime.c"
  "${ROOT}/compiler/middleend/initializer_masks_combined/runtime.c"
  "${ROOT}/compiler/middleend/initializer_masks_combined/source.c"
  "${ROOT}/compiler/middleend/designator_fp/runtime.c"
  "${ROOT}/compiler/middleend/decimal_power_table/runtime.c"
  "${ROOT}/compiler/middleend/strings/runtime.c"
  "${ROOT}/compiler/middleend/constants_integer_fold/runtime.c"
  "${ROOT}/compiler/middleend/readonly_switches_control/runtime.c"
  "${ROOT}/compiler/middleend/seed_size_step/runtime.c"
  "${ROOT}/compiler/middleend/control/runtime.c"
  "${ROOT}/compiler/middleend/masks_prepare_plan/runtime.c"
  "${ROOT}/compiler/middleend/masks_prepare_plan/source.c"
  "${ROOT}/compiler/middleend/static/runtime.c"
  "${ROOT}/compiler/middleend/source_e15/source_e15.c"
  "${ROOT}/compiler/middleend/arena/arena.c"
  "${ROOT}/compiler/middleend/status_packet/packet.c"
  "${ROOT}/compiler/middleend/adapters_prepare/adapters.c"
  "${ROOT}/compiler/middleend/adapters_prepare/prepare.c"
  "${ROOT}/compiler/middleend/dependencies_ssa_packed_packed_bits/runtime.c"
  "${ROOT}/compiler/middleend/metadata_status_resident/resident.c"
  "${ROOT}/compiler/middleend/metadata_status_resident/source.c"
  "${ROOT}/compiler/middleend/batch/batch.c"
  "${ROOT}/compiler/cli/gate_backend_plan_trace/backend.c"
  "${ROOT}/compiler/backend/x86_64/abi_coff_unwind/runtime.c"
  "${ROOT}/compiler/backend/x86_64/abi_coff_unwind/abi_runtime.c"
  "${ROOT}/compiler/middleend/features_counts_length/runtime.c"
  "${ROOT}/compiler/middleend/core_2/runtime.c"
  "${ROOT}/compiler/middleend/defuse_bank_bank_transactions/runtime.c"
  "${ROOT}/compiler/middleend/core_3/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/pe/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/elf/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/preprocess_expand_expand_impl/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/archive_elf_pe_runtime/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/archive_elf_pe_runtime/pe_runtime.c"
)
# Object library + static runtime avoid a platform-specific DLL export list.
add_library(ncc_runtime STATIC $<TARGET_OBJECTS:ncc_front> ${RUNTIME_SOURCES})
target_link_libraries(ncc_runtime PUBLIC ${CMAKE_DL_LIBS})
set_property(TARGET ncc_runtime PROPERTY POSITION_INDEPENDENT_CODE ON)
add_executable(neurocc "${ROOT}/compiler/cli/gate_backend_plan_trace/preview.c" "${ROOT}/compiler/middleend/sha256/sha256.c")
target_link_libraries(neurocc PRIVATE ncc_runtime)
# A separate executable is explicitly labelled test-only; the production CLI
# never accepts an injected driver override.
if(NCC_QUALIFICATION_DRIVER)
  add_executable(neurocc-qualification "${ROOT}/compiler/cli/gate_backend_plan_trace/preview.c" "${ROOT}/compiler/middleend/sha256/sha256.c")
  target_compile_definitions(neurocc-qualification PRIVATE NCC_E17AT_TEST_DRIVER)
  target_link_libraries(neurocc-qualification PRIVATE ncc_runtime)
endif()

add_executable(neurocc-verify-extensions "${ROOT}/compiler/cli/extension_manifest_verify_extensions/verify_extensions.c" "${ROOT}/compiler/middleend/sha256/sha256.c")

# Recovered original hosted C17 NeuroLinker, separate CPU-hosted stage.
add_executable(neurold-pe "${ROOT}/compiler/backend/coff_pe/placement_pe_core_inference/linker/standalone/pe_link.c" "${ROOT}/compiler/backend/coff_pe/placement_pe_core_inference/linker/c17/core.c" "${ROOT}/compiler/backend/coff_pe/placement_pe_core_inference/linker/c17/inference.c" "${ROOT}/compiler/backend/coff_pe/placement_pe_core_inference/linker/c17/partition.c")
target_compile_definitions(neurold-pe PRIVATE NL_PE_NEURAL)
if(NOT WIN32)
 target_link_libraries(neurold-pe PRIVATE m)
endif()

# K5_DEVICE_QUEUE_BEGIN
option(NCC_K5_CUDA_GRAPH "Enable GPU-controlled K5 conditional graphs" OFF)
if(NCC_K5_CUDA_GRAPH)
  if(NOT EXISTS "${NCC_K5_CUDA_INCLUDE}/cuda.h" OR NOT EXISTS "${NCC_K5_CUDA_LIBRARY}")
    message(FATAL_ERROR "K5 device queue requires CUDA toolkit headers and driver import library")
  endif()
  target_include_directories(ncc_runtime PRIVATE "${NCC_K5_CUDA_INCLUDE}")
  target_compile_definitions(ncc_runtime PRIVATE NCC_K5_CUDA_GRAPH=1)
  target_link_libraries(ncc_runtime PUBLIC "${NCC_K5_CUDA_LIBRARY}")
  add_executable(ncc_k5_queue_check "${ROOT}/runtime/gpu/k5_queue_recovery/queue_check.c")
  target_link_libraries(ncc_k5_queue_check PRIVATE ncc_runtime)
endif()
# K5_DEVICE_QUEUE_END

# R20 candidate: same existing SSA locator/selector weights with native
# scalar inlining bindings. Normal Windows CLI uses it without an opt-in flag.
# Separate candidate tree only until end-to-end correctness and size/time pass.
option(NCC_R20_INLINE "Build R20 live SSA inlining candidate" ON)
option(NCC_R13_CFG_MATCHER "Compile the inactive R13 CFG/phi matcher probe" OFF)
if(NCC_R20_INLINE AND WIN32)
  enable_language(CXX CUDA)
  find_package(CUDAToolkit REQUIRED)
  add_subdirectory("${ROOT}/tools/ptx_emitter" "${CMAKE_CURRENT_BINARY_DIR}/ptx_emitter")
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(UNIFIED_SSA_RULE_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/unified_ssa_rules.h")
  set(UNIFIED_ISEL_RULE_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/unified_isel_rules.h")
  set(R13_NATIVE_SCALAR_CANDIDATES "${CMAKE_CURRENT_BINARY_DIR}/generated/r13_native_scalar_candidates.json")
  set(R13_NATIVE_CFG_CANDIDATES "${CMAKE_CURRENT_BINARY_DIR}/generated/r13_cfg_native_candidates.json")
  set(R13_NATIVE_QUALIFICATION "${ROOT}/../optimization_training/ssa_unified/r13_native_scalar_qualification.json")
  add_custom_command(OUTPUT "${R13_NATIVE_SCALAR_CANDIDATES}"
    COMMAND "${Python3_EXECUTABLE}" "${ROOT}/../optimization_training/ssa_unified/convert_r13_scalar_native.py"
      --bank "${ROOT}/../optimization_training/ssa_unified/r13_rewrite_ir.json"
      --out "${R13_NATIVE_SCALAR_CANDIDATES}"
      --activate-qualified --qualification "${R13_NATIVE_QUALIFICATION}"
    DEPENDS "${ROOT}/../optimization_training/ssa_unified/convert_r13_scalar_native.py"
      "${ROOT}/../optimization_training/ssa_unified/r13_rewrite_ir.json"
      "${ROOT}/../optimization_training/ssa_unified/r13_native_scalar_qualification.json"
    VERBATIM)
  add_custom_command(OUTPUT "${R13_NATIVE_CFG_CANDIDATES}"
    COMMAND "${Python3_EXECUTABLE}" "${ROOT}/../optimization_training/ssa_unified/convert_r13_cfg_native.py"
      --bank "${ROOT}/../optimization_training/ssa_unified/r13_rewrite_ir.json"
      --out "${R13_NATIVE_CFG_CANDIDATES}"
    DEPENDS "${ROOT}/../optimization_training/ssa_unified/convert_r13_cfg_native.py"
      "${ROOT}/../optimization_training/ssa_unified/r13_rewrite_ir.json"
    VERBATIM)
  add_custom_command(OUTPUT "${UNIFIED_SSA_RULE_HEADER}"
    COMMAND "${Python3_EXECUTABLE}" "${ROOT}/tools/ptx_emitter/generate_unified_ssa_rules.py"
      --root "${ROOT}/.." --output "${UNIFIED_SSA_RULE_HEADER}"
      --r13-candidates "${R13_NATIVE_SCALAR_CANDIDATES}"
      --r13-cfg-candidates "${R13_NATIVE_CFG_CANDIDATES}"
    DEPENDS "${ROOT}/tools/ptx_emitter/generate_unified_ssa_rules.py"
      "${R13_NATIVE_SCALAR_CANDIDATES}"
      "${R13_NATIVE_CFG_CANDIDATES}"
      "${ROOT}/../optimization_training/ssa_unified/deterministic_selector.py"
      "${ROOT}/../optimization_training/ssa_unified/common_packet.py"
      "${ROOT}/../optimization_training/ssa_unified/transformation_table.json"
    VERBATIM)
  add_custom_command(OUTPUT "${UNIFIED_ISEL_RULE_HEADER}"
    COMMAND "${Python3_EXECUTABLE}" "${ROOT}/tools/ptx_emitter/generate_unified_isel_rules.py"
      --root "${ROOT}/.." --output "${UNIFIED_ISEL_RULE_HEADER}"
    DEPENDS "${ROOT}/tools/ptx_emitter/generate_unified_isel_rules.py"
      "${ROOT}/../optimization_training/isel_unified/train_bank.py"
      "${ROOT}/../optimization_training/isel_unified/experimental_bank/locator.pt"
      "${ROOT}/../optimization_training/isel_unified/experimental_bank/selector_tensors.npz"
      "${ROOT}/../optimization_training/isel_unified/experimental_bank/transformation_lookup.json"
    VERBATIM)
  target_sources(ncc_runtime PRIVATE "${UNIFIED_SSA_RULE_HEADER}" "${UNIFIED_ISEL_RULE_HEADER}"
    "${ROOT}/compiler/middleend/adapters_r9/unified_scalar_bank.cu"
    "${ROOT}/compiler/optimizer/isel_ids_templates/unified_isel_bank.cu")
  target_include_directories(ncc_runtime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  set(COMPACT_DIR "${ROOT}/compiler/optimizer/isel_ids_templates/ptx")
  set(PTX_TOOLS "${ROOT}/tools/ptx_emitter")
  set(COMPACT_PTX "${CMAKE_CURRENT_BINARY_DIR}/generated/compact.ptx")
  set(COMPACT_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/compact_ptx.h")
  file(GLOB_RECURSE PTX_FRONT_SOURCES CONFIGURE_DEPENDS "${PTX_TOOLS}/vendor_v060/*.c" "${PTX_TOOLS}/vendor_v060/*.h")
  add_custom_command(OUTPUT "${COMPACT_HEADER}" "${COMPACT_PTX}"
    COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/compile_ptx.py" "${COMPACT_DIR}/compact.cu"
      --frontend $<TARGET_FILE:neurocc-ptx-front> --emitter $<TARGET_FILE:neurocc-ptx> --output "${COMPACT_PTX}"
    COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/embed_ptx.py" "${COMPACT_PTX}" "${COMPACT_HEADER}"
    DEPENDS neurocc-ptx neurocc-ptx-front "${COMPACT_DIR}/compact.cu"
      "${PTX_TOOLS}/compile_ptx.py" "${PTX_TOOLS}/normalize_cuda.py" "${PTX_TOOLS}/embed_ptx.py"
      "${PTX_TOOLS}/vendor_v060/assets/weights.bin" "${PTX_TOOLS}/vendor_v060/assets/grammar.bin" ${PTX_FRONT_SOURCES}
    VERBATIM)
  target_include_directories(ncc_runtime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_sources(ncc_runtime PRIVATE "${COMPACT_HEADER}" "${COMPACT_DIR}/compact_driver.c"
    "${ROOT}/compiler/middleend/r20_live/source.c")
  option(NCC_NATIVE_PTX_BATCH "Emit selected device kernels with NeuroCompiler" ON)
  if(NCC_NATIVE_PTX_BATCH)
    set(BATCH_DIR "${CMAKE_CURRENT_BINARY_DIR}/native_batch")
    set(BATCH_SOURCE "${BATCH_DIR}/device_batch.cu")
    set(BATCH_PTX "${BATCH_DIR}/device_batch.ptx")
    set(BATCH_HEADER "${BATCH_DIR}/native_batch_ptx.h")
    set(BATCH_HOSTS "${BATCH_DIR}/r9_host.cu" "${BATCH_DIR}/r20_host.cu"
      "${BATCH_DIR}/branch_host.cu" "${BATCH_DIR}/address_host.cu")
    set(BATCH_INPUTS "${ROOT}/compiler/middleend/adapters_r9/r9_allocate.cu"
      "${ROOT}/compiler/middleend/r20_live/stage.cu"
      "${ROOT}/compiler/middleend/r20_live/model.cuh"
      "${ROOT}/compiler/middleend/r20_live/recovery7_pack.h"
      "${ROOT}/compiler/middleend/r20_live/region_core.h"
      "${ROOT}/compiler/middleend/r20_live/kernels.h"
      "${ROOT}/compiler/middleend/r20_live/stable.h"
      "${ROOT}/b3/ops.h"
      "${ROOT}/compiler/optimizer/g4b15_branch/branch_core.h"
      "${ROOT}/compiler/optimizer/g4b15_branch/branch.cu"
      "${ROOT}/compiler/optimizer/address_weights/g4b16c_core.cu")
    add_custom_command(OUTPUT ${BATCH_HOSTS} "${BATCH_SOURCE}" "${BATCH_PTX}"
      "${BATCH_HEADER}" "${BATCH_DIR}/native_launch_wrappers.cuh" "${BATCH_DIR}/model_host.cuh" "${BATCH_DIR}/inventory.json"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/extract_device_batch.py"
        --root "${ROOT}" --out "${BATCH_DIR}"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/compile_ptx.py" "${BATCH_SOURCE}"
        --frontend $<TARGET_FILE:neurocc-ptx-front> --emitter $<TARGET_FILE:neurocc-ptx> --output "${BATCH_PTX}"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/embed_batch_ptx.py"
        --source "${BATCH_SOURCE}" --ptx "${BATCH_PTX}" --output "${BATCH_HEADER}"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/test_launch_abi.py"
        --source "${BATCH_SOURCE}" --wrappers "${BATCH_DIR}/native_launch_wrappers.cuh" --ptx "${BATCH_PTX}"
      DEPENDS neurocc-ptx neurocc-ptx-front ${BATCH_INPUTS} ${PTX_FRONT_SOURCES}
        "${PTX_TOOLS}/vendor_v060/assets/weights.bin" "${PTX_TOOLS}/vendor_v060/assets/grammar.bin"
        "${PTX_TOOLS}/extract_device_batch.py" "${PTX_TOOLS}/compile_ptx.py"
        "${PTX_TOOLS}/normalize_cuda.py" "${PTX_TOOLS}/embed_batch_ptx.py"
        "${PTX_TOOLS}/test_launch_abi.py"
      VERBATIM)
    # Generate the remaining frozen neural and R20 feature kernels as separate
    # modules. Separate modules keep the original 49-kernel batch unchanged.
    set(NEURAL_SOURCES "${BATCH_DIR}/g15.cu" "${BATCH_DIR}/b15b.cu" "${BATCH_DIR}/address.cu")
    set(NEURAL_INPUTS
      "${ROOT}/compiler/optimizer/g4b15_branch/shared_core.cuh"
      "${ROOT}/compiler/optimizer/g4b15_branch/shared_weights.h"
      "${ROOT}/compiler/optimizer/g4b15_branch/weights.h"
      "${ROOT}/compiler/optimizer/address_weights/g4b16c_weights.h"
      "${ROOT}/compiler/middleend/r20_live/feature.h")
    add_custom_command(OUTPUT ${NEURAL_SOURCES} "${BATCH_DIR}/neural_wrappers.cuh"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/extract_neural_batch.py"
        --root "${ROOT}" --out "${BATCH_DIR}"
      DEPENDS ${BATCH_INPUTS} ${NEURAL_INPUTS}
        "${PTX_TOOLS}/extract_neural_batch.py" "${PTX_TOOLS}/extract_neural_probe.py"
        "${PTX_TOOLS}/extract_g15_probe.py" "${PTX_TOOLS}/extract_g15_cert_probe.py"
        "${PTX_TOOLS}/extract_address_probe.py"
      VERBATIM)
    add_custom_command(OUTPUT "${BATCH_DIR}/packed.cu"
      COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/extract_packed_features.py"
        --root "${ROOT}" --output "${BATCH_DIR}/packed.cu"
      DEPENDS "${ROOT}/compiler/middleend/r20_live/feature.h" "${ROOT}/b3/ops.h"
        "${PTX_TOOLS}/extract_packed_features.py" "${PTX_TOOLS}/packed_features_native.cu.in"
      VERBATIM)
    set(EXTRA_HEADERS)
    foreach(module g15 b15b address packed)
      set(module_source "${BATCH_DIR}/${module}.cu")
      set(module_ptx "${BATCH_DIR}/${module}.ptx")
      set(module_header "${BATCH_DIR}/${module}_ptx.h")
      set(module_finalize)
      set(module_finalize_deps)
      if(module STREQUAL "packed")
        set(module_finalize COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/finalize_packed_ptx.py"
          --root "${ROOT}" --ptx "${module_ptx}")
        set(module_finalize_deps "${PTX_TOOLS}/finalize_packed_ptx.py"
          "${PTX_TOOLS}/extract_packed_features.py" "${ROOT}/b3/ops.h"
          "${ROOT}/compiler/middleend/r20_live/feature.h")
      endif()
      add_custom_command(OUTPUT "${module_ptx}" "${module_header}"
        COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/compile_ptx.py" "${module_source}"
          --frontend $<TARGET_FILE:neurocc-ptx-front> --emitter $<TARGET_FILE:neurocc-ptx> --output "${module_ptx}"
        ${module_finalize}
        COMMAND "${Python3_EXECUTABLE}" "${PTX_TOOLS}/embed_batch_ptx.py"
          --source "${module_source}" --ptx "${module_ptx}" --output "${module_header}" --symbol "ncc_${module}_ptx"
        DEPENDS "${module_source}" neurocc-ptx neurocc-ptx-front ${PTX_FRONT_SOURCES}
          "${PTX_TOOLS}/compile_ptx.py" "${PTX_TOOLS}/normalize_cuda.py"
          "${PTX_TOOLS}/embed_batch_ptx.py" ${module_finalize_deps}
        VERBATIM)
      list(APPEND EXTRA_HEADERS "${module_header}")
    endforeach()
    add_custom_target(ncc_native_ptx_batch DEPENDS ${BATCH_HOSTS} "${BATCH_HEADER}"
      "${BATCH_DIR}/native_launch_wrappers.cuh" "${BATCH_DIR}/neural_wrappers.cuh" ${EXTRA_HEADERS})
    add_dependencies(ncc_runtime ncc_native_ptx_batch)
    target_include_directories(ncc_runtime PRIVATE "${BATCH_DIR}")
    set_source_files_properties("${BATCH_DIR}/r9_host.cu" PROPERTIES INCLUDE_DIRECTORIES "${ROOT}/compiler/middleend/adapters_r9")
    set_source_files_properties("${BATCH_DIR}/r20_host.cu" PROPERTIES INCLUDE_DIRECTORIES "${ROOT}/compiler/middleend/r20_live")
    set_source_files_properties("${BATCH_DIR}/branch_host.cu" PROPERTIES INCLUDE_DIRECTORIES "${ROOT}/compiler/optimizer/g4b15_branch")
    set_source_files_properties("${BATCH_DIR}/address_host.cu" PROPERTIES INCLUDE_DIRECTORIES "${ROOT}/compiler/optimizer/address_weights")
    target_sources(ncc_runtime PRIVATE ${BATCH_HOSTS} "${BATCH_HEADER}" ${EXTRA_HEADERS}
      "${ROOT}/runtime/gpu/native_ptx/launch.c")
  else()
    target_sources(ncc_runtime PRIVATE ${BATCH_INPUTS})
  endif()
  target_compile_definitions(ncc_runtime PRIVATE NCC_R20_INLINE=1)
  if(NCC_R13_CFG_MATCHER)
    target_compile_definitions(ncc_runtime PRIVATE NCC_ENABLE_R13_CFG_TABLE=1)
  endif()
  set_target_properties(ncc_runtime PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED ON)
  if(MSVC AND CMAKE_CUDA_COMPILER_ID STREQUAL "NVIDIA")
    target_compile_options(ncc_runtime PRIVATE $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/Zc:preprocessor>)
  endif()
  target_link_libraries(ncc_runtime PUBLIC CUDA::cudart CUDA::cublas CUDA::cuda_driver)
endif()
