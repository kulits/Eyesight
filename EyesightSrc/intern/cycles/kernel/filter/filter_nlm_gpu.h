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

/* Determines pixel coordinates and offset for the current thread.
 * Returns whether the thread should do any work.
 *
 * All coordinates are relative to the denoising buffer!
 *
 * Window is the rect that should be processed.
 * co is filled with (x, y, dx, dy).
 */
ccl_device_inline bool get_nlm_coords_window(int w, int h, int r, int stride,
                                             int4 *rect, int4 *co, int *ofs,
                                             int4 window)
{
	/* Determine the pixel offset that this thread should apply. */
	int s = 2*r+1;
	int si = ccl_global_id(1);
	int sx = si % s;
	int sy = si / s;
	if(sy >= s) {
		return false;
	}
	co->z = sx-r;
	co->w = sy-r;

	/* Pixels still need to lie inside the denoising buffer after applying the offset,
	 * so determine the area for which this is the case. */
	*rect = make_int4(max(0, -co->z),     max(0, -co->w),
	              w - max(0,  co->z), h - max(0,  co->w));

	/* Find the intersection of the area that we want to process (window) and the area
	 * that can be processed (rect) to get the final area for this offset. */
	int4 clip_area = rect_clip(window, *rect);

	/* If the radius is larger than one of the sides of the window,
	 * there will be shifts for which there is no usable pixel at all. */
	if(!rect_is_valid(clip_area)) {
		return false;
	}

	/* Map the linear thread index to pixels inside the clip area. */
	int x, y;
	if(!local_index_to_coord(clip_area, ccl_global_id(0), &x, &y)) {
		return false;
	}
	co->x = x;
	co->y = y;

//#ifdef __DENOISING_ENHANCE__
    if ( ofs )
//#endif __DENOISING_ENHANCE__
    {
	    *ofs = (sy*s + sx) * stride;
    }

	return true;
}

ccl_device_inline bool get_nlm_coords(int w, int h, int r, int stride,
                                      int4 *rect, int4 *co, int *ofs)
{
	return get_nlm_coords_window(w, h, r, stride, rect, co, ofs, make_int4(0, 0, w, h));
}

//{{ robobeg: 2018-05-31
ccl_device_inline bool get_temporal_nlm_coords_window(int w, int h, int r, int temporal_r, int temporal_final_r, int stride,
    int4 *rect, int4 *co, int* frame, int *ofs,
    int4 window)
{
    /* Determine the pixel offset that this thread should apply. */
    int s = 2 * r + 1;
    int si = ccl_global_id(1);
    int sx = si % s;
    int frame_ = si / s;
    int sy = frame_ % s;
    frame_ = frame_ / s;
    if (frame_ >= 2 * temporal_final_r + 1)
    {
        return false;
    }
    frame_ += temporal_r - temporal_final_r;
    co->z = sx - r;
    co->w = sy - r;

    /* Pixels still need to lie inside the denoising buffer after applying the offset,
    * so determine the area for which this is the case. */
    *rect = make_int4(max(0, -co->z), max(0, -co->w),
        w - max(0, co->z), h - max(0, co->w));

    /* Find the intersection of the area that we want to process (window) and the area
    * that can be processed (rect) to get the final area for this offset. */
    int4 clip_area = rect_clip(window, *rect);

    /* If the radius is larger than one of the sides of the window,
    * there will be shifts for which there is no usable pixel at all. */
    if (!rect_is_valid(clip_area)) {
        return false;
    }

    /* Map the linear thread index to pixels inside the clip area. */
    int x, y;
    if (!local_index_to_coord(clip_area, ccl_global_id(0), &x, &y)) {
        return false;
    }
    co->x = x;
    co->y = y;
    if ( frame )
        *frame = frame_;

    //#ifdef __DENOISING_ENHANCE__
    if (ofs)
        //#endif __DENOISING_ENHANCE__
    {
        *ofs = ((frame_ * s + sy)*s + sx) * stride;
    }

    return true;
}

ccl_device_inline bool get_temporal_nlm_coords(int w, int h, int r, int temporal_r, int stride,
    int4 *rect, int4 *co, int *frame, int *ofs)
{
    return get_temporal_nlm_coords_window(w, h, r, temporal_r, temporal_r, stride, rect, co, frame, ofs, make_int4(0, 0, w, h));
}

ccl_device_inline bool get_temporal_nlm_coords_window2(const int2 *ccl_restrict radius_coord, int radius_coord_size, int w, int h, int r, int temporal_r, int temporal_final_r, int stride,
    int4 *rect, int4 *co, int* frame, int *ofs,
    int4 window)
{
    /* Determine the pixel offset that this thread should apply. */
    int s = 2 * r + 1;
    int si = ccl_global_id(1);
    int rindex = si % radius_coord_size;
    int frame_ = si / radius_coord_size;
    if (frame_ >= 2 * temporal_final_r + 1)
    {
        return false;
    }
    int sx = radius_coord[rindex].x;
    int sy = radius_coord[rindex].y;
    frame_ += temporal_r - temporal_final_r;
    co->z = sx - r;
    co->w = sy - r;

    /* Pixels still need to lie inside the denoising buffer after applying the offset,
    * so determine the area for which this is the case. */
    *rect = make_int4(max(0, -co->z), max(0, -co->w),
        w - max(0, co->z), h - max(0, co->w));

    /* Find the intersection of the area that we want to process (window) and the area
    * that can be processed (rect) to get the final area for this offset. */
    int4 clip_area = rect_clip(window, *rect);

    /* If the radius is larger than one of the sides of the window,
    * there will be shifts for which there is no usable pixel at all. */
    if (!rect_is_valid(clip_area)) {
        return false;
    }

    /* Map the linear thread index to pixels inside the clip area. */
    int x, y;
    if (!local_index_to_coord(clip_area, ccl_global_id(0), &x, &y)) {
        return false;
    }
    co->x = x;
    co->y = y;
    if (frame)
        *frame = frame_;

    //#ifdef __DENOISING_ENHANCE__
    if (ofs)
        //#endif __DENOISING_ENHANCE__
    {
        *ofs = ((frame_ * s + sy)*s + sx) * stride;
    }

    return true;
}

//}} robobeg: 2018-05-31


//ccl_device_inline bool get_nlm_coords_window2(int w, int h, int r, int f, int stride,
//    int4 *rect, int4 *co, int *ofs,
//    int4 window)
//{
//    /* Determine the pixel offset that this thread should apply. */
//    int s = 2 * f + 1;
//    int si = ccl_global_id(1);
//    int sx = si % s;
//    int sy = si / s;
//    if (sy >= s) {
//        return false;
//    }
//    co->z = sx - f;
//    co->w = sy - f;
//
//    /* Pixels still need to lie inside the denoising buffer after applying the offset,
//    * so determine the area for which this is the case. */
//    *rect = make_int4(max(0, -co->z), max(0, -co->w),
//        w - max(0, co->z), h - max(0, co->w));
//
//    /* Find the intersection of the area that we want to process (window) and the area
//    * that can be processed (rect) to get the final area for this offset. */
//    int4 clip_area = rect_clip(window, *rect);
//
//    /* If the radius is larger than one of the sides of the window,
//    * there will be shifts for which there is no usable pixel at all. */
//    if (!rect_is_valid(clip_area)) {
//        return false;
//    }
//
//    /* Map the linear thread index to pixels inside the clip area. */
//    int x, y;
//    if (!local_index_to_coord(clip_area, ccl_global_id(0), &x, &y)) {
//        return false;
//    }
//    co->x = x;
//    co->y = y;
//
//    //#ifdef __DENOISING_ENHANCE__
//    if (ofs)
//        //#endif __DENOISING_ENHANCE__
//    {
//        *ofs = ((sy-f+r)*(2*r+1) + (sx-f+r)) * stride;
//    }
//
//    return true;
//}
//
//ccl_device_inline bool get_nlm_coords2(int w, int h, int r, int f, int stride,
//    int4 *rect, int4 *co, int *ofs)
//{
//    return get_nlm_coords_window2(w, h, r, f, stride, rect, co, ofs, make_int4(0, 0, w, h));
//}


//#ifdef __DENOISING_ENHANCE__

//ccl_device_inline bool get_circular_coords_window(int w, int h, int r, int4 *rect, int4 *co, int4 window)
//{
//    /* Determine the pixel offset that this thread should apply. */
//    int s = 2 * r + 1;
//    int si = ccl_global_id(0);
//    int sx = si % s;
//    si /= s;
//    int sy = si % s;
//    si /= s;
//
//    co->z = sx - r;
//    co->w = sy - r;
//    if ( (co->z * co->z + co->w * co->w) * 4 > s * s )
//        return false;
//
//    /* Pixels still need to lie inside the denoising buffer after applying the offset,
//    * so determine the area for which this is the case. */
//    *rect = make_int4(max(0, -co->z), max(0, -co->w),
//        w - max(0, co->z), h - max(0, co->w));
//
//    /* Find the intersection of the area that we want to process (window) and the area
//    * that can be processed (rect) to get the final area for this offset. */
//    int4 clip_area = rect_clip(window, *rect);
//
//    /* If the radius is larger than one of the sides of the window,
//    * there will be shifts for which there is no usable pixel at all. */
//    if (!rect_is_valid(clip_area)) {
//        return false;
//    }
//
//    /* Map the linear thread index to pixels inside the clip area. */
//    int cw = clip_area.z - clip_area.x;
//    int x = (si % cw) + clip_area.x;
//    int y = (si / cw) + clip_area.y;
//    if ( y >= clip_area.w )
//        return false;
//
//    co->x = x;
//    co->y = y;
//
//    return true;
//}

//ccl_device_inline bool get_circular_coords(int w, int h, int r, int4 *rect, int4 *co)
//{
//    return get_circular_coords_window(w, h, r, rect, co, make_int4(0, 0, w, h));
//}

//ccl_device_inline void kernel_filter_calc_min_max(int x, int y, int dx, int dy,
//    ccl_global float *image,
//    ccl_global float *image_min,
//    ccl_global float *image_max,
//    int stride)
//{
//    atomic_fetch_and_update_min_float(&image_min[y*stride + x], image[(y+dy)*stride + (x+dx)]);
//    atomic_fetch_and_update_max_float(&image_max[y*stride + x], image[(y + dy)*stride + (x + dx)]);
//}

ccl_device_inline void kernel_filter_nlm_calc_difference(int x, int y,
    int dx, int dy,
    const ccl_global float *ccl_restrict weight_image,
    const ccl_global float *ccl_restrict variance_image,
    ccl_global float *difference_image,
    int4 rect, int stride,
    float a, float k_2, float clamp_difference
    )
{
    float cdiff = weight_image[y*stride + x] - weight_image[(y + dy)*stride + (x + dx)];
    //{{ robobeg: 2018-01-15
    //float pvar = variance_image[c*pass_stride + y*stride + x];
    //float qvar = variance_image[c*pass_stride + (y+dy)*stride + (x+dx)];
    float pvar = variance_image[y*stride + x];
    float qvar = variance_image[(y + dy)*stride + (x + dx)];
    //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
    float diff = max(0.f, (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)));
    //}} robobeg: 2018-01-15
//{{ robobeg: 2018-03-20
    //difference_image[y*stride + x] = diff;
    if (clamp_difference > 0.f)
    {
        clamp_difference *= sqrtf(dx*dx + dy*dy);
    }
    difference_image[y*stride + x] = (clamp_difference > 0.f) ? min(diff, clamp_difference) : diff;
//}} robobeg: 2018-03-20
}
ccl_device_inline void kernel_filter_temporal_nlm_calc_color_difference(
    int x, int y,
    int dx, int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    const ccl_global float *ccl_restrict weight_image,
    const ccl_global float *ccl_restrict variance_image,
    ccl_global float *difference_image,
    int4 rect, 
    int stride,
//{{ robobeg: 2018-05-31
    int temporal_radius,
    float temporal_factor,
    int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride,
    float a, float k_2,
    float clamp_difference,
    int color_weighting
    )
{


    float3 coDiff;
    {
        float cdiff = weight_image[temporal_radius * frame_stride + 0 * pass_stride + y*stride + x] - weight_image[frame * frame_stride + 0 * pass_stride + (y + dy)*stride + (x + dx)];
        //{{ robobeg: 2018-01-15
        //float pvar = variance_image[c*pass_stride + y*stride + x];
        //float qvar = variance_image[c*pass_stride + (y+dy)*stride + (x+dx)];
        float pvar = variance_image[temporal_radius * frame_stride + 0 * pass_stride + y*stride + x];
        float qvar = variance_image[frame * frame_stride + 0 * pass_stride + (y + dy)*stride + (x + dx)];

        //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
        coDiff.x = max(0.f, (cdiff*cdiff - a * (pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)));
        //}} robobeg: 2018-01-15
    }
    {
        float cdiff = weight_image[temporal_radius * frame_stride + 1 * pass_stride + y*stride + x] - weight_image[frame * frame_stride + 1 * pass_stride + (y + dy)*stride + (x + dx)];
        //{{ robobeg: 2018-01-15
        //float pvar = variance_image[c*pass_stride + y*stride + x];
        //float qvar = variance_image[c*pass_stride + (y+dy)*stride + (x+dx)];
        float pvar = variance_image[temporal_radius * frame_stride + 1 * pass_stride + y*stride + x];
        float qvar = variance_image[frame * frame_stride + 1 * pass_stride + (y + dy)*stride + (x + dx)];
        //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
        coDiff.y = max(0.f, (cdiff*cdiff - a *  (pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)));
        //}} robobeg: 2018-01-15
    }
    {
        float cdiff = weight_image[temporal_radius * frame_stride + 2 * pass_stride + y*stride + x] - weight_image[frame * frame_stride + 2 * pass_stride + (y + dy)*stride + (x + dx)];
        //{{ robobeg: 2018-01-15
        //float pvar = variance_image[c*pass_stride + y*stride + x];
        //float qvar = variance_image[c*pass_stride + (y+dy)*stride + (x+dx)];
        float pvar = variance_image[temporal_radius * frame_stride + 2 * pass_stride + y*stride + x];
        float qvar = variance_image[frame * frame_stride + 2 * pass_stride + (y + dy)*stride + (x + dx)];
        //diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
        coDiff.z = max(0.f, (cdiff*cdiff - a * (pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)));
        //}} robobeg: 2018-01-15
    }
//{{ robobeg: 2018-03-20
    //difference_image[y*stride + x] = linear_rgb_to_gray(coDiff);
    float L = linear_rgb_to_float(coDiff, color_weighting);
    if (clamp_difference > 0.f)
    {
        float dt = (frame - temporal_radius)*temporal_factor;
        clamp_difference *= sqrtf(dx*dx + dy*dy + dt*dt);
    }
    difference_image[y*stride + x] = (clamp_difference > 0.f) ? min(L, clamp_difference) : L;
//}} robobeg: 2018-03-20
}
//#else  __DENOISING_ENHANCE__
//ccl_device_inline void kernel_filter_nlm_calc_difference(int x, int y,
//                                                         int dx, int dy,
//                                                         const ccl_global float *ccl_restrict weight_image,
//                                                         const ccl_global float *ccl_restrict variance_image,
//                                                         ccl_global float *difference_image,
//                                                         int4 rect, int stride,
//                                                         int pass_stride,
//                                                         float a, float k_2)
//{
//	float diff = 0.0f;
//	int numChannels = pass_stride? 3 : 1;
//	for(int c = 0; c < numChannels; c++) {
//		float cdiff = weight_image[c*pass_stride + y*stride + x] - weight_image[c*pass_stride + (y+dy)*stride + (x+dx)];
////{{ robobeg: 2018-01-15
//		//float pvar = variance_image[c*pass_stride + y*stride + x];
//		//float qvar = variance_image[c*pass_stride + (y+dy)*stride + (x+dx)];
//		float pvar = fabsf(variance_image[c*pass_stride + y*stride + x]);
//		float qvar = fabsf(variance_image[c*pass_stride + (y+dy)*stride + (x+dx)]);
//		//diff += (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar+qvar));
//        diff += max( 0.f, (cdiff*cdiff - a*(pvar + min(pvar, qvar))) / (1e-8f + k_2*(pvar + qvar)) );
////}} robobeg: 2018-01-15
//	}
//	if(numChannels > 1) {
//		diff *= 1.0f/numChannels;
//	}
//	difference_image[y*stride + x] = diff;
//}
//#endif  __DENOISING_ENHANCE__

#ifdef __DENOISING_ENHANCE_DOF__

ccl_device void kernel_filter_blur_feature_var_vertical(int x, int y, const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];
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

ccl_device void kernel_filter_blur_feature_var_horizontal(int x, int y, const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];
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

ccl_device void kernel_filter_blur_color_feature_var_vertical(int x, int y, const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, int pass_stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];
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

ccl_device void kernel_filter_blur_color_feature_var_horizontal(int x, int y, const ccl_global float *ccl_restrict mean, const ccl_global float *ccl_restrict variance
    , const ccl_global float* dof_image
    , ccl_global float* blurred_mean, ccl_global float* blurred_variance
    , int4 rect, int stride, int pass_stride, float sigma_base, float dof, const ccl_global float* ccl_restrict filter)
{
    int iNumTables = __float_as_int(filter[0]);
    float fInvSigmaStep = filter[1];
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

#endif __DENOISING_ENHANCE_DOF__

#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_blur(int x, int y, int dx, int dy,
    const ccl_global float *ccl_restrict difference_image,
    ccl_global float *out_image,
    int4 rect, int stride, 
	int f,
    const ccl_global float *ccl_restrict filter_begin
    )
{
	const float *ccl_restrict filter_offset = filter_begin + f;

    float sum = 0.0f;
    const int low = max(rect.y, y - f);
    const int high = min(rect.w, y + f + 1);
    //#ifdef __DENOISING_ENHANCE__
    float fweight;
    float sum_fweight = 0.f;
    //#endif __DENOISING_ENHANCE__
    for (int y1 = low; y1 < high; y1++)
    {
        //#ifdef __DENOISING_ENHANCE__
        fweight = filter_offset[y1 - y];
        sum_fweight += fweight;
        sum += difference_image[y1*stride + x] * fweight;
        //#else  __DENOISING_ENHANCE__
        //		sum += difference_image[y1*stride + x];
        //#endif __DENOISING_ENHANCE__
    }
    //#ifdef __DENOISING_ENHANCE__
    sum *= 1.f / sum_fweight;
    //#else  __DENOISING_ENHANCE__
    //    sum *= 1.0f / (high - low);
    //#endif __DENOISING_ENHANCE__

    out_image[y*stride + x] = sum;
}

#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_blur(int x, int y,
                                              const ccl_global float *ccl_restrict difference_image,
                                              ccl_global float *out_image,
                                              int4 rect, int stride, int f
//#ifdef __DENOISING_ENHANCE__
                                              , const ccl_global float *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__                         
                                              )
{
	float sum = 0.0f;
	const int low = max(rect.y, y-f);
	const int high = min(rect.w, y+f+1);
//#ifdef __DENOISING_ENHANCE__
    float fweight;
    float sum_fweight = 0.f;
//#endif __DENOISING_ENHANCE__
	for(int y1 = low; y1 < high; y1++) 
    {
//#ifdef __DENOISING_ENHANCE__
        fweight = filter_offset[y1-y];
        sum_fweight += fweight;
        sum += difference_image[y1*stride + x] * fweight;
//#else  __DENOISING_ENHANCE__
//		sum += difference_image[y1*stride + x];
//#endif __DENOISING_ENHANCE__
	}
//#ifdef __DENOISING_ENHANCE__
    sum *= 1.f / sum_fweight;
//#else  __DENOISING_ENHANCE__
//    sum *= 1.0f / (high - low);
//#endif __DENOISING_ENHANCE__

	out_image[y*stride + x] = sum;
}

#endif __DENOISING_ENHANCE_DOF__

//ccl_device_inline void kernel_filter_nlm_calc_weight(int x, int y,
//                                                     const ccl_global float *ccl_restrict difference_image,
//                                                     ccl_global float *out_image,
//                                                     int4 rect, int stride, int f
////#ifdef __DENOISING_ENHANCE__
//                                                     , const ccl_global float *ccl_restrict filter_offset
////#endif __DENOISING_ENHANCE__                                                       
//                                                     )
//{
//	float sum = 0.0f;
//	const int low = max(rect.x, x-f);
//	const int high = min(rect.z, x+f+1);
////#ifdef __DENOISING_ENHANCE__
//    float fweight;
//    float sum_fweight = 0.f;
////#endif __DENOISING_ENHANCE__
//	for(int x1 = low; x1 < high; x1++)
//    {
////#ifdef __DENOISING_ENHANCE__
//        fweight = filter_offset[x1 - x];
//        sum_fweight += fweight;
//        sum += difference_image[y*stride + x1] * fweight;
////#else  __DENOISING_ENHANCE__
////		sum += difference_image[y*stride + x1];
////#endif __DENOISING_ENHANCE__
//	}
////#ifdef __DENOISING_ENHANCE__
//    sum *= 1.f / sum_fweight;
////#else  __DENOISING_ENHANCE__
////    sum *= 1.0f / (high - low);
////#endif __DENOISING_ENHANCE__
////{{ robobeg: 2018-03-12
//	//out_image[y*stride + x] = fast_expf(-max(sum, 0.0f));
//    out_image[y*stride + x] = safe_expf(-max(sum, 0.0f));
////}} robobeg: 2018-03-12
//}


#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_update_output(int x, int y,
    int dx, int dy,
    const ccl_global float *ccl_restrict difference_image,
    const ccl_global float *ccl_restrict image,
    ccl_global float *out_image,
    ccl_global float *accum_image,
    int4 rect, int stride,
    int f,
    const ccl_global float  *ccl_restrict filter_begin
    )
{
	const float *ccl_restrict filter_offset = filter_begin + f;


    float sum = 0.0f;
    const int low = max(rect.x, x - f);
    const int high = min(rect.z, x + f + 1);
    //#ifdef __DENOISING_ENHANCE__
    float fweight;
    float sum_fweight = 0.f;
    //#endif __DENOISING_ENHANCE__
    for (int x1 = low; x1 < high; x1++)
    {
        //#ifdef __DENOISING_ENHANCE__
        fweight = filter_offset[x1 - x];
        sum_fweight += fweight;
        sum += difference_image[y*stride + x1] * fweight;
        //#else  __DENOISING_ENHANCE__
        //        sum += difference_image[y*stride + x1];
        //#endif __DENOISING_ENHANCE__
    }
    //#ifdef __DENOISING_ENHANCE__
    sum *= 1.f / sum_fweight;
    sum = safe_expf(-max(sum, 0.0f));
    //{{ robobeg: 2018-03-20
    if (dx == 0 && dy == 0)
        sum = max(sum, DENOISE_MIN_CENTER_WEIGHT);
    //}} robobeg: 2018-03-20
    //#else  __DENOISING_ENHANCE__
    //    sum *= 1.0f / (high - low);
    //#endif __DENOISING_ENHANCE__

    //{{ robobeg: 2018-03-25
    //if(out_image) {
    //	atomic_add_and_fetch_float(accum_image + y*stride + x, sum);
    //	atomic_add_and_fetch_float(out_image + y*stride + x, sum*image[(y+dy)*stride + (x+dx)]);
    //}
    //else {
    //	accum_image[y*stride + x] = sum;
    //}
    if (out_image)
        atomic_add_and_fetch_float(out_image + y*stride + x, sum*image[(y + dy)*stride + (x + dx)]);
    if (accum_image)
        atomic_add_and_fetch_float(accum_image + y*stride + x, sum);
    //}} robobeg: 2018-03-25
}

#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_nlm_update_output(int x, int y,
                                                       int dx, int dy,
                                                       const ccl_global float *ccl_restrict difference_image,
                                                       const ccl_global float *ccl_restrict image,
                                                       ccl_global float *out_image,
                                                       ccl_global float *accum_image,
                                                       int4 rect, int stride, int f
//#ifdef __DENOISING_ENHANCE__
                                                       , const ccl_global float  *ccl_restrict filter_offset
//#endif __DENOISING_ENHANCE__                                                          
                                                       )
{
	float sum = 0.0f;
	const int low = max(rect.x, x-f);
	const int high = min(rect.z, x+f+1);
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
//        sum += difference_image[y*stride + x1];
//#endif __DENOISING_ENHANCE__
	}
//#ifdef __DENOISING_ENHANCE__
    sum *= 1.f / sum_fweight;
    sum = safe_expf(-max(sum, 0.0f));
//{{ robobeg: 2018-03-20
    if (dx == 0 && dy == 0)
        sum = max(sum, DENOISE_MIN_CENTER_WEIGHT);
//}} robobeg: 2018-03-20
//#else  __DENOISING_ENHANCE__
//    sum *= 1.0f / (high - low);
//#endif __DENOISING_ENHANCE__

//{{ robobeg: 2018-03-25
	//if(out_image) {
	//	atomic_add_and_fetch_float(accum_image + y*stride + x, sum);
	//	atomic_add_and_fetch_float(out_image + y*stride + x, sum*image[(y+dy)*stride + (x+dx)]);
	//}
	//else {
	//	accum_image[y*stride + x] = sum;
	//}
    if (out_image)
        atomic_add_and_fetch_float(out_image + y*stride + x, sum*image[(y + dy)*stride + (x + dx)]);
    if (accum_image)
        atomic_add_and_fetch_float(accum_image + y*stride + x, sum);
//}} robobeg: 2018-03-25
}

#endif __DENOISING_ENHANCE_DOF__

#ifdef __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_construct_gramian(int x, int y,
    int dx, int dy,
    //{{ robobeg: 2018-05-31	
    int frame,
    //}} robobeg: 2018-05-31	
    const ccl_global float *ccl_restrict image,
    //{{ robobeg: 2018-06-01
    //const ccl_global float *ccl_restrict variance,
    //}} robobeg: 2018-06-01
    const ccl_global float *ccl_restrict difference_image,
    ccl_global float *blur_difference,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    ccl_global int *rank,
    ccl_global float *XtWX,
    ccl_global float3 *XtWY,

    int4 filter_window,
    int4 rect,
    int stride,
    //{{ robobeg: 2018-05-31
    int temporal_radius,
    int frame_stride,
    //}} robobeg: 2018-05-31
    int f,
    //#ifdef __DENOISING_ENHANCE__
    const ccl_global float *ccl_restrict filter_begin,
    //#endif __DENOISING_ENHANCE__  
    int pass_stride,
    //{{ robobeg: 2018-01-15
    //int color_var_offset
    //}} robobeg: 2018-01-15
    int localIdx)
{
	const float *ccl_restrict filter_offset = filter_begin + f;

    const int low = max(rect.x, x - f);
    const int high = min(rect.z, x + f + 1);
    float sum = 0.0f;
    //#ifdef __DENOISING_ENHANCE__
    float fweight;
    float sum_fweight = 0.f;
    //#endif __DENOISING_ENHANCE__

    for (int x1 = low; x1 < high; x1++)
    {
        //#ifdef __DENOISING_ENHANCE__
        fweight = filter_offset[x1 - x];
        sum_fweight += fweight;
        sum += difference_image[y*stride + x1] * fweight;
        //#else  __DENOISING_ENHANCE__
        //        sum += difference_image[y*stride + x1];
        //#endif __DENOISING_ENHANCE__
    }
    //#ifdef __DENOISING_ENHANCE__
    float weight = sum * (1.0f / sum_fweight);
    weight = safe_expf(-max(weight, 0.0f));
    //#else  __DENOISING_ENHANCE__
    //    float weight = sum * (1.0f / (high - low));
    //#endif __DENOISING_ENHANCE__
    //{{ robobeg: 2018-03-20
    if (dx == 0 && dy == 0)
        weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
    //}} robobeg: 2018-03-20
    blur_difference[y*stride + x] = weight;

    /* Reconstruction data is only stored for pixels inside the filter window,
    * so compute the pixels's index in there. */
    int storage_ofs = coord_to_local_index(filter_window, x, y);
    transform += storage_ofs;
    XtWX += storage_ofs;
    XtWY += storage_ofs;
    int l_rank = *(rank + storage_ofs);

    kernel_filter_construct_gramian(x, y,
        rect_size(filter_window),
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
        //{{ robobeg: 2018-06-01
        //variance,
        //}} robobeg: 2018-06-01
        buffer,
        transform, l_rank,
        weight, XtWX, XtWY,
        ////{{ robobeg: 2018-01-15
        //									color_var_offset,
        ////}} robobeg: 2018-01-15
        localIdx);
}

#else  __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_construct_gramian(int x, int y,
    int dx, int dy,
//{{ robobeg: 2018-05-31	
    int frame,
//}} robobeg: 2018-05-31	
    const ccl_global float *ccl_restrict image,
//{{ robobeg: 2018-06-01
    //const ccl_global float *ccl_restrict variance,
//}} robobeg: 2018-06-01
    const ccl_global float *ccl_restrict difference_image,
    ccl_global float *blur_difference,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    ccl_global int *rank,
    ccl_global float *XtWX,
    ccl_global float3 *XtWY,

    int4 filter_window,
    int4 rect,
    int stride, 
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    int f,
//#ifdef __DENOISING_ENHANCE__
    const ccl_global float *ccl_restrict filter_offset,
//#endif __DENOISING_ENHANCE__  
    int pass_stride,
    //{{ robobeg: 2018-01-15
    //int color_var_offset
//}} robobeg: 2018-01-15
   int localIdx)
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
//        sum += difference_image[y*stride + x1];
//#endif __DENOISING_ENHANCE__
	}
//#ifdef __DENOISING_ENHANCE__
    float weight = sum * (1.0f / sum_fweight);
    weight = safe_expf(-max(weight, 0.0f));
//#else  __DENOISING_ENHANCE__
//    float weight = sum * (1.0f / (high - low));
//#endif __DENOISING_ENHANCE__
//{{ robobeg: 2018-03-20
    if (dx == 0 && dy == 0)
        weight = max(weight, DENOISE_MIN_CENTER_WEIGHT);
//}} robobeg: 2018-03-20
    blur_difference[y*stride + x] = weight;

	/* Reconstruction data is only stored for pixels inside the filter window,
	 * so compute the pixels's index in there. */
	int storage_ofs = coord_to_local_index(filter_window, x, y);
	transform += storage_ofs;
	XtWX += storage_ofs;
	XtWY += storage_ofs;
    int l_rank = *(rank + storage_ofs);

	kernel_filter_construct_gramian(x, y,
	                                rect_size(filter_window),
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
//{{ robobeg: 2018-06-01
                                    //variance,
//}} robobeg: 2018-06-01
	                                buffer,
                                    transform, l_rank,
	                                weight, XtWX, XtWY,
////{{ robobeg: 2018-01-15
//									color_var_offset,
////}} robobeg: 2018-01-15
	                                localIdx);
}

#endif __DENOISING_ENHANCE_DOF__

ccl_device_inline void kernel_filter_temporal_nlm_accum_inverted_gramian(int x, int y,
    int dx, int dy,
//{{ robobeg: 2018-05-31
    int frame,
//}} robobeg: 2018-05-31
    const ccl_global float *ccl_restrict difference_image,
    const ccl_global float *ccl_restrict buffer,
    const ccl_global float *ccl_restrict transform,
    ccl_global int *rank,
    const ccl_global float3 *ccl_restrict XtWY,
    ccl_global float *out_image,
    int4 filter_window,
    //int4 rect,
    int stride, 
//{{ robobeg: 2018-05-31
    int temporal_radius,
    int final_temporal_radius,
    int frame_stride,
//}} robobeg: 2018-05-31
    int pass_stride,
    int localIdx)
{
    float weight = difference_image[y*stride + x];

    /* Reconstruction data is only stored for pixels inside the filter window,
    * so compute the pixels's index in there. */

    int storage_ofs = coord_to_local_index(filter_window, x, y);
    transform += storage_ofs;
    XtWY += storage_ofs;
    int l_rank = *(rank + storage_ofs);

    kernel_filter_accum_inverted_gramian(x, y,
        rect_size(filter_window),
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
        transform, l_rank,
        weight, XtWY,
        out_image,
        localIdx);
}


ccl_device_inline void kernel_filter_nlm_normalize(int x, int y,
                                                   ccl_global float *out_image,
                                                   const ccl_global float *ccl_restrict accum_image,
                                                   int stride)
{
	out_image[y*stride + x] /= accum_image[y*stride + x];
}


//ccl_device_inline void kernel_filter_nlm_color_normalize(int x, int y,
//    const ccl_global float *ccl_restrict ref_image,
//    ccl_global float *out_image,
//    const ccl_global float *ccl_restrict accum_image,
//    int stride,
//    int pass_stride)
//{
//    int offset = y*stride + x;
//    float fInvAccum = accum_image[offset];
//    if (fInvAccum <= 1e-8f)
//    {
//        if (ref_image)
//        {
//            out_image[offset] = ref_image[offset];
//            out_image[pass_stride + offset] = ref_image[pass_stride + offset];
//            out_image[2 * pass_stride + offset] = ref_image[2*pass_stride + offset];
//        }
//    }
//    else
//    {
//        fInvAccum = 1.f / fInvAccum;
//        out_image[offset] = max(out_image[offset] * fInvAccum, 0.f);
//        out_image[pass_stride + offset] = max(out_image[pass_stride + offset] * fInvAccum, 0.f);
//        out_image[2 * pass_stride + offset] = max(out_image[2 * pass_stride + offset] * fInvAccum, 0.f);
//    }
//}


CCL_NAMESPACE_END
