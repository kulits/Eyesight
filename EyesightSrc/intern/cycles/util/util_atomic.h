/*
 * Copyright 2014 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef __UTIL_ATOMIC_H__
#define __UTIL_ATOMIC_H__

#ifndef __KERNEL_GPU__

/* Using atomic ops header from Blender. */
#include "atomic_ops.h"

#define atomic_add_and_fetch_float(p, x) atomic_add_and_fetch_fl((p), (x))

#define atomic_fetch_and_inc_uint32(p) atomic_fetch_and_add_uint32((p), 1)
#define atomic_fetch_and_dec_uint32(p) atomic_fetch_and_add_uint32((p), -1)

//{{ robobeg: 2018-03-12
#define atomic_fetch_and_update_max_float(p, x)  atomic_fetch_and_update_max_fl((p), (x));
#define atomic_fetch_and_update_min_float(p, x)  atomic_fetch_and_update_min_fl((p), (x));
//}} robobeg: 2018-03-12

#define CCL_LOCAL_MEM_FENCE 0
#define ccl_barrier(flags) (void)0

#else  /* __KERNEL_GPU__ */

#ifdef __KERNEL_OPENCL__

/* Float atomics implementation credits:
 *   http://suhorukov.blogspot.in/2011/12/opencl-11-atomic-operations-on-floating.html
 */
ccl_device_inline float atomic_add_and_fetch_float(volatile ccl_global float *source,
                                        const float operand)
{
	union {
		unsigned int int_value;
		float float_value;
	} new_value;
	union {
		unsigned int int_value;
		float float_value;
	} prev_value;
	do {
		prev_value.float_value = *source;
		new_value.float_value = prev_value.float_value + operand;
	} while(atomic_cmpxchg((volatile ccl_global unsigned int *)source,
	                       prev_value.int_value,
	                       new_value.int_value) != prev_value.int_value);
	return new_value.float_value;
}

#define atomic_fetch_and_add_uint32(p, x) atomic_add((p), (x))
#define atomic_fetch_and_inc_uint32(p) atomic_inc((p))
#define atomic_fetch_and_dec_uint32(p) atomic_dec((p))

//{{ robobeg: 2018-03-12
ccl_device_inline float atomic_fetch_and_update_max_float(volatile ccl_global float *p, const float x)
{
    unsigned int uret = atomic_max((volatile ccl_global unsigned int*)(p), *(const unsigned int*)(&x)));
    return max( *(const float*)(&uret), x );
}

ccl_device_inline float atomic_fetch_and_update_min_float(volatile ccl_global float *p, const float x)
{
    unsigned int uret = atomic_min((volatile ccl_global unsigned int*)(p), *(const unsigned int*)(&x)));
    return min( *(const float*)(&uret), x );
}
//}} robobeg: 2018-03-12


#define CCL_LOCAL_MEM_FENCE CLK_LOCAL_MEM_FENCE
#define ccl_barrier(flags) barrier(flags)

#endif  /* __KERNEL_OPENCL__ */

#ifdef __KERNEL_CUDA__

#define atomic_add_and_fetch_float(p, x) (atomicAdd((float*)(p), (float)(x)) + (float)(x))

#define atomic_fetch_and_add_uint32(p, x) atomicAdd((unsigned int*)(p), (unsigned int)(x))
#define atomic_fetch_and_sub_uint32(p, x) atomicSub((unsigned int*)(p), (unsigned int)(x))
#define atomic_fetch_and_inc_uint32(p) atomic_fetch_and_add_uint32((p), 1)
#define atomic_fetch_and_dec_uint32(p) atomic_fetch_and_sub_uint32((p), 1)

//{{ robobeg: 2018-03-12
ccl_device_inline float atomic_fetch_and_update_max_float(float *p, const float x)
{
    unsigned int uret = atomicMax((unsigned int*)(p), *(const unsigned int*)(&x));
    return max( *(const float*)(&uret), x );
}

ccl_device_inline float atomic_fetch_and_update_min_float(float *p, const float x)
{
    unsigned int uret = atomicMin((unsigned int*)(p), *(const unsigned int*)(&x));
    return min( *(const float*)(&uret), x );
}
//}} robobeg: 2018-03-12


#define CCL_LOCAL_MEM_FENCE
#define ccl_barrier(flags) __syncthreads()

#endif  /* __KERNEL_CUDA__ */

#endif  /* __KERNEL_GPU__ */

#endif /* __UTIL_ATOMIC_H__ */
