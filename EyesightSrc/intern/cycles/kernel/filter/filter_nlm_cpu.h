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

//#ifdef __DENOISING_ENHANCE__

//ccl_device_inline void kernel_filter_calc_min_max(int dx, int dy,
//ccl_global float *image,
//ccl_global float *image_min,
//ccl_global float *image_max,
//int4 rect,
//int stride)
//{
//    for (int y = rect.y; y < rect.w; y++) 
//    {
//        for (int x = rect.x; x < rect.z; x++) 
//        {
//            atomic_fetch_and_update_min_float(&image_min[y*stride + x], image[(y + dy)*stride + (x + dx)]);
//            atomic_fetch_and_update_max_float(&image_max[y*stride + x], image[(y + dy)*stride + (x + dx)]);
//        }
//    }
//}

ccl_device_inline void kernel_filter_nlm_calc_difference(int dx, int dy,
const float *ccl_restrict weight_image,
const float *ccl_restrict variance_image,
float *difference_image,
int4 rect,
int stride,
float a,
float k_2,
float clamp_difference
)
{
    for(int y = rect.y; y < rect.w; y++) {
        for(int x = rect.x; x < rect.z; x++) {
            float diff = 0.0f;
            float cdiff = weight_image[y*stride + x] - weight_image[(y+dy)*stride + (x+dx)];
            //{{ robobeg: 2018-01-15
            //float pvar = variance_image[c*channel_offset + y*w+x];
            //float qvar = variance_image[c*channel_offset + (y+dy)*w+(x+dx)];
            float pvar = variance_image[y*stride + x];
            float qvar = variance_image[(y + dy)*stride + (x + dx)];
            //}} robobeg: 2018-01-15
            //{{ robobeg: 2018-01-15
            //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
            diff += max(0.f,(cdiff*cdiff - a * (pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar)));
            //}} robobeg: 2018-01-15
//{{ robobeg: 2018-03-20
            //difference_image[y*stride + x] = diff;
            difference_image[y*stride + x] = (clamp_difference > 0.f) ? min(diff, clamp_difference) : diff;
//}} robobeg: 2018-03-20
        }
    }
}
ccl_device_inline void kernel_filter_temporal_nlm_calc_color_difference(int dx, int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    const float *ccl_restrict weight_image,
    const float *ccl_restrict variance_image,
    float *difference_image,
    int4 rect,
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
    if (clamp_difference > 0.f)
    {
        float dt = (frame - temporal_radius)*temporal_factor;
        clamp_difference *= sqrtf(dx*dx + dy*dy + dt*dt);
    }
    for(int y = rect.y; y < rect.w; y++) {
        for(int x = rect.x; x < rect.z; x++) {
            float3 coDiff;
            for (int c = 0; c < 3; c++) {
                float cdiff = weight_image[temporal_radius * frame_stride + c*pass_stride + y*stride + x]
                    - weight_image[frame * frame_stride + c*pass_stride + (y + dy)*stride + (x + dx)];
                //{{ robobeg: 2018-01-15
                //float pvar = variance_image[c*pass_stride + y*w+x];
                //float qvar = variance_image[c*pass_stride + (y+dy)*w+(x+dx)];
                float pvar = variance_image[temporal_radius * frame_stride + c*pass_stride + y*stride + x];
                float qvar = variance_image[frame * frame_stride + c*pass_stride + (y + dy)*stride + (x + dx)];
                //}} robobeg: 2018-01-15
                //{{ robobeg: 2018-01-15
                //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
                coDiff[c] = max(0.f, (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)));
                //}} robobeg: 2018-01-15
            }
//{{ robobeg: 2018-03-20
                //difference_image[y*stride + x] = linear_rgb_to_gray(coDiff);
            float L = linear_rgb_to_float(coDiff, color_weighting);
            difference_image[y*stride + x] = (clamp_difference > 0.f) ? min(L, clamp_difference) : L;
//}} robobeg: 2018-03-20
        }
    }
}
//#else  __DENOISING_ENHANCE__
//ccl_device_inline void kernel_filter_nlm_calc_difference(int dx, int dy,
//                                                         const float *ccl_restrict weight_image,
//                                                         const float *ccl_restrict variance_image,
//                                                         float *difference_image,
//                                                         int4 rect,
//                                                         int stride,
//                                                         int channel_offset,
//                                                         float a,
//                                                         float k_2)
//{
//	for(int y = rect.y; y < rect.w; y++) {
//		for(int x = rect.x; x < rect.z; x++) {
//			float diff = 0.0f;
//			int numChannels = channel_offset? 3 : 1;
//			for(int c = 0; c < numChannels; c++) {
//				float cdiff = weight_image[c*channel_offset + y*stride + x] - weight_image[c*channel_offset + (y+dy)*stride + (x+dx)];
////{{ robobeg: 2018-01-15
//				//float pvar = variance_image[c*channel_offset + y*w+x];
//				//float qvar = variance_image[c*channel_offset + (y+dy)*w+(x+dx)];
//				float pvar = fabsf(variance_image[c*channel_offset + y*stride + x]);
//				float qvar = fabsf(variance_image[c*channel_offset + (y+dy)*stride + (x+dx)]);
////}} robobeg: 2018-01-15
////{{ robobeg: 2018-01-15
//				//diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
//				diff += max(0.f,(cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar)));
////}} robobeg: 2018-01-15
//			}
//			if(numChannels > 1) {
//				diff *= 1.0f/numChannels;
//			}
//			difference_image[y*stride + x] = diff;
//		}
//	}
//}
//#endif  __DENOISING_ENHANCE__

#ifdef __DENOISING_ENHANCE_DOF__

ccl_device void kernel_filter_blur_feature_var_vertical(const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];

    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            int table = clamp((int)((sigma_base + dof * dof_image[y*stride + x]) * fInvSigmaStep), 0, iNumTables - 1);
            int f = __float_as_int(filter[2 + 2 * table + 1]);
            const float *ccl_restrict filter_offset = filter + __float_as_int(filter[2 + 2 * table]) + f;

            const int low = max(rect.y, y - f);
            const int high = min(rect.w, y + f + 1);

            float fweight;
            float sum_fweight = 0.f;
            float sum_mean = 0.0f;
            float sum_variance = 0.f;

            for (int y1 = low; y1 < high; y1++)
            {
                fweight = filter_offset[y1 - y];
                sum_fweight += fweight;
                sum_mean += mean[y1*stride + x] * fweight;
                sum_variance += variance[y1*stride + x] * fweight;
            }
            sum_mean *= 1.f / sum_fweight;
            sum_variance *= 1.f / sum_fweight;
            blurred_mean[y*stride + x] = sum_mean;
            blurred_variance[y*stride + x] = sum_variance;
        }
    }
}

ccl_device void kernel_filter_blur_feature_var_horizontal(const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];

    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            int table = clamp((int)((sigma_base + dof * dof_image[y*stride + x]) * fInvSigmaStep), 0, iNumTables - 1);
            int f = __float_as_int(filter[2 + 2 * table + 1]);
            const float *ccl_restrict filter_offset = filter + __float_as_int(filter[2 + 2 * table]) + f;

            const int low = max(rect.x, x - f);
            const int high = min(rect.z, x + f + 1);

            float fweight;
            float sum_fweight = 0.f;
            float sum_mean = 0.0f;
            float sum_variance = 0.f;

            for (int x1 = low; x1 < high; x1++)
            {
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum_mean += mean[y*stride + x1] * fweight;
                sum_variance += variance[y*stride + x1] * fweight;
            }
            sum_mean *= 1.f / sum_fweight;
            sum_variance *= 1.f / sum_fweight;
            blurred_mean[y*stride + x] = sum_mean;
            blurred_variance[y*stride + x] = sum_variance;
        }
    }
}

ccl_device void kernel_filter_blur_color_feature_var_vertical(const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, int pass_stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];

    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            int table = clamp((int)((sigma_base + dof * dof_image[y*stride + x]) * fInvSigmaStep), 0, iNumTables - 1);
            int f = __float_as_int(filter[2 + 2 * table + 1]);
            const float *ccl_restrict filter_offset = filter + __float_as_int(filter[2 + 2 * table]) + f;

            const int low = max(rect.y, y - f);
            const int high = min(rect.w, y + f + 1);

            float fweight;
            float sum_fweight = 0.f;
            float sum_mean0 = 0.0f;
            float sum_mean1 = 0.0f;
            float sum_mean2 = 0.0f;
            float sum_variance0 = 0.f;
            float sum_variance1 = 0.f;
            float sum_variance2 = 0.f;

            for (int y1 = low; y1 < high; y1++)
            {
                fweight = filter_offset[y1 - y];
                sum_fweight += fweight;
                sum_mean0 += mean[y1*stride + x] * fweight;
                sum_mean1 += mean[y1*stride + x + pass_stride] * fweight;
                sum_mean2 += mean[y1*stride + x + pass_stride * 2] * fweight;
                sum_variance0 += variance[y1*stride + x] * fweight;
                sum_variance1 += variance[y1*stride + x + pass_stride] * fweight;
                sum_variance2 += variance[y1*stride + x + pass_stride * 2] * fweight;
            }
            sum_mean0 *= 1.f / sum_fweight;
            sum_mean1 *= 1.f / sum_fweight;
            sum_mean2 *= 1.f / sum_fweight;
            sum_variance0 *= 1.f / sum_fweight;
            sum_variance1 *= 1.f / sum_fweight;
            sum_variance2 *= 1.f / sum_fweight;
            blurred_mean[y*stride + x] = sum_mean0;
            blurred_mean[y*stride + x + pass_stride] = sum_mean1;
            blurred_mean[y*stride + x + pass_stride * 2] = sum_mean2;
            blurred_variance[y*stride + x] = sum_variance0;
            blurred_variance[y*stride + x + pass_stride] = sum_variance1;
            blurred_variance[y*stride + x + pass_stride * 2] = sum_variance2;
        }
    }
}

ccl_device void kernel_filter_blur_color_feature_var_horizontal(const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, int pass_stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];

    for (int y = rect.y; y < rect.w; y++)
    {
        for (int x = rect.x; x < rect.z; x++)
        {
            int table = clamp((int)((sigma_base + dof * dof_image[y*stride + x]) * fInvSigmaStep), 0, iNumTables - 1);
            int f = __float_as_int(filter[2 + 2 * table + 1]);
            const float *ccl_restrict filter_offset = filter + __float_as_int(filter[2 + 2 * table]) + f;

            const int low = max(rect.x, x - f);
            const int high = min(rect.z, x + f + 1);

            float fweight;
            float sum_fweight = 0.f;
            float sum_mean0 = 0.0f;
            float sum_mean1 = 0.0f;
            float sum_mean2 = 0.0f;
            float sum_variance0 = 0.f;
            float sum_variance1 = 0.f;
            float sum_variance2 = 0.f;

            for (int x1 = low; x1 < high; x1++)
            {
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum_mean0 += mean[y*stride + x1] * fweight;
                sum_mean1 += mean[y*stride + x1 + pass_stride] * fweight;
                sum_mean2 += mean[y*stride + x1 + pass_stride * 2] * fweight;
                sum_variance0 += variance[y*stride + x1] * fweight;
                sum_variance1 += variance[y*stride + x1 + pass_stride] * fweight;
                sum_variance2 += variance[y*stride + x1 + pass_stride * 2] * fweight;
            }
            sum_mean0 *= 1.f / sum_fweight;
            sum_mean1 *= 1.f / sum_fweight;
            sum_mean2 *= 1.f / sum_fweight;
            sum_variance0 *= 1.f / sum_fweight;
            sum_variance1 *= 1.f / sum_fweight;
            sum_variance2 *= 1.f / sum_fweight;
            blurred_mean[y*stride + x] = sum_mean0;
            blurred_mean[y*stride + x + pass_stride] = sum_mean1;
            blurred_mean[y*stride + x + pass_stride * 2] = sum_mean2;
            blurred_variance[y*stride + x] = sum_variance0;
            blurred_variance[y*stride + x + pass_stride] = sum_variance1;
            blurred_variance[y*stride + x + pass_stride * 2] = sum_variance2;
        }
    }
}

#endif __DENOISING_ENHANCE_DOF__


#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_blur(
    int dx,
    int dy,
    const float *ccl_restrict difference_image,
    float* out_image,
    int4 rect,
    int stride,
	int f,
    const float *ccl_restrict filter_begin
    )
{
	const float *ccl_restrict filter_offset = filter_begin + f;

    for (int x = rect.x; x < rect.z; x++)
    {
        for (int y = rect.y; y < rect.w; y++)
        {
            out_image[y*stride + x] = 0.0f;

            const int low = max(rect.y, y - f);
            const int high = min(rect.w, y + f + 1);
            //#ifdef __DENOISING_ENHANCE__
            float sum_fweight = 0.f;
            //#endif __DENOISING_ENHANCE__
            for (int y1 = low; y1 < high; y1++) 
            {
                float fweight = filter_offset[y1 - y];
                sum_fweight += fweight;
                out_image[y*stride + x] += difference_image[y1*stride + x] * fweight;
            }
            out_image[y*stride + x] *= (1.f / sum_fweight);
        }
    }
}

#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_blur(const float *ccl_restrict difference_image,
                                              float *out_image,
                                              int4 rect,
                                              int stride,
                                              int f
//#ifdef __DENOISING_ENHANCE__
                                              , const float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__
                                              )
{
	int aligned_lowx = rect.x / 4;
	int aligned_highx = (rect.z + 3) / 4;
	for(int y = rect.y; y < rect.w; y++) {
		const int low = max(rect.y, y-f);
		const int high = min(rect.w, y+f+1);
		for(int x = rect.x; x < rect.z; x++) {
			out_image[y*stride + x] = 0.0f;
		}
//#ifdef __DENOISING_ENHANCE__
        float sum_fweight = 0.f;
//#endif __DENOISING_ENHANCE__
		for(int y1 = low; y1 < high; y1++) {
//#ifdef __DENOISING_ENHANCE__
            float fweight = filter_offset[y1 - y];
            sum_fweight += fweight;
//#endif __DENOISING_ENHANCE__
			float4* out_image4 = (float4*)(out_image + y*stride);
			float4* difference_image4 = (float4*)(difference_image + y1*stride);
			for(int x = aligned_lowx; x < aligned_highx; x++) {
//#ifdef __DENOISING_ENHANCE__
                out_image4[x] += difference_image4[x] * fweight;
//#else  __DENOISING_ENHANCE__
//				out_image4[x] += difference_image4[x];
//#endif  __DENOISING_ENHANCE__
			}
		}
//#ifdef __DENOISING_ENHANCE__
        sum_fweight = 1.f / sum_fweight;
//#endif __DENOISING_ENHANCE__
		for(int x = rect.x; x < rect.z; x++) {
//#ifdef __DENOISING_ENHANCE__
            out_image[y*stride + x] *= sum_fweight;
//#else  __DENOISING_ENHANCE__
//			out_image[y*stride + x] *= 1.0f/(high - low);
//#endif __DENOISING_ENHANCE__
		}
	}
}

#endif __DENOISING_ENHANCE_DOF__


#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_update_output(int dx, int dy,
    const float *ccl_restrict difference_image,
    const float *ccl_restrict image,
    float *out_image,
    float *accum_image,
    int4 rect,
    int stride,
    int f,
    //#ifdef __DENOISING_ENHANCE__
    const float  *ccl_restrict filter_begin
    //#endif __DENOISING_ENHANCE__                                                            
    )
{
	const float *ccl_restrict filter_offset = filter_begin + f;

    for(int y = rect.y; y < rect.w; y++) 
    {
        for(int x = rect.x; x < rect.z; x++) 
        {
            const int low = max(rect.x, x-f);
            const int high = min(rect.z, x+f+1);
            float sum = 0.0f;
            //#ifdef __DENOISING_ENHANCE__
            float fweight;
            float sum_fweight = 0.f;
            //#endif __DENOISING_ENHANCE__
            for(int x1 = low; x1 < high; x1++) 
            {
                //#ifdef __DENOISING_ENHANCE__
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum += difference_image[y*stride + x1] * fweight;
                //#else  __DENOISING_ENHANCE__
                //                sum += difference_image[y*stride + x1];
                //#endif __DENOISING_ENHANCE__
            }
            //#ifdef __DENOISING_ENHANCE__
            float weight = sum * (1.0f / sum_fweight);
            weight = safe_expf(-max(weight, 0.0f));
            //#else  __DENOISING_ENHANCE__
            //            float weight = sum * (1.0f / (high - low));
            //#endif __DENOISING_ENHANCE__
            //{{ robobeg: 2018-03-20
            if (dx == 0 && dy == 0)
                weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
            //}} robobeg: 2018-03-20

            if (accum_image)
                accum_image[y*stride + x] += weight;
            if (out_image)
                out_image[y*stride + x] += weight*image[(y+dy)*stride + (x+dx)];
        }
    }
}


#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_update_output(int dx, int dy,
                                                       const float *ccl_restrict difference_image,
                                                       const float *ccl_restrict image,
                                                       float *out_image,
                                                       float *accum_image,
                                                       int4 rect,
                                                       int stride,
                                                       int f
//#ifdef __DENOISING_ENHANCE__
                                                       , const float  *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__                                                            
                                                       )
{
	for(int y = rect.y; y < rect.w; y++) {
		for(int x = rect.x; x < rect.z; x++) {
			const int low = max(rect.x, x-f);
			const int high = min(rect.z, x+f+1);
			float sum = 0.0f;
//#ifdef __DENOISING_ENHANCE__
            float fweight;
            float sum_fweight = 0.f;
//#endif __DENOISING_ENHANCE__
			for(int x1 = low; x1 < high; x1++) 
            {
//#ifdef __DENOISING_ENHANCE__
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum += difference_image[y*stride + x1] * fweight;
//#else  __DENOISING_ENHANCE__
//                sum += difference_image[y*stride + x1];
//#endif __DENOISING_ENHANCE__
			}
//#ifdef __DENOISING_ENHANCE__
            float weight = sum * (1.0f / sum_fweight);
            weight = safe_expf(-max(weight, 0.0f));
//#else  __DENOISING_ENHANCE__
//            float weight = sum * (1.0f / (high - low));
//#endif __DENOISING_ENHANCE__
//{{ robobeg: 2018-03-20
            if (dx == 0 && dy == 0)
                weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
//}} robobeg: 2018-03-20

            if (accum_image)
			    accum_image[y*stride + x] += weight;
            if (out_image)
			    out_image[y*stride + x] += weight*image[(y+dy)*stride + (x+dx)];
		}
	}
}

#endif __DENOISING_ENHANCE_DOF__

//ccl_device_inline void kernel_filter_nlm_color_update_output(int dx, int dy,
//    const float *ccl_restrict difference_image,
//    const float *ccl_restrict image,
//    float *out_image,
//    float *accum_image,
//    int4 rect,
//    int stride,
//    int f,
//    //#ifdef __DENOISING_ENHANCE__
//    const float  *ccl_restrict filter_offset,
//    int pass_stride
//    //#endif __DENOISING_ENHANCE__                                                            
//    )
//{
//    for (int y = rect.y; y < rect.w; y++) {
//        for (int x = rect.x; x < rect.z; x++) {
//            const int low = max(rect.x, x - f);
//            const int high = min(rect.z, x + f + 1);
//            float sum = 0.0f;
//            //#ifdef __DENOISING_ENHANCE__
//            float fweight;
//            float sum_fweight = 0.f;
//            //#endif __DENOISING_ENHANCE__
//            for (int x1 = low; x1 < high; x1++)
//            {
//                //#ifdef __DENOISING_ENHANCE__
//                fweight = filter_offset[x1 - x];
//                sum_fweight += fweight;
//                sum += difference_image[y*stride + x1] * fweight;
//                //#else  __DENOISING_ENHANCE__
//                //                sum += difference_image[y*stride + x1];
//                //#endif __DENOISING_ENHANCE__
//            }
//            //#ifdef __DENOISING_ENHANCE__
//            float weight = sum * (1.0f / sum_fweight);
//            //#else  __DENOISING_ENHANCE__
//            //            float weight = sum * (1.0f / (high - low));
//            //#endif __DENOISING_ENHANCE__
//            //{{ robobeg: 2018-03-20
//            if (dx == 0 && dy == 0)
//                weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
//            //}} robobeg: 2018-03-20
//
//            if (accum_image)
//                accum_image[y*stride + x] += weight;
//            if (out_image)
//            {
//                out_image[y*stride + x] += weight*image[(y + dy)*stride + (x + dx)];
//                out_image[pass_stride + y*stride + x] += weight*image[pass_stride + (y + dy)*stride + (x + dx)];
//                out_image[2 * pass_stride + y*stride + x] += weight*image[2 * pass_stride + (y + dy)*stride + (x + dx)];
//            }
//        }
//    }
//}

#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_construct_gramian(int dx, int dy,
    //{{ robobeg: 2018-05-31
    int frame,
    //}} robobeg: 2018-05-31
    const ccl_global float *ccl_restrict image,
    const ccl_global float *ccl_restrict difference_image,
    ccl_global float * blur_difference,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    int *rank,
    float *XtWX,
    float3 *XtWY,
    int4 filter_window,
    int4 rect,
    int stride, 
    //{{ robobeg: 2018-05-31
    int temporal_radius,
    int frame_stride,
    //}} robobeg: 2018-05-31
    int f,
    //#ifdef __DENOISING_ENHANCE__
    const float *ccl_restrict filter_begin,
    //#endif __DENOISING_ENHANCE__  
    int pass_stride
    )
{
	const float *ccl_restrict filter_offset = filter_begin + f;

    int4 clip_area = rect_clip(rect, filter_window);
    /* fy and fy are in filter-window-relative coordinates, while x and y are in feature-window-relative coordinates. */
    for(int y = clip_area.y; y < clip_area.w; y++) 
    {
        for(int x = clip_area.x; x < clip_area.z; x++) 
        {
            const int low = max(rect.x, x-f);
            const int high = min(rect.z, x+f+1);
            float sum = 0.0f;
            //#ifdef __DENOISING_ENHANCE__
            float fweight;
            float sum_fweight = 0.f;
            //#endif __DENOISING_ENHANCE__
            for(int x1 = low; x1 < high; x1++)
            {
                //#ifdef __DENOISING_ENHANCE__
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum += difference_image[y*stride + x1] * fweight;
                //#else  __DENOISING_ENHANCE__
                //                sum += difference_image[y*stride + x1];
                //#endif __DENOISING_ENHANCE__
            }
            //#ifdef __DENOISING_ENHANCE__
            float weight = sum * (1.0f / sum_fweight);
            weight = safe_expf(-max(weight, 0.0f));
            //#else  __DENOISING_ENHANCE__
            //            float weight = sum * (1.0f / (high - low));
            //#endif __DENOISING_ENHANCE__
            //{{ robobeg: 2018-03-20
            if (dx == 0 && dy == 0)
                weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
            blur_difference[y*stride + x] = weight;
            //}} robobeg: 2018-03-20

            int storage_ofs = coord_to_local_index(filter_window, x, y);
            const float  *l_transform = transform + storage_ofs*TRANSFORM_SIZE;
            float  *l_XtWX = XtWX + storage_ofs*XTWX_SIZE;
            float3 *l_XtWY = XtWY + storage_ofs*XTWY_SIZE;
            int l_rank = *(rank + storage_ofs);

            kernel_filter_construct_gramian(x, y, 1,
                dx, dy,
                //{{ robobeg: 2018-05-31
                frame,
                //}} robobeg: 2018-05-31
                stride,
                //{{ robobeg: 2018-05-31
                temporal_radius,
                frame_stride,
                //}} robobeg: 2018-05-31
                pass_stride,
                image,
                //{{ robobeg: 2018-05-31
                //variance,
                //}} robobeg: 2018-05-31
                buffer,
                l_transform, l_rank,
                weight, l_XtWX, l_XtWY
                , 0
                );
        }
    }
}

#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_construct_gramian(int dx, int dy,
//{{ robobeg: 2018-05-31
                                                           int frame,
//}} robobeg: 2018-05-31
                                                           const ccl_global float *ccl_restrict image,
                                                           const ccl_global float *ccl_restrict difference_image,
                                                           ccl_global float * blur_difference,
                                                           const ccl_global float *ccl_restrict buffer,
                                                           float *transform,
                                                           int *rank,
                                                           float *XtWX,
                                                           float3 *XtWY,
                                                           int4 filter_window,
                                                           int4 rect,
                                                           int stride, 
//{{ robobeg: 2018-05-31
                                                           int temporal_radius,
                                                           int frame_stride,
//}} robobeg: 2018-05-31
                                                           int f,
//#ifdef __DENOISING_ENHANCE__
                                                           const float *ccl_restrict filter,
//#endif __DENOISING_ENHANCE__  
                                                           int pass_stride
                                                           )
{
	int4 clip_area = rect_clip(rect, filter_window);
	/* fy and fy are in filter-window-relative coordinates, while x and y are in feature-window-relative coordinates. */
	for(int y = clip_area.y; y < clip_area.w; y++) {
		for(int x = clip_area.x; x < clip_area.z; x++) {
			const int low = max(rect.x, x-f);
			const int high = min(rect.z, x+f+1);
			float sum = 0.0f;
//#ifdef __DENOISING_ENHANCE__
            float fweight;
            float sum_fweight = 0.f;
//#endif __DENOISING_ENHANCE__
			for(int x1 = low; x1 < high; x1++)
            {
//#ifdef __DENOISING_ENHANCE__
                fweight = filter_offset[x1 - x];
                sum_fweight += fweight;
                sum += difference_image[y*stride + x1] * fweight;
//#else  __DENOISING_ENHANCE__
//                sum += difference_image[y*stride + x1];
//#endif __DENOISING_ENHANCE__
			}
//#ifdef __DENOISING_ENHANCE__
            float weight = sum * (1.0f / sum_fweight);
            weight = safe_expf(-max(weight, 0.0f));
//#else  __DENOISING_ENHANCE__
//            float weight = sum * (1.0f / (high - low));
//#endif __DENOISING_ENHANCE__
//{{ robobeg: 2018-03-20
            if (dx == 0 && dy == 0)
                weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
            blur_difference[y*stride + x] = weight;
//}} robobeg: 2018-03-20

			int storage_ofs = coord_to_local_index(filter_window, x, y);
			float  *l_transform = transform + storage_ofs*TRANSFORM_SIZE;
			float  *l_XtWX = XtWX + storage_ofs*XTWX_SIZE;
			float3 *l_XtWY = XtWY + storage_ofs*XTWY_SIZE;
            int l_rank = *(rank + storage_ofs);

			kernel_filter_construct_gramian(x, y, 1,
			                                dx, dy,
//{{ robobeg: 2018-05-31
                                            frame,
//}} robobeg: 2018-05-31
			                                stride,
//{{ robobeg: 2018-05-31
                                            temporal_radius,
                                            frame_stride,
//}} robobeg: 2018-05-31
			                                pass_stride,
                                            image,
//{{ robobeg: 2018-05-31
                                            //variance,
//}} robobeg: 2018-05-31
                                            buffer,
                                            l_transform, l_rank,
			                                weight, l_XtWX, l_XtWY
                                            , 0
                                            );
		}
	}
}

#endif __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_accum_inverted_gramian(int dx, int dy,
//{{ robobeg: 2018-05-31
    int     frame,
//}} robobeg: 2018-05-31
    const ccl_global float *ccl_restrict difference_image,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    ccl_global int *rank,
    const ccl_global float3 *ccl_restrict XtWY,
    ccl_global float *out_image,

    int4 filter_window,
    int4 rect,
    int stride, 
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int final_temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    //#ifdef __DENOISING_ENHANCE__
    //#endif __DENOISING_ENHANCE__  
    int pass_stride
    )
{
    int4 clip_area = rect_clip(rect, filter_window);
    /* fy and fy are in filter-window-relative coordinates, while x and y are in feature-window-relative coordinates. */
    for (int y = clip_area.y; y < clip_area.w; y++) {
        for (int x = clip_area.x; x < clip_area.z; x++) {

            float weight = difference_image[y*stride + x];

            int storage_ofs = coord_to_local_index(filter_window, x, y);
            const ccl_global float *ccl_restrict l_transform = transform + storage_ofs*TRANSFORM_SIZE;
            const ccl_global float3 *ccl_restrict l_XtWY = XtWY + storage_ofs*XTWY_SIZE;
            int l_rank = *(rank + storage_ofs);

            kernel_filter_accum_inverted_gramian(x, y, 1,
                dx, dy,
//{{ robobeg: 2018-05-31
                frame,
//}} robobeg: 2018-05-31
                stride,
//{{ robobeg: 2018-05-31
                temporal_radius,
                final_temporal_radius,
                frame_stride,
//}} robobeg: 2018-05-31
                pass_stride,
                buffer,
                l_transform, l_rank,
                weight, l_XtWY,
                out_image,
                0);
        }
    }
}

ccl_device_inline void kernel_filter_nlm_normalize(float *out_image,
                                                   const float *ccl_restrict accum_image,
                                                   int4 rect,
                                                   int w)
{
	for(int y = rect.y; y < rect.w; y++) {
		for(int x = rect.x; x < rect.z; x++) {
			out_image[y*w+x] /= accum_image[y*w+x];
		}
	}
}

//ccl_device_inline void kernel_filter_nlm_color_normalize(
//    const ccl_global float *ccl_restrict ref_image,
//    ccl_global float *out_image,
//    const ccl_global float *ccl_restrict accum_image,
//    int4 local_rect,
//    int stride,
//    int pass_stride)
//{
//    for (int y = local_rect.y; y < local_rect.w; y++)
//    {
//        for (int x = local_rect.x; x < local_rect.z; x++)
//        {
//            int offset = y*stride + x;
//            float fInvAccum = accum_image[offset];
//            if (fInvAccum <= 1e-8f)
//            {
//                if (ref_image)
//                {
//                    out_image[offset] = ref_image[offset];
//                    out_image[pass_stride + offset] = ref_image[pass_stride+offset];
//                    out_image[2 * pass_stride + offset] = ref_image[2*pass_stride + offset];
//                }
//            }
//            else
//            {
//                fInvAccum = 1.f / fInvAccum;
//                out_image[offset] = max(out_image[offset] * fInvAccum, 0.f);
//                out_image[pass_stride + offset] = max(out_image[pass_stride + offset] * fInvAccum, 0.f);
//                out_image[2 * pass_stride + offset] = max(out_image[2 * pass_stride + offset] * fInvAccum, 0.f);
//            }
//        }
//    }
//}



CCL_NAMESPACE_END
