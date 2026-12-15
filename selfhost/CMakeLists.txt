cmake_minimum_required(VERSION 3.16)
project(NeuroCompilerE17az LANGUAGES C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
option(NCC_QUALIFICATION_DRIVER "Build explicit CUDA API test-double entry point" OFF)
add_library(ncc_front OBJECT "${ROOT}/compiler/frontend/native_e5b/pipeline_e5b.c")
set_property(TARGET ncc_front PROPERTY POSITION_INDEPENDENT_CODE ON)
foreach(fn release run machine_release machine_run symbols_release symbols_run object_release object_run plan_release plan_run compile_release)
  target_compile_definitions(ncc_front PRIVATE "e2_${fn}=e16_front_old_${fn}")
endforeach()
target_compile_definitions(ncc_front PRIVATE NCC_E17AZ_FRONTEND)
include_directories("${ROOT}" "${ROOT}/legacy/e17_history")
set(RUNTIME_SOURCES
  "${ROOT}/compiler/middleend/native_e6/runtime.c"
  "${ROOT}/compiler/optimizer/native_e7/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bn/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bp/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bq/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17br/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bs/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bt/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bw/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bu/runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bu/fuse_runtime.c"
  "${ROOT}/compiler/optimizer/native_e17bv/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bo/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bo/global_runtime.c"
  "${ROOT}/compiler/optimizer/native_e8/runtime.c"
  "${ROOT}/compiler/optimizer/native_e9/runtime.c"
  "${ROOT}/compiler/middleend/native_e10/schedule.c"
  "${ROOT}/compiler/middleend/native_e10/bridge_runtime.c"
  "${ROOT}/compiler/middleend/native_e10/splice_runtime.c"
  "${ROOT}/compiler/middleend/native_e10/whole.c"
  "${ROOT}/compiler/middleend/native_e11/runtime.c"
  "${ROOT}/compiler/middleend/native_e12/runtime.c"
  "${ROOT}/compiler/middleend/native_e12/tiles.c"
  "${ROOT}/compiler/middleend/native_e13/runtime.c"
  "${ROOT}/compiler/middleend/native_e14/runtime.c"
  "${ROOT}/compiler/middleend/native_e15/runtime.c"
  "${ROOT}/compiler/middleend/native_e15/pipeline_e15.c"
  "${ROOT}/compiler/middleend/native_e16/runtime.c"
  "${ROOT}/compiler/middleend/native_e16/integrated.c"
  "${ROOT}/compiler/middleend/native_e17/runtime.c"
  "${ROOT}/compiler/middleend/native_e17b/runtime.c"
  "${ROOT}/compiler/middleend/native_e17c/runtime.c"
  "${ROOT}/compiler/middleend/native_e17d/runtime.c"
  "${ROOT}/compiler/middleend/native_e17d/source.c"
  "${ROOT}/compiler/middleend/native_e17d/source_e15.c"
  "${ROOT}/compiler/middleend/native_e17e/runtime.c"
  "${ROOT}/compiler/middleend/native_e17r/runtime.c"
  "${ROOT}/compiler/middleend/native_e17t/runtime.c"
  "${ROOT}/compiler/middleend/native_e17v/runtime.c"
  "${ROOT}/compiler/middleend/native_e17v/source.c"
  "${ROOT}/compiler/middleend/native_e17w/runtime.c"
  "${ROOT}/compiler/middleend/native_e17x/runtime.c"
  "${ROOT}/compiler/middleend/native_e17y/runtime.c"
  "${ROOT}/compiler/middleend/native_e17z/runtime.c"
  "${ROOT}/compiler/middleend/native_e17aa/runtime.c"
  "${ROOT}/compiler/middleend/native_e17ab/runtime.c"
  "${ROOT}/compiler/middleend/native_e17ac/runtime.c"
  "${ROOT}/compiler/middleend/native_e17ad/runtime.c"
  "${ROOT}/compiler/middleend/native_e17ad/source.c"
  "${ROOT}/compiler/middleend/native_e17ai/runtime.c"
  "${ROOT}/compiler/middleend/native_e17aj/source_e15.c"
  "${ROOT}/compiler/middleend/native_e17ap/arena.c"
  "${ROOT}/compiler/middleend/native_e17aq/packet.c"
  "${ROOT}/compiler/middleend/native_e17ar/adapters.c"
  "${ROOT}/compiler/middleend/native_e17ar/prepare.c"
  "${ROOT}/compiler/middleend/native_e17as/runtime.c"
  "${ROOT}/compiler/middleend/native_e17au/resident.c"
  "${ROOT}/compiler/middleend/native_e17au/source.c"
  "${ROOT}/compiler/middleend/native_e17av/batch.c"
  "${ROOT}/compiler/cli/native_e17aw/backend.c"
  "${ROOT}/compiler/backend/x86_64/native_e17ax/runtime.c"
  "${ROOT}/compiler/backend/x86_64/native_e17ax/abi_runtime.c"
  "${ROOT}/compiler/middleend/native_e17ay/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bb/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bc/runtime.c"
  "${ROOT}/compiler/middleend/native_e17bd/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/native_e17bg/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/native_e17bh/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/native_e17bi/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/native_e17bk/runtime.c"
  "${ROOT}/compiler/backend/coff_pe/native_e17bk/pe_runtime.c"
)
# Object library + static runtime avoid a platform-specific DLL export list.
add_library(ncc_runtime STATIC $<TARGET_OBJECTS:ncc_front> ${RUNTIME_SOURCES})
target_link_libraries(ncc_runtime PUBLIC ${CMAKE_DL_LIBS})
set_property(TARGET ncc_runtime PROPERTY POSITION_INDEPENDENT_CODE ON)
add_executable(neurocc "${ROOT}/compiler/cli/native_e17aw/preview.c" "${ROOT}/compiler/middleend/native_e17al/sha256.c")
target_link_libraries(neurocc PRIVATE ncc_runtime)
# A separate executable is explicitly labelled test-only; the production CLI
# never accepts an injected driver override.
if(NCC_QUALIFICATION_DRIVER)
  add_executable(neurocc-qualification "${ROOT}/compiler/cli/native_e17aw/preview.c" "${ROOT}/compiler/middleend/native_e17al/sha256.c")
  target_compile_definitions(neurocc-qualification PRIVATE NCC_E17AT_TEST_DRIVER)
  target_link_libraries(neurocc-qualification PRIVATE ncc_runtime)
endif()

add_executable(neurocc-verify-extensions "${ROOT}/compiler/cli/native_e17az/verify_extensions.c" "${ROOT}/compiler/middleend/native_e17al/sha256.c")

# Recovered original hosted C17 NeuroLinker, separate CPU-hosted stage.
add_executable(neurold-pe "${ROOT}/compiler/backend/coff_pe/native_e17ba/linker/standalone/pe_link.c" "${ROOT}/compiler/backend/coff_pe/native_e17ba/linker/c17/core.c" "${ROOT}/compiler/backend/coff_pe/native_e17ba/linker/c17/inference.c" "${ROOT}/compiler/backend/coff_pe/native_e17ba/linker/c17/partition.c")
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
  add_executable(ncc_k5_queue_check "${ROOT}/runtime/gpu/native_k5_recovery/queue_check.c")
  target_link_libraries(ncc_k5_queue_check PRIVATE ncc_runtime)
endif()
# K5_DEVICE_QUEUE_END
