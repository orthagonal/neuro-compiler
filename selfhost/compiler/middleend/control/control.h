#ifndef NCC_E17AC_CONTROL_H
#define NCC_E17AC_CONTROL_H
#include "compiler/middleend/seed_size_step/analysis.h"
#include "compiler/middleend/readonly_switches_control/control.h"
/* Complete native metadata connection, before event emission. The caller owns
 * the input analysis and structure. All exposed fields are device buffers. */
typedef struct {E2Result storage;E17ZAssertions assertions;E17AASwitch switches;E17AAReadonly readonly;E2I *enter,*leave,*terminates,*noreturn_calls;int completed;} E17ACControl;
int e17ac_control(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,const E17ABAnalysis*,E2I,const E2I*,const unsigned char*,E17ACControl*);
int e17ac_release(const E2Runtime*,E17ACControl*);
#endif
