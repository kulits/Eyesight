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

#define ccl_get_feature_sse(pass) load_float4(buffer + (pass)*pass_stride)

/* Loop over the pixels in the range [low.x, high.x) x [low.y, high.y), 4 at a time.
 * pixel_buffer always points to the first of the 4 current pixel in the first pass.
 * x4 and y4 contain the coordinates of the four pixels, active_pixels contains a mask that's set for all pixels within the window. */

 //{{ robobeg: 2018-05-30
 //#define FOR_PIXEL_WINDOW_SSE     pixel_buffer = buffer + low.y*buffer_w + low.x; \
 //                                 for(pixel.y = low.y; pixel.y < high.y; pixel.y++) { \
 //                                     float4 y4 = make_float4(pixel.y); \
 //                                     for(pixel.x = low.x; pixel.x < high.x; pixel.x += 4, pixel_buffer += 4) { \
 //                                         float4 x4 = make_float4(pixel.x) + make_float4(0.0f, 1.0f, 2.0f, 3.0f); \
 //                                         int4 active_pixels = x4 < make_float4(high.x);

#define FOR_PIXEL_WINDOW_SSE     for(frame = 0; frame < num_frames; frame++ ) { \
                                     float4 frame4 = make_float4(frame); \
                                     pixel_buffer = buffer + frame*frame_stride + low.y*buffer_w + low.x; \
                                     for(pixel.y = low.y; pixel.y < high.y; pixel.y++) { \
                                         float4 y4 = make_float4(pixel.y); \
                                         for(pixel.x = low.x; pixel.x < high.x; pixel.x += 4, pixel_buffer += 4) { \
                                             float4 x4 = make_float4(pixel.x) + make_float4(0.0f, 1.0f, 2.0f, 3.0f); \
                                             int4 active_pixels = x4 < make_float4(high.x);

#define END_FOR_PIXEL_WINDOW_SSE         } \
                                         pixel_buffer += buffer_w - (pixel.x - low.x); \
                                    } \
                                }

//}} robobeg: 2018-05-30




ccl_device_inline void filter_get_features_sse(float4 x, float4 y,
//{{ robobeg: 2018-05-30
                                               float4 frame,
//}} robobeg: 2018-05-30
                                               int4 active_pixels,
                                               const float *ccl_restrict buffer,
                                               float4 *features,
                                               const float4 *ccl_restrict mean,
                                               int n,
                                               int pass_stride)
{
	features[0] = x;
	features[1] = y;
//{{ robobeg: 2018-05-30
    features[2] = frame;
    //for (int i = 2; i < n; i++)
    //    features[i] = ccl_get_feature_sse(i - 2);
    for (int i = 3; i < n; i++)
        features[i] = ccl_get_feature_sse(i - 3);
//}} robobeg: 2018-05-30
    if (mean) {
        for (int i = 0; i < n; i++)
            features[i] = features[i] - mean[i];
    }
	for(int i = 0; i < n; i++)
		features[i] = mask(active_pixels, features[i]);
}

ccl_device_inline void filter_get_feature_scales_sse(float4 x, float4 y,
//{{ robobeg: 2018-05-30
    float4 frame,
//}} robobeg: 2018-05-30
                                                     int4 active_pixels,
                                                     const float *ccl_restrict buffer,
                                                     float4 *scales,
                                                     const float4 *ccl_restrict mean,
                                                     int n,
                                                     int pass_stride)
{
	scales[0] = fabs(x - mean[0]);
	scales[1] = fabs(y - mean[1]);
//{{ robobeg: 2018-05-31
    scales[2] = fabs(frame - mean[2]);
//}} robobeg: 2018-05-31

    //{{ robobeg: 2018-01-22	
    //	scales[2] = fabs(fabs(ccl_get_feature_sse(0)) - mean[2]);
    scales[3 + DENOISING_BUFFER_DEPTH_FEATURE] = fabs(ccl_get_feature_sse(DENOISING_BUFFER_DEPTH_FEATURE) - mean[3 + DENOISING_BUFFER_DEPTH_FEATURE]);
    //}} robobeg: 2018-01-22	
    scales[3 + DENOISING_BUFFER_NORMAL_FEATURE] = sqr(ccl_get_feature_sse(DENOISING_BUFFER_NORMAL_FEATURE) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE]) +
        sqr(ccl_get_feature_sse(DENOISING_BUFFER_NORMAL_FEATURE + 1) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE+1]) +
        sqr(ccl_get_feature_sse(DENOISING_BUFFER_NORMAL_FEATURE + 2) - mean[3 + DENOISING_BUFFER_NORMAL_FEATURE+2]);

    scales[3 + DENOISING_BUFFER_ALBEDO_FEATURE] = sqr(ccl_get_feature_sse(DENOISING_BUFFER_ALBEDO_FEATURE) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE]) +
        sqr(ccl_get_feature_sse(DENOISING_BUFFER_ALBEDO_FEATURE + 1) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE+1]) +
        sqr(ccl_get_feature_sse(DENOISING_BUFFER_ALBEDO_FEATURE + 2) - mean[3 + DENOISING_BUFFER_ALBEDO_FEATURE+2]);

    //scales[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE] = fabs(ccl_get_feature_sse(DENOISING_BUFFER_TRANSMISSION_FEATURE) - mean[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE]);

    //if (n >= 2 + DENOISING_BUFFER_SHADOW_FEATURE + 1)
    //    scales[2 + DENOISING_BUFFER_SHADOW_FEATURE] = fabs(ccl_get_feature_sse(DENOISING_BUFFER_SHADOW_FEATURE) - mean[2 + DENOISING_BUFFER_SHADOW_FEATURE]);

    for (int i = 0; i < n; i++)
        scales[i] = mask(active_pixels, scales[i]);

//}} robobeg: 2018-03-09
}

ccl_device_inline void filter_calculate_scale_sse(float4 *scale, int n)
{
//{{ robobeg: 2018-03-09
	//scale[0] = rcp(max(reduce_max(scale[0]), make_float4(0.01f)));
	//scale[1] = rcp(max(reduce_max(scale[1]), make_float4(0.01f)));
	//scale[2] = rcp(max(reduce_max(scale[2]), make_float4(0.01f)));
	//scale[6] = rcp(max(reduce_max(scale[4]), make_float4(0.01f)));
	//scale[7] = scale[8] = scale[9] = rcp(max(reduce_max(sqrt(scale[5])), make_float4(0.01f)));
	//scale[3] = scale[4] = scale[5] = rcp(max(reduce_max(sqrt(scale[3])), make_float4(0.01f)));
    scale[0] = rcp(max(reduce_max(scale[0]), make_float4(0.01f)));
    scale[1] = rcp(max(reduce_max(scale[1]), make_float4(0.01f)));
//{{ robobeg: 2018-05-31
    scale[2] = rcp(max(reduce_max(scale[2]), make_float4(0.01f)));
//}} robobeg: 2018-05-31

    scale[3 + DENOISING_BUFFER_DEPTH_FEATURE] = rcp(max(reduce_max(scale[3 + DENOISING_BUFFER_DEPTH_FEATURE]), make_float4(0.01f)));
    scale[3 + DENOISING_BUFFER_NORMAL_FEATURE] = scale[3 + DENOISING_BUFFER_NORMAL_FEATURE + 1] = scale[3 + DENOISING_BUFFER_NORMAL_FEATURE + 2] = rcp(max(reduce_max(sqrt(scale[3 + DENOISING_BUFFER_NORMAL_FEATURE])), make_float4(0.01f)));
    scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE] = scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE + 1] = scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE + 2] = rcp(max(reduce_max(sqrt(scale[3 + DENOISING_BUFFER_ALBEDO_FEATURE])), make_float4(0.01f)));
    //scale[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE] = rcp(max(reduce_max(scale[3 + DENOISING_BUFFER_TRANSMISSION_FEATURE]), make_float4(0.01f)));
    //if (n >= 2 + DENOISING_BUFFER_SHADOW_FEATURE + 1)
    //    scale[2 + DENOISING_BUFFER_SHADOW_FEATURE] = rcp(max(reduce_max(scale[2 + DENOISING_BUFFER_SHADOW_FEATURE]), make_float4(0.01f)));

//}} robobeg: 2018-03-09
}


CCL_NAMESPACE_END
