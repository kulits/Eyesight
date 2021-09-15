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

/* OpenCL kernel entry points */

#include "kernel/kernel_compat_opencl.h"

#include "kernel/filter/filter_kernel.h"

/* kernels */

//{{ robobeg: 2018-03-21 
//__kernel void kernel_ocl_filter_divide_a_b(ccl_global RenderBufferInfo *render_buffer,
//                                              ccl_global TilesInfo *tiles,
//                                              int a_offset, int a_var_offset,
//                                              int b_offset, int b_var_offset,
//                                              ccl_global float *unfilteredA,
//                                              ccl_global float *unfilteredB,
//                                              ccl_global float *unfilteredMean,
//                                              ccl_global float *sampleVariance,
//                                              ccl_global float *sampleVarianceV,
//                                              ccl_global float *bufferVariance,
//                                              int4 prefilter_rect)
//{
//	int x = prefilter_rect.x + get_global_id(0);
//	int y = prefilter_rect.y + get_global_id(1);
//	if(x < prefilter_rect.z && y < prefilter_rect.w) {
//        kernel_filter_divide_a_b(render_buffer,
//		                            tiles,
//		                            x, y,
//                                    a_offset, 
//                                    a_var_offset,
//                                    b_offset,
//                                    b_var_offset,
//		                            unfilteredA,
//		                            unfilteredB,
//                                    unfilteredMean,
//		                            sampleVariance,
//		                            sampleVarianceV,
//		                            bufferVariance,
//		                            prefilter_rect);
//	}
//}
//}} robobeg: 2018-03-21 

//__kernel void kernel_ocl_filter_set_feature(ccl_global RenderBufferInfo *render_buffer,
//    int to_pass_offset,
//    ccl_global float *from_feature,
//    int4 prefilter_rect,
//    int4 filter_area)
//{
//    int x = get_global_id(0);
//    int y = get_global_id(1);
//    if (x < filter_area.z && y < filter_area.w) {
//        kernel_filter_set_feature(render_buffer,
//            to_pass_offset,
//            x, y,
//            from_feature,
//            prefilter_rect);
//    }
//}

__kernel void kernel_ocl_filter_set_color_feature(ccl_global RenderBufferInfo *render_buffer,
    int to_pass_offset,
    ccl_global float *from1_feature,
    ccl_global float *from1_image,
    ccl_global float *from2_feature,
    ccl_global float *from2_image,
    int4 prefilter_rect,
    int4 filter_area,
    int pass_stride,
    int render_buffer_pass_stride)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if (x < filter_area.z && y < filter_area.w) {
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

__kernel void kernel_ocl_filter_get_rbgw_from_pass(ccl_global RenderBufferInfo* render_buffer,
    int rgbw_offset,
    ccl_global float* rgbw,
    int4 prefilter_rect,
    int4 filter_area,
    int pass_stride,
    int render_buffer_pass_stride)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if (x < filter_area.z && y < filter_area.w) 
    {
        kernel_filter_get_rgbw_from_pass(render_buffer,
            rgbw_offset,
            filter_area.x + x, filter_area.y + y,
            rgbw,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}


__kernel void kernel_ocl_filter_set_rgbw_to_pass(ccl_global RenderBufferInfo* render_buffer,
    int rgbw_offset,
    ccl_global float* rgbw,
    int4 prefilter_rect,
    int4 filter_area,
    int pass_stride,
    int render_buffer_pass_stride)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if (x < filter_area.z && y < filter_area.w)
    {
        kernel_filter_set_rgbw_to_pass(render_buffer,
            rgbw_offset,
            filter_area.x + x, filter_area.y + y,
            rgbw,
            prefilter_rect,
            pass_stride,
            render_buffer_pass_stride);
    }
}


__kernel void kernel_ocl_filter_get_feature_var_from_pass(ccl_global RenderBufferInfo *render_buffer,
                                            ccl_global TilesInfo *tiles,
                                            int m_offset,
                                            int v_offset,
                                            ccl_global float *mean,
                                            ccl_global float *variance,
                                            int4 prefilter_rect,
                                            int render_buffer_pass_stride)
{
	int x = prefilter_rect.x + get_global_id(0);
	int y = prefilter_rect.y + get_global_id(1);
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

__kernel void kernel_ocl_filter_get_var_from_pass(ccl_global RenderBufferInfo *render_buffer,
                                            ccl_global TilesInfo *tiles,
                                            int v_offset,
                                            ccl_global float *variance,
                                            int4 prefilter_rect,
                                            int render_buffer_pass_stride)
{
	int x = prefilter_rect.x + get_global_id(0);
	int y = prefilter_rect.y + get_global_id(1);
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


__kernel void kernel_ocl_filter_get_color_feature_var_from_pass(ccl_global RenderBufferInfo *render_buffer,
    ccl_global TilesInfo *tiles,
    int m_offset,
    int v_offset,
    ccl_global float *mean,
    ccl_global float *variance,
    int4 prefilter_rect,
    int pass_stride,
    int render_buffer_pass_stride)
{
    int x = prefilter_rect.x + get_global_id(0);
    int y = prefilter_rect.y + get_global_id(1);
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





//__kernel void kernel_ocl_filter_average_feature(
//    ccl_global float *from1,
//    ccl_global float *from2,
//    ccl_global float *mean, 
//    ccl_global float *var,
//    int4 prefilter_rect)
//{
//    int x = prefilter_rect.x + get_global_id(0);
//    int y = prefilter_rect.y + get_global_id(1);
//    if (x < prefilter_rect.z && y < prefilter_rect.w) {
//        kernel_filter_average_feature(x, y, from1, from2, mean, var, prefilter_rect);
//    }
//}
//
//__kernel void kernel_ocl_filter_average_color_feature(
//    ccl_global float *from1,
//    ccl_global float *from2,
//    ccl_global float *mean,
//    ccl_global float *var,
//    int4 prefilter_rect,
//    int pass_stride)
//{
//    int x = prefilter_rect.x + get_global_id(0);
//    int y = prefilter_rect.y + get_global_id(1);
//    if (x < prefilter_rect.z && y < prefilter_rect.w) {
//        kernel_filter_average_color_feature(x, y, from1, from2, mean, var, prefilter_rect, pass_stride);
//    }
//}




//__kernel void kernel_ocl_filter_copy_feature(
//    ccl_global float *from,
//    ccl_global float *to,
//    int4 prefilter_rect)
//{
//    int x = prefilter_rect.x + get_global_id(0);
//    int y = prefilter_rect.y + get_global_id(1);
//    if (x < prefilter_rect.z && y < prefilter_rect.w) {
//        kernel_filter_copy_feature(x, y, from, to, prefilter_rect);
//    }
//}


//__kernel void kernel_ocl_filter_detect_outliers(ccl_global float *image,
//                                                ccl_global float *variance,
////{{ robobeg: 2018-01-15
//                                                //ccl_global float *depth,
////}} robobeg: 2018-01-15
//                                                ccl_global float *output,
//                                                ccl_global float *outvar,
//                                                int4 prefilter_rect,
//                                                int pass_stride)
//{
//	int x = prefilter_rect.x + get_global_id(0);
//	int y = prefilter_rect.y + get_global_id(1);
//	if(x < prefilter_rect.z && y < prefilter_rect.w)
//    {
////{{ robobeg: 2018-01-15
//		//kernel_filter_detect_outliers(x, y, image, variance, depth, output, prefilter_rect, pass_stride);
//        kernel_filter_detect_outliers(x, y, image, variance, output, outvar, prefilter_rect, pass_stride
//            , get_local_id(1)*get_local_size(0) + get_local_id(0)
//            );
////}} robobeg: 2018-01-15
//	}
//}

//__kernel void kernel_ocl_filter_combine_halves(ccl_global float *mean,
//                                               ccl_global float *variance,
//                                               ccl_global float *a,
//                                               ccl_global float *b,
//                                               int4 prefilter_rect,
//                                               int r)
//{
//	int x = prefilter_rect.x + get_global_id(0);
//	int y = prefilter_rect.y + get_global_id(1);
//	if(x < prefilter_rect.z && y < prefilter_rect.w) {
//		kernel_filter_combine_halves(x, y, mean, variance, a, b, prefilter_rect, r);
//	}
//}

__kernel void kernel_ocl_filter_construct_transform(const ccl_global float *ccl_restrict buffer,
                                                    ccl_global float *transform,
                                                    ccl_global int *rank,
                                                    int4 filter_window,
                                                    int4 rect_local,
                                                    int stride,
                                                    int pass_stride,
                                                    int radius,
//{{ robobeg: 2018-05-30
													int temporal_radius,
													int frame_stride,
//}} robobeg: 2018-05-30
                                                    float pca_threshold)
{
    int x = filter_window.x + get_global_id(0);
    int y = filter_window.y + get_global_id(1);
    if (x < filter_window.z && y < filter_window.w) {
        int strorage_of = coord_to_local_index(task->reconstruction_state.filter_window, x, y);
        ccl_global int *l_rank = rank + strorage_of;
        ccl_global float *l_transform = transform + strorage_of;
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
		                                  get_local_id(1)*get_local_size(0) + get_local_id(0));
	}
}



__kernel void kernel_ocl_filter_nlm_calc_difference(const ccl_global float *ccl_restrict weight_image,
    const ccl_global float *ccl_restrict variance_image,
    ccl_global float *difference_image,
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
__kernel void kernel_ocl_filter_temporal_nlm_calc_color_difference(
	const ccl_global float *ccl_restrict weight_image,
    const ccl_global float *ccl_restrict variance_image,
    ccl_global float *difference_image,
    int w,
    int h,
    int stride,
    int shift_stride,
    int r,
//{{ robobeg: 2018-05-31
	int temporal_radius,
	float temporal_factor,
	int frame_stride,
//}} robobeg: 2018-05-31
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
//}} robobeg: 2018-05-31
            weight_image,
            variance_image,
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



#ifdef __DENOISING_ENHANCE_DOF__

__kernel void kernel_ocl_filter_nlm_blur(const ccl_global float *ccl_restrict difference_image,
                                         ccl_global float *out_image,
                                         int w,
                                         int h,
                                         int stride,
                                         int shift_stride,
                                         int r,
                                         int f,
                                         const ccl_global float *ccl_restrict filter_begin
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
							   f, filter_begin );
	}
}

#else  __DENOISING_ENHANCE_DOF__

__kernel void kernel_ocl_filter_nlm_blur(const ccl_global float *ccl_restrict difference_image,
                                         ccl_global float *out_image,
                                         int w,
                                         int h,
                                         int stride,
                                         int shift_stride,
                                         int r,
                                         int f
//#ifdef __DENOISING_ENHANCE__
                                         , const ccl_global float *ccl_restrict filter_offset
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

__kernel void kernel_ocl_filter_temporal_nlm_blur(const ccl_global float *ccl_restrict difference_image,
                                         ccl_global float *out_image,
                                         int w,
                                         int h,
                                         int stride,
                                         int shift_stride,
                                         int r,
//{{ robobeg: 2018-05-31
										 int temporal_radius,
//}} robobeg: 2018-05-31
									     int f,
                                        const ccl_global float *ccl_restrict filter_begin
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
							   f, filter_begin);
	}
}

#else  __DENOISING_ENHANCE_DOF__

__kernel void kernel_ocl_filter_temporal_nlm_blur(const ccl_global float *ccl_restrict difference_image,
                                         ccl_global float *out_image,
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
                                         , const ccl_global float *ccl_restrict filter_offset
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




#ifdef __DENOISING_ENHANCE_DOF__

__kernel void kernel_ocl_filter_nlm_update_output(const ccl_global float *ccl_restrict difference_image,
                                                  const ccl_global float *ccl_restrict image,
                                                  ccl_global float *out_image,
                                                  ccl_global float *accum_image,
                                                  int w,
                                                  int h,
                                                  int stride,
                                                  int shift_stride,
                                                  int r,
												  float f,
                                                  const ccl_global float *ccl_restrict filter_begin )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//#ifdef __DENOISING_ENHANCE__ 
        && (co.z*co.z + co.w*co.w) * 4 <= (2 * r + 1)*(2 * r + 1)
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

__kernel void kernel_ocl_filter_nlm_update_output(const ccl_global float *ccl_restrict difference_image,
                                                  const ccl_global float *ccl_restrict image,
                                                  ccl_global float *out_image,
                                                  ccl_global float *accum_image,
                                                  int w,
                                                  int h,
                                                  int stride,
                                                  int shift_stride,
                                                  int r,
                                                  int f
//#ifdef __DENOISING_ENHANCE__
                                                  , const ccl_global float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__                                                    
                                                  )
{
	int4 co, rect;
	int ofs;
	if(get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//#ifdef __DENOISING_ENHANCE__ 
        && (co.z*co.z + co.w*co.w) * 4 <= (2 * r + 1)*(2 * r + 1)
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

//__kernel void kernel_ocl_filter_nlm_color_update_output(const ccl_global float *ccl_restrict difference_image,
//    const ccl_global float *ccl_restrict image,
//    ccl_global float *out_image,
//    ccl_global float *accum_image,
//    int w,
//    int h,
//    int stride,
//    int shift_stride,
//    int r,
//    int f
//    //#ifdef __DENOISING_ENHANCE__
//    , const ccl_global float *ccl_restrict filter_offset
//    //#endif __DENOISING_ENHANCE__               
//    , int pass_stride
//    )
//{
//    int4 co, rect;
//    int ofs;
//    if (get_nlm_coords(w, h, r, shift_stride, &rect, &co, &ofs)
//        //#ifdef __DENOISING_ENHANCE__ 
//        && (co.z*co.z + co.w*co.w) * 4 <= (2 * r + 1)*(2 * r + 1)
//        //#endif __DENOISING_ENHANCE__         
//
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

__kernel void kernel_ocl_filter_nlm_normalize(ccl_global float *out_image,
                                              const ccl_global float *ccl_restrict accum_image,
                                              int w,
                                              int h,
                                              int stride)
{
	int x = get_global_id(0);
	int y = get_global_id(1);
	if(x < w && y < h) {
		kernel_filter_nlm_normalize(x, y, out_image, accum_image, stride);
	}
}

__kernel void kernel_ocl_filter_temporal_nlm_construct_gramian(const ccl_global float *ccl_restrict image,
//{{ robobeg: 2018-05-31
                                                      //const ccl_global float *ccl_restrict variance,
//}} robobeg: 2018-05-31
                                                      const ccl_global float *ccl_restrict difference_image,
                                                      ccl_global float * blur_difference,
                                                      const ccl_global float *ccl_restrict buffer,
                                                      const ccl_global float *ccl_restrict transform,
                                                      ccl_global int *rank,
                                                      ccl_global float *XtWX,
                                                      ccl_global float3 *XtWY,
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
													const ccl_global float *ccl_restrict filter_begin,
#else  __DENOISING_ENHANCE_DOF__
													const ccl_global float *ccl_restrict filterOffset,
#endif __DENOISING_ENHANCE_DOF__
                                                      int pass_stride,
                                                      const ccl_global int2 *ccl_restrict radius_coord,
                                                      int  radius_coord_size
                                                      )
{
	int4 co, rect;
	int ofs;
//{{ robobeg: 2018-05-31
	int frame;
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
		                                    //get_local_id(1)*get_local_size(0) + get_local_id(0)
                                            get_local_id(0)
//}} robobeg: 2018-01-15
                                            );
	}
}


__kernel void kernel_ocl_filter_invert_gramian(
    int buffer_stride,
    int pass_stride,
    const ccl_global float *ccl_restrict image,
    const ccl_global int *ccl_restrict rank,
    ccl_global float *XtWX,
    ccl_global float3 *XtWY,
    ccl_global float* out_image,
    int4 filter_window)
{
    int x = filter_window.x + get_global_id(0);
    int y = filter_window.y + get_global_id(1);
    if (x < filter_window.z && y < filter_window.w)
    {
        int storage_ofs = coord_to_local_index(filter_window, x, y);
        rank += storage_ofs;
        XtWX += storage_ofs;
        XtWY += storage_ofs;
        kernel_filter_invert_gramian(x, y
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


__kernel void kernel_ocl_filter_temporal_nlm_accum_inverted_gramian(
    const ccl_global float *ccl_restrict difference_image,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    ccl_global int *rank,
    ccl_global float3 *XtWY,
    ccl_global float* out_image,
    ccl_global float* accum_image,
    int4 filter_window,
    int w,
    int h,
    int stride,
    int shift_stride,
    int r,
//{{ robobeg: 2018-05-31
    int final_r,
	int temporal_radius,
    int final_temporal_radius,
	int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride,
    const ccl_global int2 *ccl_restrict radius_coord,
    int  radius_coord_size
    )
{
    int4 co, rect;
    int ofs;
//{{ robobeg: 2018-05-31
	int frame;
    //if (get_nlm_coords_window(w, h, r, shift_stride, &rect, &co, &ofs, filter_window)
    if (get_temporal_nlm_coords_window2(radius_coord, radius_coord_size, w, h, r, temporal_radius, final_temporal_radius, shift_stride, &rect, &co, &frame, &ofs, filter_window)
//}} robobeg: 2018-05-31
        && (co.z*co.z + co.w*co.w) * 4 <= (2 * final_r + 1)*(2 * final_r + 1)
    {
        kernel_filter_nlm_accum_inverted_gramian(co.x, co.y,
            co.z, co.w,
//{{ robobeg: 2018-05-31
			frame,
//}} robobeg: 2018-05-31
            difference_image + ofs,
            buffer,
            transform, rank,
            XtWY,
            out_image,
            accum_image,
            filter_window,
            //rect,
            stride, 
//{{ robobeg: 2018-05-31
			temporal_radius,
			frame_stride,
//}} robobeg: 2018-05-31
            filter_offset,
            pass_stride,
            get_local_id(0)
            );
    }
}



__kernel void kernel_ocl_filter_set_tiles(ccl_global TilesInfo* tiles,
//{{ robobeg: 2018-03-21
                                          ccl_global RenderBufferInfo* render_buffer,
//}} robobeg: 2018-03-21
                                          ccl_global float *buffer_1,
                                          ccl_global float *buffer_2,
                                          ccl_global float *buffer_3,
                                          ccl_global float *buffer_4,
                                          ccl_global float *buffer_5,
                                          ccl_global float *buffer_6,
                                          ccl_global float *buffer_7,
                                          ccl_global float *buffer_8,
                                          ccl_global float *buffer_9)
{
	if((get_global_id(0) == 0) && (get_global_id(1) == 0)) 
	{
		tiles->buffers[0] = buffer_1;
		tiles->buffers[1] = buffer_2;
		tiles->buffers[2] = buffer_3;
		tiles->buffers[3] = buffer_4;
		tiles->buffers[4] = buffer_5;
		tiles->buffers[5] = buffer_6;
		tiles->buffers[6] = buffer_7;
		tiles->buffers[7] = buffer_8;
		tiles->buffers[8] = buffer_9;
//{{ robobeg: 2018-03-21
        render_buffer->buffer = buffer_5;
//}} robobeg: 2018-03-21
	}
}

#ifdef __DENOISING_ENHANCE_DOF__

__kernel void kernel_ocl_filter_blur_feature_var_vertical(
const ccl_global float *ccl_restrict mean_ptr
const ccl_global float *ccl_restrict variance_ptr
const ccl_global float *ccl_restrict dof_ptr,
ccl_global float* mean_blur_ptr,
ccl_global float* variance_blur_ptr,
int4 rect_local,
int stride,
float sigma_base,
float dof,
const ccl_global float *ccl_restrict filter_ptr)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_feature_var_vertical(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr,
		, rect_local, stride, sigma_base, dof, filter_ptr );
    }
}

__kernel void kernel_ocl_filter_blur_feature_var_horizontal(
const ccl_global float *ccl_restrict mean_ptr
const ccl_global float *ccl_restrict variance_ptr
const ccl_global float *ccl_restrict dof_ptr,
ccl_global float* mean_blur_ptr,
ccl_global float* variance_blur_ptr,
int4 rect_local,
int stride,
float sigma_base,
float dof,
const ccl_global float *ccl_restrict filter_ptr)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_feature_var_horizontal(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr,
		, rect_local, stride, sigma_base, dof, filter_ptr );
    }
}

__kernel void kernel_ocl_filter_blur_color_feature_var_vertical(
const ccl_global float *ccl_restrict mean_ptr
const ccl_global float *ccl_restrict variance_ptr
const ccl_global float *ccl_restrict dof_ptr,
ccl_global float* mean_blur_ptr,
ccl_global float* variance_blur_ptr,
int4 rect_local,
int stride,
int pass_stride,
float sigma_base,
float dof,
const ccl_global float *ccl_restrict filter_ptr)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_color_feature_var_vertical(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr,
		, rect_local, stride, pass_stride, sigma_base, dof, filter_ptr );
    }
}

__kernel void kernel_ocl_filter_blur_color_feature_var_horizontal(
const ccl_global float *ccl_restrict mean_ptr
const ccl_global float *ccl_restrict variance_ptr
const ccl_global float *ccl_restrict dof_ptr,
ccl_global float* mean_blur_ptr,
ccl_global float* variance_blur_ptr,
int4 rect_local,
int stride,
int pass_stride,
float sigma_base,
float dof,
const ccl_global float *ccl_restrict filter_ptr)
{
    int x = get_global_id(0);
    int y = get_global_id(1);
    if(x < rect_local.z && y < rect_local.w) 
	{
		kernel_filter_blur_color_feature_var_horizontal(x, y, mean_ptr, variance_ptr
		, dof_ptr, mean_blur_ptr, variance_blur_ptr,
		, rect_local, stride, pass_stride, sigma_base, dof, filter_ptr );
    }
}


#endif __DENOISING_ENHANCE_DOF__