#ifndef __UTIL_BLI_JITTER_H__
#define __UTIL_BLI_JITTER_H__ 

/** \file BLI_jitter.h
 *  \ingroup bli
 */

CCL_NAMESPACE_BEGIN

void BLI_jitter_init(float (*jitarr)[2], int num);
void BLI_jitterate1(float (*jit1)[2], float (*jit2)[2], int num, float radius1);
void BLI_jitterate2(float (*jit1)[2], float (*jit2)[2], int num, float radius2);


CCL_NAMESPACE_END

#endif

