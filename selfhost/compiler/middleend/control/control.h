#ifndef NCC_E17AC_CONTROL_H
#define NCC_E17AC_CONTROL_H
#include "compiler/middleend/seed_size_step/analysis.h"
#include "compiler/middleend/readonly_switches_control/control.h"
/* Complete native metadata connection, before event emission. The caller owns
 * the input analysis and structure. All exposed fields are device buffers. */
typedef struct {E2Result storage;StaticAssertionAnalysis assertions;SwitchAnalysis switches;ReadonlyAnalysis readonly;E2I *enter,*leave,*terminates,*noreturn_calls;int completed;} ControlStatementAnalysis;
int analyze_control_statements(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,const SemanticAnalysis*,E2I,const E2I*,const unsigned char*,ControlStatementAnalysis*);
int release_control_analysis(const E2Runtime*,ControlStatementAnalysis*);
#endif
