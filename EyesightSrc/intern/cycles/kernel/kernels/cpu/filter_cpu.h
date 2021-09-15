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

/* Templated common declaration part of all CPU kernels. */

//{{ robobeg: 2018-03-21  

//void KERNEL_FUNCTION_FULL_NAME(filter_divide_a_b)(RenderBufferInfo* render_buffer,
//    TilesInfo *tiles,
//    int x,
//    int y,
//    int a_offset,
//    int a_var_offset,
//    int b_offset,
//    int b_var_offset,
//    float *unfilteredA,
//    float *unfilteredB,
//    float *unfilteredMean,
//    float *sampleVariance,
//    float *sampleVarianceV,
//    float *bufferVariance,
//    int* prefilter_rect);


//void KERNEL_FUNCTION_FULL_NAME(filter_set_feature)(RenderBufferInfo* render_buffer,
//    int to_pass_offset,
//    int x,
//    int y,
//    float *from_feature,
//    int* prefilter_rect);

void KERNEL_FUNCTION_FULL_NAME(filter_set_color_feature)(RenderBufferInfo* render_buffer,
    int to_pass_offset,
    float *from1_feature,
    float *from1_image,
    float *from2_feature,
    float *from2_image,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride
    );



void KERNEL_FUNCTION_FULL_NAME(filter_get_rgbw_from_pass)(RenderBufferInfo* render_buffer,
    int rgbw_offset,
    float* rgbw_ptr,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride
    );


void KERNEL_FUNCTION_FULL_NAME(filter_set_rgbw_to_pass)(RenderBufferInfo* render_buffer,
    int rgbw_offset,
    float* rgbw_ptr,
    int* prefilter_rect,
    int* filter_area,
    int pass_stride,
    int render_buffer_pass_stride
    );



void KERNEL_FUNCTION_FULL_NAME(filter_get_feature_var_from_pass)(RenderBufferInfo* render_buffer,
                                                   TilesInfo *tiles,
                                                   int m_offset,
                                                   int v_offset,
                                                   float *mean,
                                                   float *variance,
                                                   int* prefilter_rect,
                                                   int render_buffer_pass_stride
                                                   );

void KERNEL_FUNCTION_FULL_NAME(filter_get_var_from_pass)(RenderBufferInfo* render_buffer,
    TilesInfo *tiles,
    int v_offset,
    float *variance,
    int* prefilter_rect,
    int render_buffer_pass_stride
    );

void KERNEL_FUNCTION_FULL_NAME(filter_get_color_feature_var_from_pass)(RenderBufferInfo* render_buffer,
    TilesInfo *tiles,
    int m_offset,
    int v_offset,
    float *mean,
    float *variance,
    int* prefilter_rect,
    int pass_stride,
    int render_buffer_pass_stride);




//void KERNEL_FUNCTION_FULL_NAME(filter_copy_feature)(
//    int x,
//    int y,
//    float *from,
//    float *to,
//    int* prefilter_rect);
//
//void KERNEL_FUNCTION_FULL_NAME(filter_average_feature)(
//    int x,
//    int y,
//    float *src1,
//    float *src2,
//    float *mean,
//    float *variance,
//    int* prefilter_rect);
//
//void KERNEL_FUNCTION_FULL_NAME(filter_average_color_feature)(
//    int x,
//    int y,
//    float *src1,
//    float *src2,
//    float *mean,
//    float *variance,
//    int* prefilter_rect,
//    int pass_stride);


//void KERNEL_FUNCTION_FULL_NAME(filter_detect_outliers)(int x, int y,
//                                                       ccl_global float *image,
//                                                       ccl_global float *variance,
////{{ robobeg: 2018-01-15
//                                                       //ccl_global float *depth,
////}} robobeg: 2018-01-15
//                                                       ccl_global float *output,
//                                                       ccl_global float *outvar,
//                                                       int *rect,
//                                                       int pass_stride);

//void KERNEL_FUNCTION_FULL_NAME(filter_combine_halves)(int x, int y,
//                                                      float *mean,
//                                                      float *variance,
//                                                      float *a,
//                                                      float *b,
//                                                      int* prefilter_rect,
//                                                      int r);

void KERNEL_FUNCTION_FULL_NAME(filter_construct_transform)(float* buffer,
                                                           float *transform,
                                                           int *rank,
                                                           int* filter_window,
                                                           int* rect_local,

                                                           int stride,
                                                           int pass_stride,
                                                           int radius,
//{{ ropbobeg: 2018-05-30
                                                           int temporal_radius,
                                                           int frame_stride,
//}} ropbobeg: 2018-05-30
                                                           float pca_threshold);


//#ifdef __DENOISING_ENHANCE__

//void KERNEL_FUNCTION_FULL_NAME(filter_copy)(int x,
//    int y,
//    float* img,
//    float* min_img,
//    float* max_img,
//    int* rect);
//
//void KERNEL_FUNCTION_FULL_NAME(filter_calc_min_max)(
//    int dx,
//    int dy,
//    float* img,
//    float* min_img,
//    float* max_img,
//    int* rect,
//    int stride);


void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_difference)(int dx,
    int dy,
    float *weight_image,
    float *variance,
    float *difference_image,
    int* rect,
    int stride,
    float a,
    float k_2,
    float clamp_difference
    );

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_calc_color_difference)(int dx,
    int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    float *weight_image,
    float *variance_image,
    float *difference_image,
    int* rect,
    int stride,
//{{ robobeg: 2018-05-31
    int temporal_radius,
    float temporal_factor,
    int frame_stride,
    int pass_stride,
//}} robobeg: 2018-05-31
    float a,
    float k_2,
    float clamp_difference,
    int color_weighting
    );
//#else  __DENOISING_ENHANCE__
//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_difference)(int dx,
//                                                           int dy,
//                                                           float *weight_image,
//                                                           float *variance,
//                                                           float *difference_image,
//                                                           int* rect,
//                                                           int stride,
//                                                           int channel_offset,
//                                                           float a,
//                                                           float k_2);
//#endif __DENOISING_ENHANCE__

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
    const float* filter);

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
    const float* filter);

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
    const float* filter);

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
    const float* filter);

#endif __DENOISING_ENHANCE_DOF__

#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_blur)(int dx,
	int dy,
	const float *difference_image,
	float *out_image,
	int* rect,
	int stride,
	int f,
	const float* filter_begin);

#else  __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_blur)(float *difference_image,
                                                float *out_image,
                                                int* rect,
                                                int stride,
                                                int f, const float* filter_offset);
#endif __DENOISING_ENHANCE_DOF__


#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_blur)(int dx,
	int dy,
	const float *difference_image,
	float *out_image,
	int* rect,
	int stride,
	int f,
	const float* filter_begin);

#else  __DENOISING_ENHANCE_DOF__
void KERNEL_FUNCTION_FULL_NAME(filter_temporal_nlm_blur)(float *difference_image,
    float *out_image,
    int* rect,
    int stride,
    //#ifdef __DENOISING_ENHANCE__            
    int f, const float* filter_offset);
//#else  __DENOISING_ENHANCE__
//                                                int f);
//#endif __DENOISING_ENHANCE__

#endif __DENOISING_ENHANCE_DOF__


//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_calc_weight)(float *difference_image,
//                                                       float *out_image,
//                                                       int* rect,
//                                                       int stride,
////#ifdef __DENOISING_ENHANCE__            
//                                                       int f, const float* filter_offset);
////#else  __DENOISING_ENHANCE__
////                                                       int f);
//#endif __DENOISING_ENHANCE__

#ifdef __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_update_output)(int dx,
    int dy,
    const float *difference_image,
    const float *image,
    float *out_image,
    float *accum_image,
    int* rect,
    int stride,
    int f,
    const float* filter_begin);


#else  __DENOISING_ENHANCE_DOF__

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_update_output)(int dx,
                                                         int dy,
                                                         float *difference_image,
                                                         float *image,
                                                         float *out_image,
                                                         float *accum_image,
                                                         int* rect,
                                                         int stride,
//#ifdef __DENOISING_ENHANCE__            
                                                         int f, const float* filter_offset);
//#else  __DENOISING_ENHANCE__
//                                                         int f);
//#endif __DENOISING_ENHANCE__

#endif __DENOISING_ENHANCE_DOF__

//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_color_update_output)(int dx,
//    int dy,
//    float *difference_image,
//    float *image,
//    float *out_image,
//    float *accum_image,
//    int* rect,
//    int stride,
//    //#ifdef __DENOISING_ENHANCE__            
//    int f, const float* filter_offset,
//    int pass_stride);
//#else  __DENOISING_ENHANCE__
//                                                         int f);
//#endif __DENOISING_ENHANCE__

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
#ifdef __DENOISING_ENHANCE_DOF__
															const float* filter_begin,
#else  __DENOISING_ENHANCE_DOF__
															const float* filterOffset,
#endif __DENOISING_ENHANCE_DOF__

                                                             int pass_stride
//{{ robobeg: 2018-01-15
                                                             //, int color_var_offset
//}} robobeg: 2018-01-15
                                                             );

void KERNEL_FUNCTION_FULL_NAME(filter_nlm_normalize)(float *out_image,
                                                     float *accum_image,
                                                     int* rect,
                                                     int stride);


void KERNEL_FUNCTION_FULL_NAME(filter_invert_gramian)(
    int buffer_stride,
    int pass_stride,
    float* image,
    int *rank,
    float* XtWX,
    float3* XtWY,
    float* out_image,
    int* filter_window);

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
    //float *accum_image,

    int *filter_window,
    int *rect,
    int stride,
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int final_temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride
    );

//void KERNEL_FUNCTION_FULL_NAME(filter_nlm_color_normalize)(float* ref_image, float *out_image,
//    float *accum_image,
//    int* local_rect,
//    int stride,
//    int pass_stride);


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
//                                                int sample);

#undef KERNEL_ARCH
