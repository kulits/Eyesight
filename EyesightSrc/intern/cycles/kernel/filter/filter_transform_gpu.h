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

ccl_device void kernel_filter_construct_transform(const ccl_global float *ccl_restrict buffer,
                                                  int x, int y, 
                                                  int4 rect_local,
                                                  int buffer_w,
                                                  int pass_stride,
                                                  ccl_global float *transform,
                                                  ccl_global int *rank,
                                                  int n,
                                                  int radius, 
//{{ robobeg: 2018-05-30
                                                  int temporal_radius,
                                                  int frame_stride,
//}} robobeg: 2018-05-30
                                                  float pca_threshold,
                                                  int transform_stride, int localIdx)
{
#ifdef __KERNEL_CUDA__
	ccl_local float shared_features[DENOISE_FEATURES*CCL_MAX_LOCAL_SIZE];
	ccl_local_param float *features = shared_features + localIdx*DENOISE_FEATURES;
#else
	float features[DENOISE_FEATURES];
#endif

	/* === Calculate denoising window. === */
    int2 low = make_int2(max(rect_local.x, x - radius),
        max(rect_local.y, y - radius));
    int2 high = make_int2(min(rect_local.z, x + radius + 1),
        min(rect_local.w, y + radius + 1));
//#ifdef __DENOISING_ENHANCE__ 
    int num_pixels = 0;
//#else __DENOISING_ENHANCE__
//    int num_pixels = (high.y - low.y) * (high.x - low.x);
//#endif __DENOISING_ENHANCE__
	const ccl_global float *ccl_restrict pixel_buffer;
//{{ robobeg: 2018-05-30
    //int2 pixel;
    int3 pixel;
    int  num_frames = temporal_radius * 2 + 1;
//}} robobeg: 2018-05-30

	/* === Shift feature passes to have mean 0. === */
#ifdef  __KERNEL_CUDA__
    ccl_local float shared_feature_means[DENOISE_FEATURES*CCL_MAX_LOCAL_SIZE];
    ccl_local_param float *feature_means = shared_feature_means + localIdx*DENOISE_FEATURES;
#else   
	float feature_means[DENOISE_FEATURES];
#endif 
	math_vector_zero(feature_means, n);
	FOR_PIXEL_WINDOW {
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
            //filter_get_features(pixel, pixel_buffer, features, NULL, n, pass_stride);
            filter_get_features(pixel, pixel_buffer, features, NULL, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_add(feature_means, features, n);
        }
	} END_FOR_PIXEL_WINDOW

        math_vector_scale(feature_means, 1.0f / num_pixels, n);

	/* === Scale the shifted feature passes to a range of [-1; 1], will be baked into the transform later. === */
#ifdef  __KERNEL_CUDA__
    ccl_local float shared_feature_scale[DENOISE_FEATURES*CCL_MAX_LOCAL_SIZE];
    ccl_local_param float *feature_scale = shared_feature_scale + localIdx*DENOISE_FEATURES;
#else
	float feature_scale[DENOISE_FEATURES];
#endif
    math_vector_zero(feature_scale, n);

	FOR_PIXEL_WINDOW {
//#ifdef __DENOISING_ENHANCE__ 
        int dx = pixel.x - x;
        int dy = pixel.y - y;
        if ((dx*dx + dy*dy) * 4 <= (2 * radius + 1)*(2 * radius + 1))
//#endif __DENOISING_ENHANCE__ 
        {
//{{ robobeg: 2018-05-30
            filter_get_feature_scales(pixel, pixel_buffer, features, feature_means, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_max(feature_scale, features, n);
        }
	} END_FOR_PIXEL_WINDOW

        filter_calculate_scale(feature_scale, n);



	/* === Generate the feature transformation. ===
	 * This transformation maps the DENOISE_FEATURES-dimentional feature space to a reduced feature (r-feature) space
	 * which generally has fewer dimensions. This mainly helps to prevent overfitting. */
	float feature_matrix[DENOISE_FEATURES*DENOISE_FEATURES];
    math_matrix_zero(feature_matrix, n);
	FOR_PIXEL_WINDOW {
//#ifdef __DENOISING_ENHANCE__ 
        int dx = pixel.x - x;
        int dy = pixel.y - y;
        if ((dx*dx + dy*dy) * 4 <= (2 * radius + 1)*(2 * radius + 1))
//#endif __DENOISING_ENHANCE__ 
        {
//{{ robobeg: 2018-05-30
            //filter_get_features(pixel, pixel_buffer, features, feature_means, n, pass_stride);
            filter_get_features(pixel, pixel_buffer, features, feature_means, n, pass_stride);
//}} robobeg: 2018-05-30
            math_vector_mul(features, feature_scale, n);
            math_matrix_add_gramian(feature_matrix, n, features, 1.0f);
        }
	} END_FOR_PIXEL_WINDOW

    math_matrix_jacobi_eigendecomposition(feature_matrix, transform, n, transform_stride);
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

    math_matrix_transpose(transform, n, transform_stride);

	/* Bake the feature scaling into the transformation matrix. */
    for (int i = 0; i < n; i++) {
		for(int j = 0; j < (*rank); j++) {
            transform[(i*n + j)*transform_stride] *= feature_scale[i];
		}
	}
}

CCL_NAMESPACE_END
