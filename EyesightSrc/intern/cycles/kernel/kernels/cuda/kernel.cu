/*
 * Copyright 2011-2013 Blender Foundation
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

/* CUDA kernel entry points */

#ifdef __CUDA_ARCH__

//{{ robobeg: 2018-02-21
#if __CUDACC_VER_MAJOR__ == 9
#include <cooperative_groups.h>
using namespace cooperative_groups;
#endif
//}} robobeg: 2018-02-21


#include "kernel/kernel_compat_cuda.h"
#include "kernel_config.h"

#include "util/util_atomic.h"

#include "kernel/kernel_math.h"
#include "kernel/kernel_types.h"
#include "kernel/kernel_globals.h"
#include "kernel/kernels/cuda/kernel_cuda_image.h"
#include "kernel/kernel_film.h"
#include "kernel/kernel_path.h"
#include "kernel/kernel_path_branched.h"
#    include "kernel/kernel_bake.h"
#include "kernel/kernel_work_stealing.h"



//    int ws = num_samples * sw;
//   int swh = ws * sh;
//    int i;
//    //atomiccnt += cntidx;
//    int x;
//    int y;
//    int s;
//    int* patomic = (int*) atomiccnt;
//
//    KernelGlobals kg;
//    while ((i = atomicInc(atomiccnt, 0xFFFFFFFFU)) < swh)
    //while ((i = atomicAggInc(patomic)) < swh)
//    {
//        y = i / ws;
//        s = i - y*ws;
//        x = s / num_samples;
//        s -= x*num_samples;
//
//        kernel_path_trace(&kg, buffer, rng_state, sample + s, sx + x, sy + y, offset, stride);
//    }
//}

////{{ robobeg: 2018-02-21
//#if __CUDACC_VER_MAJOR__ == 9
//ccl_device int atomicAggInc(uint *ctr) 
//{
//    auto g = coalesced_threads();
//    uint warp_res;
//    if(g.thread_rank() == 0)
//        warp_res = atomicAdd(ctr, g.size());
//    return g.shfl(warp_res, 0) + g.thread_rank();
//}
//#else
//ccl_device uint atomicAggInc(uint *ctr) 
//{
//    unsigned int active = __activemask();
//    int leader = __ffs(active) - 1;
//    int change = __popc(active);
//    unsigned int rank = __popc(active & __lanemask_lt());
//    uint warp_res;
//    if (rank == 0)
//        warp_res = atomicAdd(ctr, change);
//    warp_res = __shfl_sync(active, warp_res, leader);
//    return warp_res + rank;
//}
//#endif

/* kernels */
extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_path_trace(WorkTile *tile, uint total_work_size)
{
	int work_index = ccl_global_id(0);

	if(work_index < total_work_size) {
		uint x, y, sample;
		get_work_pixel(tile, work_index, &x, &y, &sample);

		KernelGlobals kg;

//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
        //kernel_path_trace(&kg, tile->buffer, sample, x, y, tile->offset, tile->stride);

        ccl_global float *buffer = (ccl_global float *) tile->buffer;
        buffer += (tile->offset + x + y * tile->stride) *kernel_data.film.pass_stride;
        kernel_path_trace(&kg, buffer, sample, x, y);
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING

	}
}

//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
//kernel_cuda_path_trace(WorkTile *tile, uint total_work_size)
//{
//    //int work_index = ccl_global_id(0);
//    if ( total_work_size > 0 )
//    {
//        uint work_index = atomicAggInc(&tile->work_index__atomic);
//        if (work_index < total_work_size) 
//        {
//            uint x, y, sample;
//            get_work_pixel(tile, work_index, &x, &y, &sample);
//
//            KernelGlobals kg;
//            kernel_path_trace(&kg, tile->buffer, sample, x, y, tile->offset, tile->stride);
//        }
//    }
//}

#ifdef __BRANCHED_PATH__
extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_BRANCHED_MAX_REGISTERS)
kernel_cuda_branched_path_trace(WorkTile *tile, uint total_work_size)
{
	int work_index = ccl_global_id(0);

	if(work_index < total_work_size) {
		uint x, y, sample;
		get_work_pixel(tile, work_index, &x, &y, &sample);

		KernelGlobals kg;

//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING

        //kernel_branched_path_trace(&kg, tile->buffer, sample, x, y, tile->offset, tile->stride);

        ccl_global float *buffer = (ccl_global float *) tile->buffer;
        buffer += (tile->offset + x + y * tile->stride) *kernel_data.film.pass_stride;
        kernel_branched_path_trace(&kg, buffer, sample, x, y);
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING   
	}
}
#endif

//#ifdef __BRANCHED_PATH__
//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_BRANCHED_MAX_REGISTERS)
//kernel_cuda_branched_path_trace(WorkTile *tile, uint total_work_size)
//{
//    if ( total_work_size > 0 )
//    {
//        //int work_index = ccl_global_id(0);
//        uint work_index = atomicAggInc(&tile->work_index__atomic);
//        if (work_index < total_work_size)
//        {
//            uint x, y, sample;
//            get_work_pixel(tile, work_index, &x, &y, &sample);
//
//            KernelGlobals kg;
//            kernel_branched_path_trace(&kg, tile->buffer, sample, x, y, tile->offset, tile->stride);
//        }
//    }
//}
//#endif
//}} robobeg: 2018-02-21

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_convert_to_byte(uchar4 *rgba, float *buffer, float sample_scale, int sx, int sy, int sw, int sh, int offset, int stride)
{
	int x = sx + blockDim.x*blockIdx.x + threadIdx.x;
	int y = sy + blockDim.y*blockIdx.y + threadIdx.y;

	if(x < sx + sw && y < sy + sh) {
		kernel_film_convert_to_byte(NULL, rgba, buffer, sample_scale, x, y, offset, stride);
	}
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_convert_to_half_float(uchar4 *rgba, float *buffer, float sample_scale, int sx, int sy, int sw, int sh, int offset, int stride)
{
	int x = sx + blockDim.x*blockIdx.x + threadIdx.x;
	int y = sy + blockDim.y*blockIdx.y + threadIdx.y;

	if(x < sx + sw && y < sy + sh) {
		kernel_film_convert_to_half_float(NULL, rgba, buffer, sample_scale, x, y, offset, stride);
	}
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_displace(uint4 *input,
                     float4 *output,
                     int type,
                     int sx,
                     int sw,
                     int offset,
                     int sample)
{
	int x = sx + blockDim.x*blockIdx.x + threadIdx.x;

	if(x < sx + sw) {
		KernelGlobals kg;
		kernel_displace_evaluate(&kg, input, output, x);
	}
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_background(uint4 *input,
                       float4 *output,
                       int type,
                       int sx,
                       int sw,
                       int offset,
                       int sample)
{
	int x = sx + blockDim.x*blockIdx.x + threadIdx.x;

	if(x < sx + sw) {
		KernelGlobals kg;
		kernel_background_evaluate(&kg, input, output, x);
	}
}

//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
//#ifdef __BAKING__
//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
//kernel_cuda_bake(uint4 *input, float4 *output, int type, int filter, int sx, int sw, int offset, int sample)
//{
//	int x = sx + blockDim.x*blockIdx.x + threadIdx.x;
//
//	if(x < sx + sw) {
//		KernelGlobals kg;
//		kernel_bake_evaluate(&kg, input, output, (ShaderEvalType)type, filter, x, offset, sample);
//	}
//}
//#endif
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION

#endif

