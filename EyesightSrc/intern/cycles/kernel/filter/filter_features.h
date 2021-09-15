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

#define ccl_get_feature(buffer, pass) (buffer)[(pass)*pass_stride]

/* Loop over the pixels in the range [low.x, high.x) x [low.y, high.y).
 * pixel_buffer always points to the current pixel in the first pass. */
 //{{ robobeg: 2018-05-30
//#define FOR_PIXEL_WINDOW  pixel_buffer = buffer + low.y*buffer_w + low.x; \
//                             for(pixel.y = low.y; pixel.y < high.y; pixel.y++) { \
//                                 for(pixel.x = low.x; pixel.x < high.x; pixel.x++, pixel_buffer++) {
//
//
//#define END_FOR_PIXEL_WINDOW     } \
//                                 pixel_buffer += buffer_w - (high.x - low.x); \
//                                                          }

#define FOR_PIXEL_WINDOW    for(pixel.z = 0; pixel.z < num_frames; pixel.z++ )  { \
                                pixel_buffer = buffer + pixel.z*frame_stride + low.y*buffer_w + low.x; \
                                for(pixel.y = low.y; pixel.y < high.y; pixel.y++) { \
                                    for(pixel.x = low.x; pixel.x < high.x; pixel.x++, pixel_buffer++) {


#define END_FOR_PIXEL_WINDOW        } \
                                    pixel_buffer += buffer_w - (high.x - low.x); \
                                } \
                            }


 //}} robobeg: 2018-05-30

 ccl_device_inline void filter_get_features(
 //{{ robobeg: 2018-05-30
                                           //int2 pixel,
                                           int3 pixel,
//}} robobeg: 2018-05-30
                                           const ccl_global float *ccl_restrict buffer,
                                           float *features,
                                           const float *ccl_restrict mean,
                                           int n,
                                           int pass_stride)
{
	features[0] = pixel.x;
	features[1] = pixel.y;
//{{ robobeg: 2018-05-30
    features[2] = pixel.z;
    //for (int i = 2; i < n; i++ )
    //    features[i] = ccl_get_feature(buffer, i-2);
    for (int i = 3; i < n; i++)
        features[i] = ccl_get_feature(buffer, i - 3);
//}} robobeg: 2018-05-30
	if(mean) {
		for(int i = 0; i < n; i++)
			features[i] -= mean[i];
	}
}

ccl_device_inline void filter_get_feature_scales(
//{{ robobeg: 2018-05-30
                                                //int2 pixel,
                                                int3 pixel,
//}} robobeg: 2018-05-30
                                                 const ccl_global float *ccl_restrict buffer,
                                                 float *scales,
                                                 const float *ccl_restrict mean,
                                                 int n,
                                                 int pass_stride)
{
	scales[0] = fabsf(pixel.x - mean[0]);
	scales[1] = fabsf(pixel.y - mean[1]);
//{{ robobeg: 2018-05-30
    scales[2] = fabsf(pixel.z - mean[2]);

//{{ robobeg: 2018-03-09
////{{ robobeg: 2018-01-15
//	//scales[2] = fabsf(fabsf(ccl_get_feature(buffer, 0)) - mean[2]);
//    scales[2] = fabsf(ccl_get_feature(buffer, 0) - mean[2]);
////}} robobeg: 2018-01-15
//	scales[3] = len_squared(make_float3(ccl_get_feature(buffer, 1) - mean[3],
//	                                    ccl_get_feature(buffer, 2) - mean[4],
//	                                    ccl_get_feature(buffer, 3) - mean[5]));
//	scales[4] = fabsf(ccl_get_feature(buffer, 4) - mean[6]);
//	scales[5] = len_squared(make_float3(ccl_get_feature(buffer, 5) - mean[7],
//	                                    ccl_get_feature(buffer, 6) - mean[8],
//	                                    ccl_get_feature(buffer, 7) - mean[9]));

    scales[3 + DENOISING_BUFFER_DEPTH_FEATURE] = fabsf(ccl_get_feature(buffer, DENOISING_BUFFER_DEPTH_FEATURE) - mean[3 + DENOISING_BUFFER_DEPTH_FEATURE]);
    scales[3 + DENOISING_BUFFER_NORMAL_FEATURE] = len_squared(make_float3(ccl_get_feature(buffer, DENOISING_BUFFER_NORMAL_FEATURE) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE],
        ccl_get_feature(buffer, DENOISING_BUFFER_NORMAL_FEATURE + 1) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE+1],
        ccl_get_feature(buffer, DENOISING_BUFFER_NORMAL_FEATURE + 2) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE+2]));
    scales[3 + DENOISING_BUFFER_ALBEDO_FEATURE] = len_squared(make_float3(ccl_get_feature(buffer, DENOISING_BUFFER_ALBEDO_FEATURE) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE],
        ccl_get_feature(buffer, DENOISING_BUFFER_ALBEDO_FEATURE + 1) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE+1],
        ccl_get_feature(buffer, DENOISING_BUFFER_ALBEDO_FEATURE + 2) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE+2]));

    //scales[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE] = fabsf(ccl_get_feature(buffer, DENOISING_BUFFER_TRANSMISSION_FEATURE) - mean[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE]);
    //if (n >= 2 + DENOISING_BUFFER_SHADOW_FEATURE + 1 )
    //    scales[2 + DENOISING_BUFFER_SHADOW_FEATURE] = fabsf(ccl_get_feature(buffer, DENOISING_BUFFER_SHADOW_FEATURE) - mean[2 + DENOISING_BUFFER_SHADOW_FEATURE]);


//}} robobeg: 2018-05-30
}

ccl_device_inline void filter_calculate_scale(float *scale, int n)
{
//{{ robobeg: 2018-03-09
	//scale[0] = 1.0f/max(scale[0], 0.01f);
	//scale[1] = 1.0f/max(scale[1], 0.01f);
	//scale[2] = 1.0f/max(scale[2], 0.01f);
	//scale[6] = 1.0f/max(scale[4], 0.01f);
	//scale[7] = scale[8] = scale[9] = 1.0f/max(sqrtf(scale[5]), 0.01f);
	//scale[3] = scale[4] = scale[5] = 1.0f/max(sqrtf(scale[3]), 0.01f);
    scale[0] = 1.0f / max(scale[0], 0.01f);
    scale[1] = 1.0f / max(scale[1], 0.01f);
    scale[2] = 1.0f / max(scale[2], 0.01f);
    scale[3 + DENOISING_BUFFER_DEPTH_FEATURE] = 1.0f / max(scale[3 + DENOISING_BUFFER_DEPTH_FEATURE], 0.01f);
    scale[3 + DENOISING_BUFFER_NORMAL_FEATURE] = scale[3 + DENOISING_BUFFER_NORMAL_FEATURE + 1] = scale[3 + DENOISING_BUFFER_NORMAL_FEATURE + 2] = 1.0f / max(sqrtf(scale[3 + DENOISING_BUFFER_NORMAL_FEATURE]), 0.01f);
    scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE] = scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE + 1] = scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE + 2] = 1.0f / max(sqrtf(scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE]), 0.01f);
//#ifdef __DENOISING_ENHANCE__
    //scale[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE] = 1.0f / max(scale[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE], 0.01f);
//#endif __DENOISING_ENHANCE__
//}} robobeg: 2018-03-09
    //if (n >= 2 + DENOISING_BUFFER_SHADOW_FEATURE + 1)
    //    scale[2 + DENOISING_BUFFER_SHADOW_FEATURE] = 1.0f / max(scale[2 + DENOISING_BUFFER_SHADOW_FEATURE], 0.01f);
}

//{{ robobeg: 2018-01-15
//ccl_device_inline float3 filter_get_color(const ccl_global float *ccl_restrict buffer,
//                                          int pass_stride)
//{
//	return make_float3(ccl_get_feature(buffer, 8), ccl_get_feature(buffer, 9), ccl_get_feature(buffer, 10));
//}
//ccl_device_inline float3 filter_get_color(const ccl_global float *ccl_restrict buffer,
//    int offset, int pass_stride)
//{
//    return make_float3(ccl_get_feature(buffer, offset), ccl_get_feature(buffer, offset + 1), ccl_get_feature(buffer, offset+2));
//}
//}} robobeg: 2018-01-15

ccl_device_inline void design_row_add(float *design_row,
                                      int rank,
                                      int n,
                                      const ccl_global float *ccl_restrict transform,
                                      int stride,
                                      int row,
                                      float feature)
{
	for(int i = 0; i < rank; i++) {
        design_row[1 + i] += transform[(row*n + i)*stride] * feature;
	}
}

/* Fill the design row. */
ccl_device_inline void filter_get_design_row_transform(
//{{ robobeg: 2018-05-31    
                                                       //int2 p_pixel,
                                                       int3 p_pixel,
//}} robobeg: 2018-05-31    
                                                       const ccl_global float *ccl_restrict p_buffer,
//{{ robobeg: 2018-05-31
                                                       //int2 q_pixel,
                                                       int3 q_pixel,
//}} robobeg: 2018-05-31
                                                       const ccl_global float *ccl_restrict q_buffer,
                                                       int pass_stride,
                                                       int rank,
                                                       int n,
                                                       float *design_row,
                                                       const ccl_global float *ccl_restrict transform,
                                                       int stride)
{
	design_row[0] = 1.0f;
	math_vector_zero(design_row+1, rank);
	design_row_add(design_row, rank, n, transform, stride, 0, q_pixel.x - p_pixel.x);
    design_row_add(design_row, rank, n, transform, stride, 1, q_pixel.y - p_pixel.y);
//{{ robobeg: 2018-05-31
    design_row_add(design_row, rank, n, transform, stride, 2, q_pixel.z - p_pixel.z);
//}} robobeg: 2018-05-31

//{{ robobeg: 2018-05-31
    //for (int i = 2; i < n; i++ )
        //design_row_add(design_row, rank, n, transform, stride, i, ccl_get_feature(q_buffer, i-2) - ccl_get_feature(p_buffer, i-2));
    for (int i = 3; i < n; i++)
        design_row_add(design_row, rank, n, transform, stride, i, ccl_get_feature(q_buffer, i - 3) - ccl_get_feature(p_buffer, i - 3));
//}} robobeg: 2018-05-31
}

CCL_NAMESPACE_END
