/*
 * Copyright 2011-2017 Blender Foundation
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

#ifndef __FILTER_DEFINES_H__
#define __FILTER_DEFINES_H__

//{{ robobeg: 2018-03-09
//#define DENOISE_FEATURES 10
#define DENOISE_FEATURES (DENOISING_BUFFER_FEATURE_SIZE_BASE+3)
//}} robobeg: 2018-03-09

#define TRANSFORM_SIZE (DENOISE_FEATURES*DENOISE_FEATURES)
#define XTWX_SIZE      (((DENOISE_FEATURES+1)*(DENOISE_FEATURES+2))/2)
#define XTWY_SIZE      (DENOISE_FEATURES+1)


#define DENOISE_MIN_CENTER_WEIGHT (1e-4f)
#define DENOISE_MIN_WEIGHT      (1e-3f)



typedef struct TilesInfo {
	int offsets[9];
	int strides[9];
	int x[4];
	int y[4];
	/* TODO(lukas): CUDA doesn't have uint64_t... */
#ifdef __KERNEL_OPENCL__
	ccl_global float *buffers[9];
#else
	long long int buffers[9];
#endif
} TilesInfo;

//{{ robobeg: 2018-03-20
typedef struct RenderBufferInfo {
    //int denoising_data_offset;
    //{{ robobeg: 2018-01-15
    //int denoising_clean_offset;
    //}} robobeg: 2018-01-15
    //int pass_stride;
#ifdef __KERNEL_OPENCL__
    ccl_global float *buffer;
#else  __KERNEL_OPENCL__
    long long int buffer;
#endif __KERNEL_OPENCL__

    int offset;
    int stride;
    //device_ptr ptr;
    int samples;
    int dummy;
} RenderBufferInfo;
//}} robobeg: 2018-03-20

#endif /* __FILTER_DEFINES_H__*/
