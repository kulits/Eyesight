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

/* CUDA kernel entry points */

#ifdef __CUDA_ARCH__

#include "kernel_config.h"

#include "kernel/kernel_compat_cuda.h"

#include "kernel/filter/filter_kernel.h"

/* kernels */



extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_set_color_feature(RenderBufferInfo* render_buffer,
int to_pass_offset,
float *from1_feature,
float *from1_image,
float *from2_feature,
float *from2_image,
int4 prefilter_rect,
int4 filter_area,
int pass_stride,
int render_buffer_pass_stride)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if(x < filter_area.z && y < filter_area.w) {
        kernel_filter_set_color_feature(render_buffer,
            to_pass_offset,
            filter_area.x + x, filter_area.y + y,
            from1_feature,
            from1_image,
            from2_feature,
            from2_image,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_get_rbgw_from_pass(RenderBufferInfo* render_buffer,
int rgbw_offset,
float* rgbw,
int4 prefilter_rect,
int4 filter_area,
int pass_stride,
int render_buffer_pass_stride)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if (x < filter_area.z && y < filter_area.w) {
        kernel_filter_get_rgbw_from_pass(render_buffer,
            rgbw_offset,
            filter_area.x + x, filter_area.y + y,
            rgbw,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}


extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_set_rgbw_to_pass(RenderBufferInfo* render_buffer,
int rgbw_offset,
float* rgbw,
int4 prefilter_rect,
int4 filter_area,
int pass_stride,
int render_buffer_pass_stride)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if (x < filter_area.z && y < filter_area.w) {
        kernel_filter_set_rgbw_to_pass(render_buffer,
            rgbw_offset,
            filter_area.x + x, filter_area.y + y,
            rgbw,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}



extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_get_feature_var_from_pass(RenderBufferInfo* render_buffer,
                               TilesInfo *tiles,
                               int m_offset,
                               int v_offset,
                               float *mean,
                               float *variance,
                               int4 prefilter_rect,
                               int render_buffer_pass_stride)
{
	int x = prefilter_rect.x + blockDim.x*blockIdx.x + threadIdx.x;
	int y = prefilter_rect.y + blockDim.y*blockIdx.y + threadIdx.y;
	if(x < prefilter_rect.z && y < prefilter_rect.w) {
        kernel_filter_get_feature_var_from_pass(render_buffer,
		                          tiles,
		                          m_offset, v_offset,
		                          x, y,
		                          mean, variance,
                                  prefilter_rect,
                                  render_buffer_pass_stride);
	}
}


extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_get_var_from_pass(RenderBufferInfo* render_buffer,
                               TilesInfo *tiles,
                               int v_offset,
                               float *variance,
                               int4 prefilter_rect,
                               int render_buffer_pass_stride)
{
	int x = prefilter_rect.x + blockDim.x*blockIdx.x + threadIdx.x;
	int y = prefilter_rect.y + blockDim.y*blockIdx.y + threadIdx.y;
	if(x < prefilter_rect.z && y < prefilter_rect.w) {
        kernel_filter_get_var_from_pass(render_buffer,
		                          tiles,
		                          v_offset,
		                          x, y,
		                          variance,
                                  prefilter_rect,
                                  render_buffer_pass_stride);
	}
}



extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_get_color_feature_var_from_pass(RenderBufferInfo* render_buffer,
TilesInfo *tiles,
int m_offset,
int v_offset,
float *mean,
float *variance,
int4 prefilter_rect,
int pass_stride,
int render_buffer_pass_stride)
{
    int x = prefilter_rect.x + blockDim.x*blockIdx.x + threadIdx.x;
    int y = prefilter_rect.y + blockDim.y*blockIdx.y + threadIdx.y;
    if (x < prefilter_rect.z && y < prefilter_rect.w) {
        kernel_filter_get_color_feature_var_from_pass(render_buffer,
            tiles,
            m_offset, v_offset,
            x, y,
            mean, variance,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}



extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_construct_transform(float const* __restrict__ buffer,
                                       float *transform, int *rank,
                                       int4 filter_window, int4 rect_local, 
									   int stride,
									   int pass_stride,
                                       int radius, 
//{{ robobeg: 2018-05-30
										int temporal_radius,
										int frame_stride,
//}} robobeg: 2018-05-30
									   float pca_threshold
                                       )
{
    int x = filter_window.x + blockDim.x*blockIdx.x + threadIdx.x;
    int y = filter_window.y + blockDim.y*blockIdx.y + threadIdx.y;
    if(x < filter_window.z && y < filter_window.w) {
        int strorage_of = coord_to_local_index(filter_window, x, y);
        int *l_rank = rank + strorage_of;
        float *l_transform = transform + strorage_of;
        kernel_filter_construct_transform(buffer,
		                                  x, y,
                                          rect_local, stride, pass_stride,
		                                  l_transform, l_rank,
                                          DENOISE_FEATURES,
		                                  radius, 
//{{ robobeg: 2018-05-30
										  temporal_radius,
										  frame_stride,	
//}} robobeg: 2018-05-30
										  pca_threshold,
                                          rect_size(filter_window),
		                                  threadIdx.y*blockDim.x + threadIdx.x);
	}
}


//#ifdef __DENOISING_ENHANCE__
extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_calc_difference(const float *ccl_restrict weight_image,
const float *ccl_restrict variance_image,
float *difference_image,
int w,
int h,
int stride,
int shift_stride,
int r,
float a,
float k_2,
float clamp_difference
)
{
    int4 co, rect;
    int ofs;
    if (get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) {
        kernel_filter_nlm_calc_difference(co.x, co.y, co.z, co.w,
            weight_image,
            variance_image,
            difference_image + ofs,
            rect, stride,
            a, k_2, clamp_difference
			);
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_temporal_nlm_calc_color_difference(
const float *ccl_restrict weight_image,
const float *ccl_restrict variance_image,
float *difference_image,
int w,
int h,
int stride,
int shift_stride,
int r,
int temporal_radius,
float temporal_factor,
int frame_stride,
int pass_stride,
float a,
float k_2,
float clamp_difference,
int color_weighting
)
{
    int4 co, rect;
    int ofs;
//{{ robobeg: 2018-05-31
    int frame;
    //if (get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) 
	if (get_temporal_nlm_coords(w, h, r, temporal_radius, shift_stride, &rect, &co, &frame, &ofs))
//}} robobeg: 2018-05-31
	{
        kernel_filter_temporal_nlm_calc_color_difference(
			co.x, co.y, co.z, co.w,
//{{ robobeg: 2018-05-31
			frame,
			weight_image,
			variance_image,
//}} robobeg: 2018-05-31
            difference_image + ofs,
            rect, stride,
//{{ robobeg: 2018-05-31
			temporal_radius,
			temporal_factor,
			frame_stride,
//}} robobeg: 2018-05-31
            pass_stride, a, k_2, clamp_difference, color_weighting
			);
    }
}


//#else  __DENOISING_ENHANCE__
//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
//kernel_cuda_filter_nlm_calc_difference(const float *ccl_restrict weight_image,
//                                       const float *ccl_restrict variance_image,
//                                       float *difference_image,
//                                       int w,
//                                       int h,
//                                       int stride,
//                                       int shift_stride,
//                                       int r,
//                                       int channel_offset,
//                                       float a,
//                                       float k_2)
//{
//	int4 co, rect;
//	int ofs;
//	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) {
//		kernel_filter_nlm_calc_difference(co.x, co.y, co.z, co.w,
//		                                  weight_image,
//		                                  variance_image,
//		                                  difference_image + ofs,
//		                                  rect, stride,
//		                                  channel_offset, a, k_2);
//	}
//}
//#endif __DENOISING_ENHANCE__

#ifdef __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_blur(const float *ccl_restrict difference_image,
                            float *out_image,
                            int w,
                            int h,
                            int stride,
                            int shift_stride,
                            int r,
                            int f,
                            const float *ccl_restrict filter_begin
                            )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) 
	{
		kernel_filter_nlm_blur(co.x, co.y, co.z, co.w,
		                       difference_image + ofs,
		                       out_image + ofs,
		                       rect, stride, 
							   f, filter_begin
                               );
	}
}


#else  __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_blur(const float *ccl_restrict difference_image,
                            float *out_image,
                            int w,
                            int h,
                            int stride,
                            int shift_stride,
                            int r,
                            int f
//#ifdef __DENOISING_ENHANCE__
                            , const float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__
                            )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) {
		kernel_filter_nlm_blur(co.x, co.y,
		                       difference_image + ofs,
		                       out_image + ofs,
		                       rect, stride, f
//#ifdef __DENOISING_ENHANCE__
                               , filter_offset
//#endif __DENOISING_ENHANCE__
                               );
	}
}

#endif __DENOISING_ENHANCE_DOF__

//{{ robobeg: 2018-05-31

#ifdef __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_temporal_nlm_blur(const float *ccl_restrict difference_image,
                            float *out_image,
                            int w,
                            int h,
                            int stride,
                            int shift_stride,
                            int r,
//{{ robobeg: 2018-05-31
							int temporal_radius,
//}} robobeg: 2018-05-31
							int f,
                            const float *ccl_restrict filter_begin
                            )
{
	int4 co, rect;
	int ofs;
	int frame;
	if(get_temporal_nlm_coords(w, h, r, temporal_radius, shift_stride, &rect, &co, &frame, &ofs)) 
	{
		kernel_filter_nlm_blur(co.x, co.y, co.z, co.w,
		                       difference_image + ofs,
		                       out_image + ofs,
		                       rect, stride,
							   f,
                               filter_begin);
	}
}

#else  __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_temporal_nlm_blur(const float *ccl_restrict difference_image,
                            float *out_image,
                            int w,
                            int h,
                            int stride,
                            int shift_stride,
                            int r,
//{{ robobeg: 2018-05-31
							int temporal_radius,
//}} robobeg: 2018-05-31
                            int f
//#ifdef __DENOISING_ENHANCE__
                            , const float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__
                            )
{
	int4 co, rect;
	int ofs;
	int frame;
	if(get_temporal_nlm_coords(w, h, r, temporal_radius, shift_stride, &rect, &co, &frame, &ofs)) {
		kernel_filter_nlm_blur(co.x, co.y,
		                       difference_image + ofs,
		                       out_image + ofs,
		                       rect, stride, f
//#ifdef __DENOISING_ENHANCE__
                               , filter_offset
//#endif __DENOISING_ENHANCE__
                               );
	}
}

#endif __DENOISING_ENHANCE_DOF__

//}} robobeg: 2018-05-31


//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
//kernel_cuda_filter_nlm_calc_weight(const float *ccl_restrict difference_image,
                                   //float *out_image,
                                   //int w,
                                   //int h,
                                   //int stride,
                                   //int shift_stride,
                                   //int r,
                                   //int f
////#ifdef __DENOISING_ENHANCE__
                                   //, const float *ccl_restrict filter_offset
////#endif __DENOISING_ENHANCE__                                   
                                   //)
//{
//	int4 co, rect;
//	int ofs;
//	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)) {
		//kernel_filter_nlm_calc_weight(co.x, co.y,
		                              //difference_image + ofs,
		                              //out_image + ofs,
		                              //rect, stride, f
////#ifdef __DENOISING_ENHANCE__
                                      //, filter_offset
////#endif __DENOISING_ENHANCE__                                      
                                      //);
	//}
//}

#ifdef __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_update_output(const float *ccl_restrict difference_image,
                                     const float *ccl_restrict image,
                                     float *out_image,
                                     float *accum_image,
                                     int w,
                                     int h,
                                     int stride,
                                     int shift_stride,
                                     int r,
                                     int f,
                                     const float *ccl_restrict filter_begin
                                     )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//#ifdef __DENOISING_ENHANCE__ 
        && (co.z*co.z + co.w*co.w)*4 <= (2*r+1)*(2*r+1)
//#endif __DENOISING_ENHANCE__        
        ) 
	{
		kernel_filter_nlm_update_output(co.x, co.y, co.z, co.w,
		                                difference_image + ofs,
		                                image,
		                                out_image,
		                                accum_image,
		                                rect, stride,
										f, 
                                        filter_begin
                                        );
	}
}


#else  __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_update_output(const float *ccl_restrict difference_image,
                                     const float *ccl_restrict image,
                                     float *out_image,
                                     float *accum_image,
                                     int w,
                                     int h,
                                     int stride,
                                     int shift_stride,
                                     int r,
                                     int f
//#ifdef __DENOISING_ENHANCE__
                                     , const float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__                                          
                                     )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//#ifdef __DENOISING_ENHANCE__ 
        && (co.z*co.z + co.w*co.w)*4 <= (2*r+1)*(2*r+1)
//#endif __DENOISING_ENHANCE__        
        ) {
		kernel_filter_nlm_update_output(co.x, co.y, co.z, co.w,
		                                difference_image + ofs,
		                                image,
		                                out_image,
		                                accum_image,
		                                rect, stride, f
//#ifdef __DENOISING_ENHANCE__
                                        , filter_offset
//#endif __DENOISING_ENHANCE__                                          
                                        );
	}
}

#endif __DENOISING_ENHANCE_DOF__

//extern "C" __global__ void
//CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
//kernel_cuda_filter_nlm_color_update_output(const float *ccl_restrict difference_image,
//const float *ccl_restrict image,
//float *out_image,
//float *accum_image,
//int w,
//int h,
//int stride,
//int shift_stride,
//int r,
//int f
////#ifdef __DENOISING_ENHANCE__
//, const float *ccl_restrict filter_offset
////#endif __DENOISING_ENHANCE__        
//, int pass_stride
//)
//{
//    int4 co, rect;
//    int ofs;
//    if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//        //#ifdef __DENOISING_ENHANCE__ 
//        && (co.z*co.z + co.w*co.w)*4 <= (2*r+1)*(2*r+1)
//        //#endif __DENOISING_ENHANCE__        
//        ) {
//        kernel_filter_nlm_color_update_output(co.x, co.y, co.z, co.w,
//            difference_image + ofs,
//            image,
//            out_image,
//            accum_image,
//            rect, stride, f
//            //#ifdef __DENOISING_ENHANCE__
//            , filter_offset
//            //#endif __DENOISING_ENHANCE__    
//            , pass_stride
//            );
//    }
//}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_nlm_normalize(float *out_image,
                                 const float *ccl_restrict accum_image,
                                 int w,
                                 int h,
                                 int stride)
{
	int x = blockDim.x*blockIdx.x + threadIdx.x;
	int y = blockDim.y*blockIdx.y + threadIdx.y;
	if(x < w && y < h) {
		kernel_filter_nlm_normalize(x, y, out_image, accum_image, stride);
	}
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_temporal_nlm_construct_gramian(
                                         const float *ccl_restrict image,
//{{ robobeg: 2018-05-31
                        //                 const float *ccl_restrict variance,
//}} robobeg: 2018-05-31
                                         const float *ccl_restrict difference_image,
                                         float * blur_difference,
                                         const float *ccl_restrict buffer,
                                         const float *ccl_restrict transform,
                                         int *rank,
                                         float *XtWX,
                                         float3 *XtWY,
                                         int4 filter_window,
                                         int w,
                                         int h,
                                         int stride,
                                         int shift_stride,
                                         int r,
//{{ robobeg: 2018-05-31
										 int temporal_radius,
										 int frame_stride,
										 int f,
//}} robobeg: 2018-05-31
#ifdef __DENOISING_ENHANCE_DOF__
										const float *ccl_restrict filter_begin,
#else  __DENOISING_ENHANCE_DOF__
										const float *ccl_restrict filterOffset,
#endif __DENOISING_ENHANCE_DOF__
                                         int pass_stride,
//{{ robobeg: 2018-01-15
                                        //, int color_var_offset
//}} robobeg: 2018-01-15
                                         const int2 *ccl_restrict radius_coord,
                                         int  radius_coord_size
                                         )
{
	int4 co, rect;
	int ofs;
	int frame;
//{{ robobeg: 2018-05-31
	//if(get_nlm_coords_window(w, h, r, shift_stride, &rect, &co, &ofs, filter_window)
    if (get_temporal_nlm_coords_window2(radius_coord, radius_coord_size, w, h, r, temporal_radius, temporal_radius, shift_stride, &rect, &co, &frame, &ofs, filter_window))
	{
		kernel_filter_temporal_nlm_construct_gramian(co.x, co.y,
		                                    co.z, co.w,
//{{ robobeg: 2018-05-31
											frame,
//}} robobeg: 2018-05-31
                                            image,
//{{ robobeg: 2018-05-31
                                            //variance,
//}} robobeg: 2018-05-31
		                                    difference_image + ofs,
                                            blur_difference + ofs,
		                                    buffer,
		                                    transform, rank,
		                                    XtWX, XtWY,
                                            filter_window,
		                                    rect, 
		                                    stride,
//{{ robobeg: 2018-05-31											 
											temporal_radius,
											frame_stride,
											f,
//}} robobeg: 2018-05-31											 
#ifdef __DENOISING_ENHANCE_DOF__
											 filter_begin,
#else  __DENOISING_ENHANCE_DOF__
											filterOffset,
#endif __DENOISING_ENHANCE_DOF__
		                                    pass_stride,
//{{ robobeg: 2018-01-15
//color_var_offset,
//}} robobeg: 2018-01-15
//{{ robobeg: 2018-01-17
		                                    //threadIdx.y*blockDim.x + threadIdx.x
                                            threadIdx.x
//}} robobeg: 2018-01-17
                                            );
	}
}




extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_invert_gramian(
int buffer_stride,
int pass_stride,
const ccl_global float *ccl_restrict image,
ccl_global int * rank,
ccl_global float *XtWX,
ccl_global float3 *XtWY,
ccl_global float* out_image,
int4 filter_window)
{
    int x = filter_window.x + blockDim.x*blockIdx.x + threadIdx.x;
    int y =  filter_window.y + blockDim.y*blockIdx.y + threadIdx.y;
    if(x < filter_window.z && y < filter_window.w ) 
    {
        int storage_ofs = coord_to_local_index(filter_window, x, y);
        XtWX += storage_ofs;
        XtWY += storage_ofs;
        rank += storage_ofs;
        kernel_filter_invert_gramian( x, y
            , rect_size(filter_window)
            , buffer_stride
            , pass_stride
            , image
            , rank
            , XtWX
            , XtWY
            , out_image);
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_temporal_nlm_accum_inverted_gramian(
const float *ccl_restrict difference_image,
const float *ccl_restrict buffer,
const float *ccl_restrict transform,
int *rank,
float3 *XtWY,
float* out_image,
int4 filter_window,
int w,
int h,
int stride,
int shift_stride,
int r,
int final_r,
//{{ robobeg: 2018-05-31
int temporal_radius,
int final_temporal_radius,
int frame_stride,
//}} robobeg: 2018-05-31
int pass_stride,
const int2 *ccl_restrict radius_coord,
int  radius_coord_size
)
{
    int4 co, rect;
    int ofs;
//{{ robobeg: 2018-05-31
	int frame;
    //if(get_nlm_coords_window(w, h, r, shift_stride, &rect, &co, &ofs, filter_window)
    if (get_temporal_nlm_coords_window2(radius_coord, radius_coord_size, w, h, r, temporal_radius, final_temporal_radius, shift_stride, &rect, &co, &frame, &ofs, filter_window))
	{
        kernel_filter_temporal_nlm_accum_inverted_gramian
			(co.x, co.y,
            co.z, co.w,
//{{ robobeg: 2018-05-31
			frame,
//}} robobeg: 2018-05-31
            difference_image + ofs,
            buffer,
            transform,
            rank,
            XtWY,
            out_image,
            filter_window,
            //rect,
            stride, 
//{{ robobeg: 2018-05-31
			temporal_radius,
            final_temporal_radius,
			frame_stride,
//}} robobeg: 2018-05-31
            pass_stride,
            threadIdx.x
            );
    }
}

#ifdef __DENOISING_ENHANCE_DOF__

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_blur_feature_var_vertical(
const float *ccl_restrict mean_ptr,
const float *ccl_restrict variance_ptr,
const float *ccl_restrict dof_ptr,
float* mean_blur_ptr,
float* variance_blur_ptr,
int4 rect_local,
int stride,
float sigma_base,
float dof,
const float *ccl_restrict filter_ptr
)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_feature_var_vertical(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr
		, rect_local, stride, sigma_base, dof, filter_ptr );
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_blur_feature_var_horizontal(
const float *ccl_restrict mean_ptr,
const float *ccl_restrict variance_ptr,
const float *ccl_restrict dof_ptr,
float* mean_blur_ptr,
float* variance_blur_ptr,
int4 rect_local,
int stride,
float sigma_base,
float dof,
const float *ccl_restrict filter_ptr
)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_feature_var_horizontal(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr
		, rect_local, stride, sigma_base, dof, filter_ptr );
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_blur_color_feature_var_vertical(
const float *ccl_restrict mean_ptr,
const float *ccl_restrict variance_ptr,
const float *ccl_restrict dof_ptr,
float* mean_blur_ptr,
float* variance_blur_ptr,
int4 rect_local,
int stride,
int pass_stride,
float sigma_base,
float dof,
const float *ccl_restrict filter_ptr
)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_color_feature_var_vertical(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr
		, rect_local, stride, pass_stride, sigma_base, dof, filter_ptr );
    }
}

extern "C" __global__ void
CUDA_LAUNCH_BOUNDS(CUDA_THREADS_BLOCK_WIDTH, CUDA_KERNEL_MAX_REGISTERS)
kernel_cuda_filter_blur_color_feature_var_horizontal(
const float *ccl_restrict mean_ptr,
const float *ccl_restrict variance_ptr,
const float *ccl_restrict dof_ptr,
float* mean_blur_ptr,
float* variance_blur_ptr,
int4 rect_local,
int stride,
int pass_stride,
float sigma_base,
float dof,
const float *ccl_restrict filter_ptr
)
{
    int x = blockDim.x*blockIdx.x + threadIdx.x;
    int y = blockDim.y*blockIdx.y + threadIdx.y;
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_color_feature_var_horizontal(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr
		, rect_local, stride, pass_stride, sigma_base, dof, filter_ptr );
    }
}

#endif __DENOISING_ENHANCE_DOF__

#endif

