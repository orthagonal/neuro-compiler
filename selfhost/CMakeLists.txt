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
  "${ROOT}/compiler/optimizer/address_weights/runtime.c"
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
if(NCC_R20_INLINE AND WIN32)
  enable_language(CXX CUDA)
  find_package(CUDAToolkit REQUIRED)
  target_sources(ncc_runtime PRIVATE "${ROOT}/compiler/middleend/r20_live/source.c" "${ROOT}/compiler/middleend/r20_live/stage.cu" "${ROOT}/compiler/optimizer/g4b15_branch/branch.cu" "${ROOT}/compiler/optimizer/epilogue_moves_spills/ep_pack.cu" "${ROOT}/compiler/middleend/adapters_r9/r9_allocate.cu" "${ROOT}/compiler/optimizer/isel_ids_templates/g3c_compact.cu" "${ROOT}/compiler/optimizer/address_weights/g4b16c_core.cu")
  target_compile_definitions(ncc_runtime PRIVATE NCC_R20_INLINE=1)
  set_target_properties(ncc_runtime PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED ON)
  if(MSVC AND CMAKE_CUDA_COMPILER_ID STREQUAL "NVIDIA")
    target_compile_options(ncc_runtime PRIVATE $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/Zc:preprocessor>)
  endif()
  target_link_libraries(ncc_runtime PUBLIC CUDA::cudart CUDA::cublas)
endif()
