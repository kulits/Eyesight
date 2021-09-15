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

/* Templated common implementation part of all CPU kernels.
 *
 * The idea is that particular .cpp files sets needed optimization flags and
 * simply includes this file without worry of copying actual implementation over.
 */

#include "kernel/kernel_compat_cpu.h"

#include "kernel/filter/filter_kernel.h"

#ifdef KERNEL_STUB
#  define STUB_ASSERT(arch, name) assert(!(#name " kernel stub for architecture " #arch " was called!"))
#endif

CCL_NAMESPACE_BEGIN


/* Denoise filter */

//{{ robobeg: 2018-03-21  
//void KERNEL_FUNCTION_FULL_NAME(filter_divide_a_b)(RenderBufferInfo* render_buffer,
//                                                     TilesInfo *tiles,
//                                                     int x,
//                                                     int y,
//                                                     int a_offset,
//                                                     int a_var_offset,
//                                                     int b_offset,
//                                                     int b_var_offset,
//                                                     float *unfilteredA,
//                                                     float *unfilteredB,
//                                                     float *unfilteredMean,
//                                                     float *sampleVariance,
//                                                     float *sampleVarianceV,
//                                                     float *bufferVariance,
//                                                     int* prefilter_rect)
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_divide_a_b);
//#else
//    kernel_filter_divide_a_b(render_buffer, tiles,
//	                            x, y,
//                                a_offset,
//                                a_var_offset,
//                                b_offset,
//                                b_var_offset,
//	                            unfilteredA,
//	                            unfilteredB,
//                                unfilteredMean,
//	                            sampleVariance,
//	                            sampleVarianceV,
//	                            bufferVariance,
//	                            load_int4(prefilter_rect));
//#endif
//}
//}} robobeg: 2018-03-21  

//void KERNEL_FUNCTION_FULL_NAME(filter_set_feature)(RenderBufferInfo* render_buffer,
//                                                    int to_pass_offset,
//                                                    int x,
//                                                    int y,
//                                                    float *from_feature,
//                                                    int* prefilter_rect)
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_set_feature);
//#else
//    kernel_filter_set_feature(render_buffer, 
//        to_pass_offset,
//        x, y,
//        from_feature,
//        load_int4(prefilter_rect));
//#endif
//}

void KERNEL_FUNCTION_FULL_NAME(filter_set_color_feature)(RenderBufferInfo* render_buffer,
    int to_pass_offset,
    float *from1_feature,
    float *from1_image,
    float *from2_feature,
    float *from2_image,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_set_color_feature);
#else
    int4 rect = load_int4(prefilter_rect);
    int4 filter_rect = load_int4(filter_area);
    filter_rect.z += filter_rect.x;
    filter_rect.w += filter_rect.y;

    for (int y = filter_rect.y; y < filter_rect.w; y++)
    {
        for (int x = filter_rect.x; x < filter_rect.z; x++)
        {
            kernel_filter_set_color_feature(render_buffer,
                to_pass_offset,
                x, y,
                from1_feature,
                from1_image,
                from2_feature,
                from2_image,
                rect,
                pass_stride,
                render_buffer_pass_stride);
        }
    }
#endif
}

void KERNEL_FUNCTION_FULL_NAME(filter_get_rgbw_from_pass)(RenderBufferInfo* render_buffer,
    int rgbw_offset,
    float* rgbw_ptr,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride
    )
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_get_rgbw_from_pass);
#else
    int4 rect = load_int4(prefilter_rect);
    int4 filter_rect = load_int4(filter_area);
    filter_rect.z += filter_rect.x;
    filter_rect.w += filter_rect.y;

    for (int y = filter_rect.y; y < filter_rect.w; y++)
    {
        for (int x = filter_rect.x; x < filter_rect.z; x++)
        {
            kernel_filter_get_rgbw_from_pass(render_buffer,
                rgbw_offset,
                x, y,
                rgbw_ptr,
                rect,
                pass_stride,
                render_buffer_pass_stride);
        }
    }
#endif 
}


void KERNEL_FUNCTION_FULL_NAME(filter_set_rgbw_to_pass)(RenderBufferInfo* render_buffer,
    int rgbw_offset,
    float* rgbw_ptr,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride
    )
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_set_rgbw_to_pass);
#else

    int4 rect = load_int4(prefilter_rect);
    int4 filter_rect = load_int4(filter_area);
    filter_rect.z += filter_rect.x;
    filter_rect.w += filter_rect.y;

    for (int y = filter_rect.y; y < filter_rect.w; y++)
    {
        for (int x = filter_rect.x; x < filter_rect.z; x++)
        {
            kernel_filter_set_rgbw_to_pass(render_buffer,
                rgbw_offset,
                x, y,
                rgbw_ptr,
                rect,
                pass_stride,
                render_buffer_pass_stride);

        }
    }
#endif 
}


void KERNEL_FUNCTION_FULL_NAME(filter_get_feature_var_from_pass)(RenderBufferInfo* render_buffer,
                                                   TilesInfo *tiles,
                                                   int m_offset,
                                                   int v_offset,
                                                   float *mean, float *variance,
                                                   int* prefilter_rect,
                                                   int render_buffer_pass_stride)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_get_feature_var_from_pass);
#else

    int4 rect = load_int4(prefilter_rect);
    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            kernel_filter_get_feature_var_from_pass(render_buffer, tiles,
                m_offset, v_offset,
                x, y,
                mean, variance,
                rect, render_buffer_pass_stride);
        }
    }
#endif
}






void KERNEL_FUNCTION_FULL_NAME(filter_get_var_from_pass)(RenderBufferInfo* render_buffer,
    TilesInfo *tiles,
    int v_offset,
    float *variance,
    int* prefilter_rect,
    int render_buffer_pass_stride)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_get_var_from_pass);
#else

    int4 rect = load_int4(prefilter_rect);
    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            kernel_filter_get_var_from_pass(render_buffer, tiles,
                v_offset,
                x, y,
                variance,
                rect, render_buffer_pass_stride);
        }
    }
#endif
}


void KERNEL_FUNCTION_FULL_NAME(filter_get_color_feature_var_from_pass)(RenderBufferInfo* render_buffer,
    TilesInfo *tiles,
    int m_offset,
    int v_offset,
    float *mean, float *variance,
    int* prefilter_rect,
    int pass_stride,
    int render_buffer_pass_stride)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_get_color_feature_var_from_pass);
#else

    int4 rect = load_int4(prefilter_rect);

    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            kernel_filter_get_color_feature_var_from_pass(render_buffer, tiles,
                m_offset, v_offset,
                x, y,
                mean, variance,
                rect,
                pass_stride, render_buffer_pass_stride);
        }
    }
#endif
}



//void KERNEL_FUNCTION_FULL_NAME(filter_copy_feature)(
//    int x,
//    int y,
//    float *from,
//    float *to,
//    int* prefilter_rect
//)
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_copy_feature);
//#else
//    kernel_filter_copy_feature(x, y, from, to, load_int4(prefilter_rect));
//#endif
//}
//
//void KERNEL_FUNCTION_FULL_NAME(filter_average_feature)(
//    int x,
//    int y,
//    float *src1,
//    float *src2,
//    float *mean,
//    float *variance,
//    int* prefilter_rect
//    )
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_average_feature);
//#else
//    kernel_filter_average_feature(x, y, src1, src2, mean, variance, load_int4(prefilter_rect));
//#endif
//}
//
//void KERNEL_FUNCTION_FULL_NAME(filter_average_color_feature)(
//    int x,
//    int y,
//    float *src1,
//    float *src2,
//    float *mean,
//    float *variance,
//    int* prefilter_rect,
//    int pass_stride
//    )
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_average_color_feature);
//#else
//    kernel_filter_average_color_feature(x, y, src1, src2, mean, variance, load_int4(prefilter_rect), pass_stride);
//#endif
//}


//void KERNEL_FUNCTION_FULL_NAME(filter_detect_outliers)(int x, int y,
//                                                       ccl_global float *image,
//                                                       ccl_global float *variance,
////{{ robobeg: 2018-01-15
//                                                       //ccl_global float *depth,
////}} robobeg: 2018-01-15
//                                                       ccl_global float *output,
//                                                       ccl_global float *outvar,
//                                                       int *rect,
//                                                       int pass_stride)
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_detect_outliers);
//#else
////{{ robobeg: 2018-01-15
//	//kernel_filter_detect_outliers(x, y, image, variance, depth, output, load_int4(rect), pass_stride);
//    kernel_filter_detect_outliers(x, y, image, variance, output, outvar, load_int4(rect), pass_stride
////{{ robobeg: 2018-01-17
//        , 0
////}} robobeg: 2018-01-17
//        );
////}} robobeg: 2018-01-15
//#endif
//}

//void KERNEL_FUNCTION_FULL_NAME(filter_combine_halves)(int x, int y,
//                                                      float *mean,
//                                                      float *variance,
//                                                      float *a,
//                                                      float *b,
//                                                      int* prefilter_rect,
//                                                      int r)
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_combine_halves);
//#else
//	kernel_filter_combine_halves(x, y, mean, variance, a, b, load_int4(prefilter_rect), r);
//#endif
//}

void KERNEL_FUNCTION_FULL_NAME(filter_construct_transform)(float* buffer,
                                                           float *transform,
                                                           int *rank,
                                                           int* pfilter_window,
                                                           int* prect_local,
                                                           int stride,
                                                           int pass_stride,
                                                           int radius,
//{{ robobeg: 2018-05-30
                                                           int temporal_radius,
                                                           int frame_stride,
//}} robobeg: 2018-05-30
                                                           
                                                           float pca_threshold)
{
#ifdef KERNEL_STUB
	STUB_ASSERT(KERNEL_ARCH, filter_construct_transform);
#else

    int4 filter_window = load_int4(pfilter_window);
    int4 rect_local = load_int4(prect_local);

    for (int y = filter_window.y; y < filter_window.w; y++)
    {
        for (int x = filter_window.x; x < filter_window.z; x++)
        {
            int storage_ofs = coord_to_local_index(filter_window, x, y);
            kernel_filter_construct_transform(buffer,
                x, y,
                rect_local,
                stride,
                pass_stride,
                transform + storage_ofs*TRANSFORM_SIZE,
                rank + storage_ofs,
                DENOISE_FEATURES,
                radius,
                //{{ robobeg: 2018-05-30
                temporal_radius,
                frame_stride,
                //}} robobeg: 2018-05-30
                pca_threshold);
        }
    }
#endif
}



//#ifdef __DENOISING_ENHANCE__


//void KERNEL_FUNCTION_FULL_NAME(filter_copy)(int x,
//    int y,
//    float* img,
//    float* min_img,
//    float* max_img,
//    int* rect)
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_copy);
//#else
//    kernel_filter_copy( x, y, img, min_img, max_img, load_int4(rect) );
//#endif
//}
//
//void KERNEL_FUNCTION_FULL_NAME(filter_calc_min_max)(int dx,
//    int dy,
//    float* img,
//    float* min_img,
//    float* max_img,
//    int* rect,
//    int stride)
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_calc_min_max);
//#else
//    kernel_filter_calc_min_max(dx, dy, img, min_img, max_img, load_int4(rect), stride);
//#endif
//}

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_difference)(int dx,
    int dy,
    float *weight_image,
    float *variance_image,
    float *difference_image,
    int *rect,
    int stride,
    float a,
    float k_2,
    float clamp_difference
    )
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_nlm_calc_difference);
#else
    kernel_filter_nlm_calc_difference(dx, dy, weight_image, variance_image, difference_image, load_int4(rect), stride, a, k_2, clamp_difference);
#endif
}
void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_calc_color_difference)(int dx,
    int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    float *weight_image,
    float *variance_image,
    float *difference_image,
    int *rect,
    int stride,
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
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_temporal_nlm_calc_color_difference);
#else
    kernel_filter_temporal_nlm_calc_color_difference(dx, dy, 
//{{ robobeg: 2018-05-31
        frame,        
//}} robobeg: 2018-05-31
        weight_image, variance_image, 
        difference_image, load_int4(rect), stride, 
//{{ robobeg: 2018-05-31
        temporal_radius,
        temporal_factor,
        frame_stride,
//}} robobeg: 2018-05-31
        pass_stride, a, k_2, clamp_difference, color_weighting
        );
#endif
}
//#else  __DENOISING_ENHANCE__
//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_difference)(int dx,
//                                                           int dy,
//                                                           float *weight_image,
//                                                           float *variance,
//                                                           float *difference_image,
//                                                           int *rect,
//                                                           int stride,
//                                                           int channel_offset,
//                                                           float a,
//                                                           float k_2)
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_nlm_calc_difference);
//#else
//	kernel_filter_nlm_calc_difference(dx, dy, weight_image, variance, difference_image, load_int4(rect), stride, channel_offset, a, k_2);
//#endif
//}
//#endif  __DENOISING_ENHANCE__

#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_blur)(int dx,
    int dy,
    const float *difference_image,
    float *out_image,
    int *rect,
    int stride,
	int f,
    const float* filter_begin)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_nlm_blur);
#else
	kernel_filter_nlm_blur(dx, dy, difference_image, out_image, load_int4(rect), stride, f, filter_begin);
#endif
}

#else  __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_blur)(float *difference_image,
                                                float *out_image,
                                                int *rect,
                                                int stride,
//#ifdef __DENOISING_ENHANCE__  
                                                int f, const float* filter_offset)
//#else  __DENOISING_ENHANCE__  
  //                                              int f)
//#endif __DENOISING_ENHANCE__
{
#ifdef KERNEL_STUB
	STUB_ASSERT(KERNEL_ARCH, filter_nlm_blur);
#else
//#ifdef __DENOISING_ENHANCE__  
    kernel_filter_nlm_blur(difference_image, out_image, load_int4(rect), stride, f, filter_offset);
//#else __DENOISING_ENHANCE__  
//	kernel_filter_nlm_blur(difference_image, out_image, load_int4(rect), stride, f);
//#endif __DENOISING_ENHANCE__  
#endif
}

#endif __DENOISING_ENHANCE_DOF__

#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_blur_feature_var_vertical)(
    const float* mean,
    const float* variance,
    const float* dof_image,
    float* blurred_mean,
    float* blurred_variance,
    int* rect,
    int stride,
    float sigma_base,
    float dof,
    const float* filter)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_blur_feature_vertical);
#else

    kernel_filter_blur_feature_var_vertical(mean, variance, dof_image, blurred_mean, blurred_variance, load_int4(rect), stride, sigma_base, dof, filter);

#endif
}

void KERNEL_FUNCTION_FULL_NAME(filter_blur_feature_var_horizontal)(
    const float* mean,
    const float* variance,
    const float* dof_image,
    float* blurred_mean,
    float* blurred_variance,
    int* rect,
    int stride,
    float sigma_base,
    float dof,
    const float* filter)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_blur_feature_horizontal);
#else

    kernel_filter_blur_feature_var_horizontal(mean, variance, dof_image, blurred_mean, blurred_variance, load_int4(rect), stride, sigma_base, dof, filter);

#endif
}

void KERNEL_FUNCTION_FULL_NAME(filter_blur_color_feature_var_vertical)(
    const float* mean,
    const float* variance,
    const float* dof_image,
    float* blurred_mean,
    float* blurred_variance,
    int* rect,
    int stride,
    int pass_stride,
    float sigma_base,
    float dof,
    const float* filter)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_blur_color_feature_vertical);
#else

    kernel_filter_blur_color_feature_var_vertical(mean, variance, dof_image, blurred_mean, blurred_variance, load_int4(rect), stride, pass_stride, sigma_base, dof, filter);

#endif
}

void KERNEL_FUNCTION_FULL_NAME(filter_blur_color_feature_var_horizontal)(
    const float* mean,
    const float* variance,
    const float* dof_image,
    float* blurred_mean,
    float* blurred_variance,
    int* rect,
    int stride,
    int pass_stride,
    float sigma_base,
    float dof,
    const float* filter)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_blur_color_feature_horizontal);
#else

    kernel_filter_blur_color_feature_var_horizontal(mean, variance, dof_image, blurred_mean, blurred_variance, load_int4(rect), stride, pass_stride, sigma_base, dof, filter);

#endif
}



#endif __DENOISING_ENHANCE_DOF__



#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_blur)(int dx,
    int dy,
    const float *difference_image,
    float *out_image,
    int *rect,
    int stride,
    int f,
    const float* filter_begin)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_temporal_nlm_blur);
#else
	kernel_filter_nlm_blur(dx, dy, difference_image, out_image, load_int4(rect), stride, f, filter_begin);
#endif
}

#else  __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_blur)(float *difference_image,
    float *out_image,
    int *rect,
    int stride,
    //#ifdef __DENOISING_ENHANCE__  
    int f, const float* filter_offset)
    //#else  __DENOISING_ENHANCE__  
    //                                              int f)
    //#endif __DENOISING_ENHANCE__
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_temporal_nlm_blur);
#else
    //#ifdef __DENOISING_ENHANCE__  
    kernel_filter_nlm_blur(difference_image, out_image, load_int4(rect), stride, f, filter_offset);
    //#else __DENOISING_ENHANCE__  
    //	kernel_filter_nlm_blur(difference_image, out_image, load_int4(rect), stride, f);
    //#endif __DENOISING_ENHANCE__  
#endif
}

#endif __DENOISING_ENHANCE_DOF__


//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_weight)(float *difference_image,
//                                                       float *out_image,
//                                                       int *rect,
//                                                       int stride,
////#ifdef __DENOISING_ENHANCE__  
//                                                       int f, const float* filter_offset)
////#else  __DENOISING_ENHANCE__  
//                                                       //int f)
////#endif __DENOISING_ENHANCE__  
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_nlm_calc_weight);
//#else
////#ifdef __DENOISING_ENHANCE__  
//    kernel_filter_nlm_calc_weight(difference_image, out_image, load_int4(rect), stride, f, filter_offset);
////else  __DENOISING_ENHANCE__  
//	//kernel_filter_nlm_calc_weight(difference_image, out_image, load_int4(rect), stride, f);
////#endif  __DENOISING_ENHANCE__  
//#endif
//}

#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_update_output)(int dx,
    int dy,
    const float *difference_image,
    const float *image,
    float *out_image,
    float *accum_image,
    int *rect,
    int stride,
    //#ifdef __DENOISING_ENHANCE__  
    int f,
    const float* filter_begin)
    //#else  __DENOISING_ENHANCE__  
    //                                                         int f)
    //#endif __DENOISING_ENHANCE__  
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_nlm_update_output);
#else
    //#ifdef __DENOISING_ENHANCE__ 
	kernel_filter_nlm_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f, filter_begin);
    //#else  __DENOISING_ENHANCE__ 
    //	kernel_filter_nlm_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f);
    //#endif __DENOISING_ENHANCE__ 
#endif
}

#else  __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_update_output)(int dx,
                                                         int dy,
                                                         float *difference_image,
                                                         float *image,
                                                         float *out_image,
                                                         float *accum_image,
                                                         int *rect,
                                                         int stride,
//#ifdef __DENOISING_ENHANCE__  
                                                         int f, const float* filter_offset)
//#else  __DENOISING_ENHANCE__  
//                                                         int f)
//#endif __DENOISING_ENHANCE__  
{
#ifdef KERNEL_STUB
	STUB_ASSERT(KERNEL_ARCH, filter_nlm_update_output);
#else
//#ifdef __DENOISING_ENHANCE__ 
    kernel_filter_nlm_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f, filter_offset);
//#else  __DENOISING_ENHANCE__ 
//	kernel_filter_nlm_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f);
//#endif __DENOISING_ENHANCE__ 
#endif
}

#endif __DENOISING_ENHANCE_DOF__

//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_color_update_output)(int dx,
//    int dy,
//    float *difference_image,
//    float *image,
//    float *out_image,
//    float *accum_image,
//    int *rect,
//    int stride,
//    //#ifdef __DENOISING_ENHANCE__  
//    int f, const float* filter_offset,
//    int pass_stride)
//    //#else  __DENOISING_ENHANCE__  
//    //                                                         int f)
//    //#endif __DENOISING_ENHANCE__  
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_nlm_color_update_output);
//#else
//    //#ifdef __DENOISING_ENHANCE__ 
//    kernel_filter_nlm_color_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f, filter_offset, pass_stride);
//    //#else  __DENOISING_ENHANCE__ 
//    //	kernel_filter_nlm_update_output(dx, dy, difference_image, image, out_image, accum_image, load_int4(rect), stride, f);
//    //#endif __DENOISING_ENHANCE__ 
//#endif
//}

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_construct_gramian)(int dx,
                                                             int dy,
//{{ robobeg: 2018-05-31
                                                             int frame,
//}} robobeg: 2018-05-31
                                                             const float *image,
//{{ robobeg: 2018-05-31
                                                             //float *variance,
//}} robobeg: 2018-05-31
                                                             const float *difference_image,
                                                             float *blur_difference,
                                                             const float *buffer,
                                                             const float *transform,
                                                             int *rank,
                                                             float *XtWX,
                                                             float3 *XtWY,
                                                             int *filter_window,
                                                             int *rect,
                                                             int stride,
//{{ robobeg: 2018-05-31
                                                             int temporal_radius,
                                                             int frame_stride,
															 int f,
//}} robobeg: 2018-05-31
//#ifdef __DENOISING_ENHANCE__  
#ifdef __DENOISING_ENHANCE_DOF__
															const float* filter_begin,
#else  __DENOISING_ENHANCE_DOF__
const float* filterOffset,
#endif __DENOISING_ENHANCE_DOF__


//#else  __DENOISING_ENHANCE__  
//                                                             int f,
//#endif __DENOISING_ENHANCE__  
                                                             int pass_stride
//{{ robobeg: 2018-01-15
                                                             //, int color_var_offset
//}} robobeg: 2018-01-15                    
                                                             )
{
#ifdef KERNEL_STUB
	STUB_ASSERT(KERNEL_ARCH, filter_temporal_nlm_construct_gramian);
#else
    kernel_filter_temporal_nlm_construct_gramian(dx, dy, 
//{{ robobeg: 2018-05-31
        frame,
//}} robobeg: 2018-05-31
        image, 
//{{ robobeg: 2018-05-31        
        //variance, 
//}} robobeg: 2018-05-31        
        difference_image, blur_difference, 
        buffer, transform, rank, XtWX, XtWY,
        //load_int4(filter_rect), w, h, 
        load_int4(filter_window), 
        load_int4(rect),
        stride,
//#ifdef __DENOISING_ENHANCE__  
//{{ robobeg: 2018-05-31
        temporal_radius,
        frame_stride,
//}} robobeg: 2018-05-31
			f,
#ifdef __DENOISING_ENHANCE_DOF__
        filter_begin,
#else  __DENOISING_ENHANCE_DOF__
		filterOffset,
#endif __DENOISING_ENHANCE_DOF__
        pass_stride
//#else  __DENOISING_ENHANCE__  
//        f, pass_stride
//#endif __DENOISING_ENHANCE__  
////{{ robobeg: 2018-01-15
//, color_var_offset
////}} robobeg: 2018-01-15
        );
#endif
}

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_accum_inverted_gramian)(int dx,
    int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    float *difference_image,
    float *buffer,
    float *transform,
    int *rank,
    float3 *XtWY,
    float *out_image,
    int *filter_window,
    int *rect,
    int stride,
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int final_temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride
    )
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_temporal_nlm_accum_inverted_gramian);
#else
    kernel_filter_temporal_nlm_accum_inverted_gramian(dx, dy, 
//{{ robobeg: 2018-05-31
        frame,
//}} robobeg: 2018-05-31
        difference_image, buffer, transform, rank, XtWY,
        out_image,
        //accum_image,
        load_int4(filter_window), 
        load_int4(rect),
        stride,
//{{ robobeg: 2018-05-31
        temporal_radius,
        final_temporal_radius,
        frame_stride,
//}} robobeg: 2018-05-31
        pass_stride
        );
#endif
}



void KERNEL_FUNCTION_FULL_NAME(filter_nlm_normalize)(float *out_image,
                                                     float *accum_image,
                                                     int *rect,
                                                     int stride)
{
#ifdef KERNEL_STUB
	STUB_ASSERT(KERNEL_ARCH, filter_nlm_normalize);
#else
	kernel_filter_nlm_normalize(out_image, accum_image, load_int4(rect), stride);
#endif
}


void KERNEL_FUNCTION_FULL_NAME(filter_invert_gramian)(
    int buffer_stride,
    int pass_stride,
    float* image,
    int *rank,
    float* XtWX,
    float3* XtWY,
    float *out_image,
    int* pfilter_window)
{
#ifdef KERNEL_STUB
    STUB_ASSERT(KERNEL_ARCH, filter_invert_gramian);
#else

    int4 filter_window = load_int4(pfilter_window);

    for (int y = filter_window.y; y < filter_window.w; y++)
    {
        for (int x = filter_window.x; x < filter_window.z; x++)
        {
            int storage_ofs = coord_to_local_index(filter_window, x, y);

            kernel_filter_invert_gramian(x, y,
                1,
                buffer_stride,
                pass_stride,
                image,
                rank + storage_ofs,
                XtWX + storage_ofs*XTWX_SIZE,
                XtWY + storage_ofs*XTWY_SIZE,
                out_image);

        }
    }

#endif
}



//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_color_normalize)(float* ref_image, float *out_image,
//    float *accum_image,
//    int* local_rect,
//    int stride,
//    int pass_stride)
//{
//#ifdef KERNEL_STUB
//    STUB_ASSERT(KERNEL_ARCH, filter_nlm_color_normalize);
//#else
//    kernel_filter_nlm_color_normalize(ref_image, out_image, accum_image, load_int4(local_rect), stride, pass_stride);
//#endif
//}


//void KERNEL_FUNCTION_FULL_NAME(filter_finalize)(int x,
//                                                int y,
//                                                int storage_ofs,
//                                                float *buffer,
//                                                int *rank,
//                                                float *XtWX,
//                                                float3 *XtWY,
//                                                int *buffer_params,
////{{ robobeg: 2018-01-15
//                                                int denoising_data_offset,
////#ifdef __DENOISING_ENHANCE__
////                                                float *pMin,
////                                                float *pMax,
////                                                int stride,
////                                                int pass_stride,
////#endif __DENOISING_ENHANCE__
////}} robobeg: 2018-01-15
//                                                int sample)
//{
//#ifdef KERNEL_STUB
//	STUB_ASSERT(KERNEL_ARCH, filter_finalize);
//#else
//	XtWX += storage_ofs*XTWX_SIZE;
//	XtWY += storage_ofs*XTWY_SIZE;
//	rank += storage_ofs;
//	kernel_filter_finalize(x, y, 
//        //w, h, 
//        buffer, rank, 1, XtWX, XtWY, load_int4(buffer_params), 
////{{ robobeg: 2018-01-15       
//        denoising_data_offset,
////#ifdef __DENOISING_ENHANCE__
////        pMin,
////        pMax,
////        stride,
////        pass_stride,
////#endif __DENOISING_ENHANCE__
////}} robobeg: 2018-01-15       
//        sample);
//#endif
//}

#undef KERNEL_STUB
#undef STUB_ASSERT
#undef KERNEL_ARCH

CCL_NAMESPACE_END
