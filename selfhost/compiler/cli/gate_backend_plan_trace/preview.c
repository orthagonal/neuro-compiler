/* Neuro-Compiler CLI composition. Keep private functions local to this translation unit.
 * The ordinary command is parsed by compile_object in production_driver/cli.inc.
 * See CLI_MAP.md for the order of initialization and cleanup. */
#include "compiler/middleend/masks_prepare_plan/plan.h"
#include "compiler/middleend/blocks_emit_masks/asset_layout.h"
#include "compiler/middleend/integrated_pipeline/runtime.h"
#include "compiler/middleend/sha256/sha256.h"
#include "backend.h"
#include "compiler/middleend/source_e15/source_e15.h"
#include "frozen.h"
#include "compiler/optimizer/module_bindings/scalar/module.h"
#include "compiler/optimizer/module_bindings/cfg/module.h"
#include "compiler/optimizer/module_bindings/backend/module.h"
#include "compiler/optimizer/module_bindings/regalloc/module.h"
#include "compiler/backend/coff_pe/placement_pe_core_inference/runtime.h"
#include "compiler/backend/coff_pe/placement_pe_core_inference/frozen.h"
#include "compiler/middleend/core_2/frozen.h"
#include "compiler/middleend/core_3/frozen.h"
#include "compiler/backend/coff_pe/pe/runtime.h"
#include "compiler/backend/coff_pe/pe/frozen.h"
#include "compiler/backend/coff_pe/elf/runtime.h"
#include "compiler/backend/coff_pe/elf/frozen.h"
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/runtime.h"
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/frozen.h"
#include "compiler/backend/coff_pe/archive_elf_pe_runtime/frozen.h"
#include "compiler/cli/extension_manifest_verify_extensions/extension_manifest.h"
#include "compiler/middleend/core_4/runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <io.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#include <dirent.h>
#endif
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
#include "driver_state.inc"
#include "asset_loader.inc"
#include "input_catalog.inc"
#include "session_cleanup.inc"
#include "diagnostics.inc"
int e17ca_lower_source(const E2Runtime*,const E17AUSource*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,const E17AWJob*,E2Compilation*,const LiveSchedulingAssets*);
#include "plan_trace.h"
#include "compiler/cli/production_driver/driver.inc"
#include "compile_job.inc"
#include "persistent_jobs.inc"
#include "plan_qualification.inc"
/* NCC_PRODUCTION_AUTO_V2 */
#include "compiler/cli/production_driver/cli.inc"
#include "command_line.inc"
