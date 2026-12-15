/* Frozen device.py order; declarative schedule contract for future native launcher.
 * Not executed by N9. No data-dependent decisions or cached answers. */
#ifndef NCC_R19_CANDIDATE_ORDER_H
#define NCC_R19_CANDIDATE_ORDER_H
struct r19_recipe {int id,legacy,reorder,affine,stage,route,partial;};
static const struct r19_recipe r19_recipes[14]={
 {0,1,0,-1,16,0,0},
 {1,0,0,-1,17,0,0},{2,0,0,0,17,0,0},{3,0,0,1,17,0,0},
 {4,0,1,-1,17,0,0},{5,0,1,0,17,0,0},{6,0,1,1,17,0,0},
 {7,0,2,-1,18,0,0},{8,0,2,0,18,0,0},{9,0,2,1,18,0,0},
 {10,0,0,-1,19,1,0},{11,0,0,1,19,1,0},{12,0,0,-1,19,0,1},{13,0,2,-1,19,1,1}
};
#endif
