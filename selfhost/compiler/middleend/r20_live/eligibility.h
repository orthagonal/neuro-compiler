#ifndef R20_INLINE_ELIGIBILITY_H
#define R20_INLINE_ELIGIBILITY_H
#include "inline.h"
/* Borrowed GPU tensors from the SAME E17AU source transaction. This is not
 * an arbitrary user-supplied certificate. Only the native source adapter
 * constructs the view in production. The source owns all borrowed storage. */
typedef struct {
 E2I N;
 const E2I *ast_count,*nodes,*decl,*sig,*types,*parameter_order,*parameter_ptr;
 const E2I *info,*expr,*reference,*origins,*fn_bind,*plan_counts;
 const unsigned *plan_status,*signature_status;
} R20ISemantic;
enum { R20I_INELIGIBLE=0,R20I_ELIGIBLE=1,R20I_INVALID_UNIT=2,
 R20I_INVALID_SITE=3,R20I_LINKAGE=4,R20I_SIGNATURE=5,R20I_CALL_BINDING=6,
 R20I_ARGUMENT=7,R20I_NO_RECIPE=8 };
/* Internal launch boundary. All view/proposal payload addresses are device
 * pointers. The production caller should use r20i_run_source instead. */
int r20i_run_checked(const E2Runtime*,const E2SSA*,const R20ISemantic*,const E2I*,R20IResult*);
#endif
