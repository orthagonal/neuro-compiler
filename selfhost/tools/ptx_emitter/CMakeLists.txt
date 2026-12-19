cmake_minimum_required(VERSION 3.16)
project(neurocc_ptx_emitter C)
set(CMAKE_C_STANDARD 17)
set(V "${CMAKE_CURRENT_SOURCE_DIR}/vendor_v060")
set(T "${V}/ptx6/target")
add_executable(neurocc-ptx "${T}/emit.c" "${T}/b3/ast.c"
  "${T}/b3/semantic.c" "${T}/b3/ssa.c" "${T}/b3/alias.c" "${T}/b3/wire.c")
target_include_directories(neurocc-ptx PRIVATE "${T}")
if(MSVC)
  target_compile_definitions(neurocc-ptx PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_link_options(neurocc-ptx PRIVATE /STACK:16777216)
endif()
if(NOT WIN32)
  target_link_libraries(neurocc-ptx PRIVATE m)
endif()
# The offline source frontend uses fixed-width wire IDs on every platform.
option(NCC_PTX_REFERENCE_FRONTEND "Build the offline PTX source frontend" ON)
if(NCC_PTX_REFERENCE_FRONTEND)
  add_executable(neurocc-ptx-front
    "${V}/tensor.c" "${V}/frontend.c" "${V}/trace.c" "${V}/beam_native.c"
    "${V}/cst_check.c" "${V}/lexer_native.c" "${V}/prepare_native.c"
    "${V}/scope_native.c" "${V}/lower_native.c" "${V}/pack_native.c"
    "${V}/native_front.c" "${CMAKE_CURRENT_SOURCE_DIR}/reference_accel.c")
  target_compile_definitions(neurocc-ptx-front PRIVATE NCC_NO_AVX2)
  target_include_directories(neurocc-ptx-front PRIVATE "${V}")
  if(MSVC)
    target_compile_definitions(neurocc-ptx-front PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_options(neurocc-ptx-front PRIVATE /STACK:16777216)
  else()
    target_link_libraries(neurocc-ptx-front PRIVATE m)
  endif()
endif()
