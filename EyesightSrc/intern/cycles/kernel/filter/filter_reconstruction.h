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

CCL_NAMESPACE_BEGIN







ccl_device_inline void kernel_filter_construct_gramian(int x, int y,
                                                       int storage_stride,
                                                       int dx, int dy,
//{{ robobeg: 2018-05-31
                                                       int frame,
//}} robobeg: 2018-05-31
                                                       int buffer_stride,
//{{ robobeg: 2018-05-31
                                                       int temporal_radius,
                                                       int frame_stride,
//}} robobeg: 2018-05-31
                                                       int pass_stride,
                                                       const ccl_global float *ccl_restrict image,
//{{ robobeg: 2018-05-31
                                                       //const ccl_global float *ccl_restrict variance,
//}} robobeg: 2018-05-31
                                                       const ccl_global float *ccl_restrict buffer,
                                                       const ccl_global float *ccl_restrict transform,
                                                       int rank,
                                                       float weight,
                                                       ccl_global float *XtWX,
                                                       ccl_global float3 *XtWY,
////{{ robobeg: 2018-01-15
//                                                       int color_var_offset,
////}} robobeg: 2018-01-15
                                                       int localIdx)
{
    if (weight < DENOISE_MIN_WEIGHT || rank < 0) {
        return;
    }

//{{ robobeg: 2018-05-31
	//int p_offset =  y     * buffer_stride +  x;
	//int q_offset = (y+dy) * buffer_stride + (x+dx);
    int p_offset = temporal_radius * frame_stride + y     * buffer_stride +  x;
    int q_offset = frame * frame_stride + (y+dy) * buffer_stride + (x+dx);
//}} robobeg: 2018-05-31

#ifdef __KERNEL_GPU__
	const int stride = storage_stride;
#else
	const int stride = 1;
	(void) storage_stride;
#endif

#ifdef __KERNEL_CUDA__
	ccl_local float shared_design_row[(DENOISE_FEATURES+1)*CCL_MAX_LOCAL_SIZE];
	ccl_local_param float *design_row = shared_design_row + localIdx*(DENOISE_FEATURES+1);
#else
	float design_row[DENOISE_FEATURES+1];
#endif

//{{ robobeg: 2018-01-15
//    if (ccl_get_feature(buffer + q_offset, color_var_offset+3) < 0.0f)
//        return;
//    //float3 q_color = filter_get_color(buffer + q_offset, pass_stride);
//    float3 q_color = filter_get_color(buffer + q_offset, color_var_offset, pass_stride);
    //if (variance[q_offset] < 0.0f)
        //return;
////}} robobeg: 2018-01-15
    float3 q_color = make_float3(image[q_offset], image[q_offset + pass_stride], image[q_offset + 2 * pass_stride]);

	/* If the pixel was flagged as an outlier during prefiltering, skip it. */
//{{ robobeg: 2018-01-15
	//if(ccl_get_feature(buffer + q_offset, 0) < 0.0f) 
 //   {
	//	return;
	//}
//}} robobeg: 2018-01-15


	filter_get_design_row_transform(
//{{ robobeg: 2018-05-31
                                    //make_int2(x, y),       
                                    make_int3(x, y, temporal_radius),
//}} robobeg: 2018-05-31
                                    buffer + p_offset,
//{{ robobeg: 2018-05-31
	                                //make_int2(x+dx, y+dy), 
                                    make_int3(x + dx, y + dy, frame),
//}} robobeg: 2018-05-31
                                    buffer + q_offset,
                                    pass_stride,
                                    rank, DENOISE_FEATURES, design_row, transform, stride);

#ifdef __KERNEL_GPU__
    math_trimatrix_add_gramian_strided(XtWX, rank + 1, design_row, weight, stride);
    math_vec3_add_strided(XtWY, rank + 1, design_row, weight * q_color, stride);
#else
    math_trimatrix_add_gramian(XtWX, rank + 1, design_row, weight);
    math_vec3_add(XtWY, rank + 1, design_row, weight * q_color);
#endif //__KERNEL_GPU__
}


ccl_device_inline void kernel_filter_accum_inverted_gramian(int x, int y,
    int storage_stride,
    int dx, int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    int buffer_stride,
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int final_temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    int rank,
    float weight,
    const ccl_global float3 *ccl_restrict XtWY,
    ccl_global float* output,
    int localIdx)
{
    if (weight < DENOISE_MIN_WEIGHT || rank < 0) {
        return;
    }

//{{ robobeg: 2018-05-31
    //int p_offset = y     * buffer_stride + x;
    //int q_offset = (y + dy) * buffer_stride + (x + dx);
    int p_offset = temporal_radius * frame_stride + y     * buffer_stride + x;
    int q_offset_ = (y + dy) * buffer_stride + (x + dx);
    int q_offset = frame * frame_stride + q_offset_;
    int q_offset2 = (frame - temporal_radius + final_temporal_radius) * (4 * pass_stride) + q_offset_;
//}} robobeg: 2018-05-31

#ifdef __KERNEL_GPU__
    const int stride = storage_stride;
#else
    const int stride = 1;
    (void)storage_stride;
#endif

#ifdef __KERNEL_CUDA__
    ccl_local float shared_design_row[(DENOISE_FEATURES + 1)*CCL_MAX_LOCAL_SIZE];
    ccl_local_param float *design_row = shared_design_row + localIdx*(DENOISE_FEATURES + 1);
#else
    float design_row[DENOISE_FEATURES + 1];
#endif

//
    filter_get_design_row_transform(
//{{ robobeg: 2018-05-31
        //make_int2(x, y),
        make_int3(x, y, temporal_radius),
//}} robobeg: 2018-05-31
        buffer + p_offset,
//{{ robobeg: 2018-05-31
        //make_int2(x + dx, y + dy), 
        make_int3(x + dx, y + dy, frame),
//}} robobeg: 2018-05-31
        buffer + q_offset,
        pass_stride,
        rank, DENOISE_FEATURES, design_row, transform, stride);

    float3 vOutput = make_float3(0.f, 0.f, 0.f);

    for (int i = 0; i <= rank; i++)
    {
        ccl_global float *elem = (ccl_global float*) (XtWY + i*stride);
        float fXW = design_row[i] * weight;
        vOutput.x += *(elem + 0) * fXW;
        vOutput.y += *(elem + 1) * fXW;
        vOutput.z += *(elem + 2) * fXW;
    }
    if (isfinite3_safe(vOutput) && ( vOutput.x >= 0.f && vOutput.y >= 0.f && vOutput.z >= 0.f ) )
    {
        vOutput = max(vOutput, make_float3(0, 0, 0));
#ifdef __KERNEL_GPU__
        atomic_add_and_fetch_float(output + q_offset2, vOutput.x);
        atomic_add_and_fetch_float(output + q_offset2 + pass_stride, vOutput.y);
        atomic_add_and_fetch_float(output + q_offset2 + 2 * pass_stride, vOutput.z);
        atomic_add_and_fetch_float(output + q_offset2 + 3 * pass_stride, weight);
#else  //__KERNEL_GPU__
        *(output + q_offset2) += vOutput.x;
        *(output + q_offset2 + pass_stride) += vOutput.y;
        *(output + q_offset2 + 2 * pass_stride) += vOutput.z;
        *(output + q_offset2 + 3 * pass_stride) += weight;
#endif //__KERNEL_GPU__
    }
}




ccl_device_inline void kernel_filter_invert_gramian(int x, int y,
    int storage_stride,
    int buffer_stride,
    int pass_stride,
    const ccl_global float* ccl_restrict image,
    ccl_global int * rank,
    ccl_global float * XtWX,
    ccl_global float3 * XtWY,
    float* out_image)
{
#ifdef __KERNEL_GPU__
    const int stride = storage_stride;
#else
    const int stride = 1;
    (void)storage_stride;
#endif

    int idx = y     * buffer_stride + x;
    float3 final_image = make_float3(0, 0, 0);
    float3 mean_color = make_float3(0, 0, 0);
    int iMean = 0;

    if (XtWX[0] < DENOISE_MIN_WEIGHT)
    {
        if (image)
            final_image = make_float3(image[idx], image[idx + pass_stride], image[idx + 2 * pass_stride]);
        (*rank) = -1;
    }
    else
    {
        mean_color = XtWY[0] / XtWX[0];
        math_trimatrix_vec3_solve(XtWX, XtWY, (*rank) + 1, stride);
        iMean = 1;
    }

    /* The weighted average of pixel colors (essentially, the NLM-filtered image).
    * In case the solution of the linear model fails due to numerical issues,
    * fall back to this value. */
        
    if (out_image)
    {
        if ( iMean == 1 )
            final_image = isfinite3_safe(XtWY[0]) ? XtWY[0] : mean_color;
        final_image = max(final_image, make_float3(0, 0, 0));
        out_image[idx] = final_image.x;
        out_image[pass_stride + idx] = final_image.y;
        out_image[pass_stride * 2 + idx] = final_image.z;
    }
}

//{
//#ifdef __KERNEL_GPU__
//    const int stride = storage_stride;
//#else
//    const int stride = 1;
//    (void)storage_stride;
//#endif
//
//    int idx = y     * buffer_stride + x;
//    float3 final_color;
//    if (XtWX[0] < 1e-3f)
//    {
//        final_color = make_float3(image[idx], image[idx + pass_stride], image[idx + 2 * pass_stride]);
//    }
//    else
//    {
//        /* The weighted average of pixel colors (essentially, the NLM-filtered image).
//        * In case the solution of the linear model fails due to numerical issues,
//        * fall back to this value. */
//        float3 mean_color = XtWY[0] / XtWX[0];
//
//        math_trimatrix_vec3_solve(XtWX, XtWY, (*rank) + 1, stride);
//        final_color = max(isfinite3_safe(XtWY[0]) ? XtWY[0] : mean_color, make_float3(0.0f, 0.0f, 0.0f));
//    }
//
//    output[idx] = final_color.x;
//    output[idx + pass_stride] = final_color.y;
//    output[idx + 2 * pass_stride] = final_color.z;
//}


//ccl_device_inline void kernel_filter_finalize(int x, int y,
//                                              ccl_global float *buffer,
//                                              ccl_global int *rank,
//                                              int storage_stride,
//                                              ccl_global float *XtWX,
//                                              ccl_global float3 *XtWY,
//                                              int4 buffer_params,
////{{ robobeg: 2018-01-15
//                                              int denoising_data_offset,
////#ifdef __DENOISING_ENHANCE__
////                                              const ccl_global float *ccl_restrict pMin,
////                                              const ccl_global float *ccl_restrict pMax,
////                                              int buffer_stride,
////                                              int pass_stride,
////#endif __DENOISING_ENHANCE__
////}} robobeg: 2018-01-15
//                                              int sample)
//{
//#ifdef __KERNEL_GPU__
//	const int stride = storage_stride;
//#else
//	const int stride = 1;
//	(void) storage_stride;
//#endif
//
////{{ robobeg: 2018-01-15
//    ccl_global float *combined_buffer = buffer + (y*buffer_params.y + x + buffer_params.x)*buffer_params.z;
//    float3 final_color = make_float3(0, 0, 0);
////}} robobeg: 2018-01-15
//
//	if(XtWX[0] < 1e-3f)
//    {
//		/* There is not enough information to determine a denoised result.
//		 * As a fallback, keep the original value of the pixel. */
//        if (denoising_data_offset)
//        {
//            final_color.x = max( 0.f, combined_buffer[denoising_data_offset + 0] );
//            final_color.y = max(0.f, combined_buffer[denoising_data_offset + 1] );
//            final_color.z = max(0.f, combined_buffer[denoising_data_offset + 2] );
//        }
//	}
//    else
//    {
//	    /* The weighted average of pixel colors (essentially, the NLM-filtered image).
//	     * In case the solution of the linear model fails due to numerical issues,
//	     * fall back to this value. */
//	    float3 mean_color = XtWY[0]/XtWX[0];
//
//	    math_trimatrix_vec3_solve(XtWX, XtWY, (*rank)+1, stride);
//
//        final_color = XtWY[0];
//
//	    if(!isfinite3_safe(final_color)) 
//        {
//            final_color = mean_color;
//	    }
//        /* Clamp pixel value to positive values. */
////#ifdef __DENOISING_ENHANCE__
////        if (pMin && pMax)
////        {
////            int offset = y     * buffer_stride + x;
////            final_color = clamp(final_color, filter_get_color(pMin + offset, 0, pass_stride), filter_get_color(pMax + offset, 0, pass_stride));
////        }
////        else
////#endif __DENOISING_ENHANCE__ 
//        {
//            final_color = max(final_color, make_float3(0.0f, 0.0f, 0.0f));
//        }
//
//	    //ccl_global float *combined_buffer = buffer + (y*buffer_params.y + x + buffer_params.x)*buffer_params.z;
//	    final_color *= sample;
//    }
//
//	//if(buffer_params.w) 
//    if ( buffer_params.w >= 0 )
//    {
//        final_color.x += max(0.f, combined_buffer[buffer_params.w + 0] );
//        final_color.y += max(0.f, combined_buffer[buffer_params.w + 1] );
//        final_color.z += max(0.f, combined_buffer[buffer_params.w + 2] );
//	}
//	combined_buffer[0] = final_color.x;
//	combined_buffer[1] = final_color.y;
//	combined_buffer[2] = final_color.z;
//}

CCL_NAMESPACE_END
