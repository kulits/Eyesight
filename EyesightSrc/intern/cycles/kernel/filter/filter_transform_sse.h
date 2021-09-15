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

ccl_device void kernel_filter_construct_transform(const float *ccl_restrict buffer,
                                                  int x, int y, int4 rect_local,
                                                  int buffer_w,
                                                  int pass_stride,
                                                  float *transform, int *rank,
                                                  int n,
                                                  int radius, 
//{{ robobeg: 2018-05-30
                                                  int temporal_radius,
                                                  int frame_stride,
//}} robobeg: 2018-05-30                                                  
                                                  float pca_threshold)
{
	float4 features[DENOISE_FEATURES];
	const float *ccl_restrict pixel_buffer;
	int2 pixel;

    int2 low = make_int2(max(rect_local.x, x - radius),
        max(rect_local.y, y - radius));
    int2 high = make_int2(min(rect_local.z, x + radius + 1),
        min(rect_local.w, y + radius + 1));
//#ifdef __DENOISING_ENHANCE__ 
    int num_pixels = 0;
//#else __DENOISING_ENHANCE__
//    int num_pixels = (high.y - low.y) * (high.x - low.x);
//#endif __DENOISING_ENHANCE__
//{{ robobeg: 2018-05-30
    int frame;
    int  num_frames = temporal_radius * 2 + 1;
//}} robobeg: 2018-05-30

	float4 feature_means[DENOISE_FEATURES];
	math_vector_zero_sse(feature_means, n);
	FOR_PIXEL_WINDOW_SSE {
//#ifdef __DENOISING_ENHANCE__ 
        int dx = pixel.x - x;
        int dy = pixel.y - y;
        if ((dx*dx + dy*dy) * 4 <= (2 * radius + 1)*(2 * radius + 1))
//#endif __DENOISING_ENHANCE__ 
        {
//#ifdef __DENOISING_ENHANCE__ 
            num_pixels++;
//#endif __DENOISING_ENHANCE__ 
//{{ robobeg: 2018-05-30
            //filter_get_features_sse(x4, y4, active_pixels, pixel_buffer, features, NULL, n, pass_stride);
            filter_get_features_sse(x4, y4, frame4, active_pixels, pixel_buffer, features, NULL, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_add_sse(feature_means, n, features);
        }
	} END_FOR_PIXEL_WINDOW_SSE

	float4 pixel_scale = make_float4(1.0f / num_pixels);
    for (int i = 0; i < n; i++) {
		feature_means[i] = reduce_add(feature_means[i]) * pixel_scale;
	}

	float4 feature_scale[DENOISE_FEATURES];
    math_vector_zero_sse(feature_scale, n);
	FOR_PIXEL_WINDOW_SSE {
//#ifdef __DENOISING_ENHANCE__ 
        int dx = pixel.x - x;
        int dy = pixel.y - y;
        if ((dx*dx + dy*dy) * 4 <= (2 * radius + 1)*(2 * radius + 1))
//#endif __DENOISING_ENHANCE__
        {
//{{ robobeg: 2018-05-30
            //filter_get_feature_scales_sse(x4, y4, active_pixels, pixel_buffer, features, feature_means, n, pass_stride);
            filter_get_feature_scales_sse(x4, y4, frame4, active_pixels, pixel_buffer, features, feature_means, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_max_sse(feature_scale, features, n);
        }
	} END_FOR_PIXEL_WINDOW_SSE

    filter_calculate_scale_sse(feature_scale, n);

	float4 feature_matrix_sse[DENOISE_FEATURES*DENOISE_FEATURES];
    math_matrix_zero_sse(feature_matrix_sse, n);
	FOR_PIXEL_WINDOW_SSE {
//#ifdef __DENOISING_ENHANCE__ 
        int dx = pixel.x - x;
        int dy = pixel.y - y;
        if ((dx*dx + dy*dy) * 4 <= (2 * radius + 1)*(2 * radius + 1))
//#endif __DENOISING_ENHANCE__
        {
//{{ robobeg: 2018-05-30
            //filter_get_features_sse(x4, y4, active_pixels, pixel_buffer, features, feature_means, n, pass_stride);
            filter_get_features_sse(x4, y4, frame4, active_pixels, pixel_buffer, features, feature_means, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_mul_sse(features, n, feature_scale);
            math_matrix_add_gramian_sse(feature_matrix_sse, n, features, make_float4(1.0f));
        }
	} END_FOR_PIXEL_WINDOW_SSE

	float feature_matrix[DENOISE_FEATURES*DENOISE_FEATURES];
    math_matrix_hsum(feature_matrix, n, feature_matrix_sse);

    math_matrix_jacobi_eigendecomposition(feature_matrix, transform, n, 1);

	*rank = 0;
	/* Prevent overfitting when a small window is used. */
//{{ robobeg: 2018-03-29
    //int max_rank =min(n, num_pixels / 3);
    int max_rank = max(min(n, num_pixels / 3), 1);
//}} robobeg: 2018-03-29
	if(pca_threshold < 0.0f) {
		float threshold_energy = 0.0f;
        for (int i = 0; i < n; i++) {
            threshold_energy += feature_matrix[i*n + i];
		}
		threshold_energy *= 1.0f - (-pca_threshold);

		float reduced_energy = 0.0f;
		for(int i = 0; i < max_rank; i++, (*rank)++) {
//{{ robobeg: 2018-05-30
			//if(i >= 2 && reduced_energy >= threshold_energy)
            if (i >= 3 && reduced_energy >= threshold_energy)
//}} robobeg: 2018-05-30
				break;
            float s = feature_matrix[i*n + i];
			reduced_energy += s;
		}
	}
	else {
		for(int i = 0; i < max_rank; i++, (*rank)++) {
            float s = feature_matrix[i*n + i];
//{{ robobeg: 2018-05-30
			//if(i >= 2 && sqrtf(s) < pca_threshold)
            if (i >= 3 && sqrtf(s) < pca_threshold)
//}} robobeg: 2018-05-30
				break;
		}
	}

    math_matrix_transpose(transform, n, 1);

	/* Bake the feature scaling into the transformation matrix. */
    for (int i = 0; i < n; i++) {
        math_vector_scale(transform + i*n, feature_scale[i][0], *rank);
	}
}

CCL_NAMESPACE_END
