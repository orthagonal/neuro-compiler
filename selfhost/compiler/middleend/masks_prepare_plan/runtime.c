#include "plan.h"
#include "compiler/middleend/static/static.h"
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef E2I I;typedef unsigned U;
/* Private plan construction stages, in dependency order. */
#include "runtime_stages/diagnostics.inc"
#include "runtime_stages/device_helpers.inc"
#include "runtime_stages/plan_construction.inc"
#include "runtime_stages/compilation_release.inc"
#include "runtime_stages/frontend_plan.inc"
