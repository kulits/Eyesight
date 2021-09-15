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

/* First step of the shadow prefiltering, performs the shadow division and stores all data
 * in a nice and easy rectangular array that can be passed to the NLM filter.
 *
 * Calculates:
 * unfiltered: Contains the two half images of the shadow feature pass
 * sampleVariance: The sample-based variance calculated in the kernel. Note: This calculation is biased in general, and especially here since the variance of the ratio can only be approximated.
 * sampleVarianceV: Variance of the sample variance estimation, quite noisy (since it's essentially the buffer variance of the two variance halves)
 * bufferVariance: The buffer-based variance of the shadow feature. Unbiased, but quite noisy.
 */
 //{{ robobeg: 2018-03-21  
// ccl_device void kernel_filter_divide_a_b(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
//                                            const ccl_global TilesInfo *ccl_restrict tiles,
//                                            int x, int y,
//                                            int a_offset, int a_var_offset,
//                                            int b_offset, int b_var_offset,
//                                            ccl_global float *unfilteredA,
//                                            ccl_global float *unfilteredB,
//                                            ccl_global float *unfilteredMean,
//                                            ccl_global float *sampleVariance,
//                                            ccl_global float *sampleVarianceV,
//                                            ccl_global float *bufferVariance,
//                                            int4 rect)
//{
//	int xtile = (x < tiles->x[1])? 0: ((x < tiles->x[2])? 1: 2);
//	int ytile = (y < tiles->y[1])? 0: ((y < tiles->y[2])? 1: 2);
//	int tile = ytile*3+xtile;
//
//	int offset = tiles->offsets[tile];
//	int stride = tiles->strides[tile];
////#ifdef __DENOISING_ENHANCE__  
//    const ccl_global float *ccl_restrict center_buffer = (ccl_global float*) tiles->buffers[tile] + (y*stride + x + offset)
//        * render_buffer->pass_stride + render_buffer->denoising_data_offset;
////#else  __DENOISING_ENHANCE__  
////	const ccl_global float *ccl_restrict center_buffer = (ccl_global float*) tiles->buffers[tile];
////	center_buffer += (y*stride + x + offset)*buffer_pass_stride;
//////{{ robobeg: 2018-03-09
////	//center_buffer += buffer_denoising_offset + 14;
////    center_buffer += buffer_denoising_offset + DENOISING_PASS_SHADOW_A;
//////}} robobeg: 2018-03-09
////#endif __DENOISING_ENHANCE__  
//
//	int buffer_w = align_up(rect.z - rect.x, 4);
//	int idx = (y-rect.y)*buffer_w + (x - rect.x);
//    int sample = render_buffer->samples;
//
////#ifdef __DENOISING_ENHANCE__
//    int odd_sample = (sample + 1) / 2;
//    int even_sample = sample / 2;
//    float fValA = max(center_buffer[a_offset],0.f);
//    float fMeanA = fValA / odd_sample;
//    if (unfilteredA )
//        unfilteredA[idx] = fMeanA;
//    float fValB = max(center_buffer[b_offset],0.f);
//    float fMeanB = fValB / even_sample;
//    if (unfilteredB)
//        unfilteredB[idx] = fMeanB;
//    if (unfilteredMean)
//        unfilteredMean[idx] = (fValA + fValB) / sample;
//    float varA = max(0.f, center_buffer[a_var_offset] - fMeanA*fMeanA*odd_sample) / max(odd_sample - 1, 1);
//    float varB = max(0.f, center_buffer[b_var_offset] - fMeanB*fMeanB*even_sample) / max(even_sample - 1, 1);
//    if (sampleVariance)
//	    sampleVariance[idx]  = 0.5f*(varA + varB) / sample;
//    if (sampleVarianceV)
//	    sampleVarianceV[idx] = 0.5f * sqr(varA - varB) / (sample*sample);
//    if (bufferVariance )
//        bufferVariance[idx] = 0.5f * sqr(fMeanA - fMeanB);
//}
//}} robobeg: 2018-03-21

//#ifdef __DENOISING_ENHANCE__
//
//ccl_device_inline void kernel_filter_copy(int x, int y,
//    ccl_global float *image,
//    ccl_global float *image_min,
//    ccl_global float *image_max,
//    int4 rect)
//{
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//
//    image_min[idx] = image_max[idx] = image[idx];
//}
//
//#endif __DENOISING_ENHANCE__



/* Load a regular feature from the render buffers into the denoise buffer.
 * Parameters:
 * - sample: The sample amount in the buffer, used to normalize the buffer.
 * - m_offset, v_offset: Render Buffer Pass offsets of mean and variance of the feature.
 * - x, y: Current pixel
 * - mean, variance: Target denoise buffers.
 * - rect: The prefilter area (lower pixels inclusive, upper pixels exclusive).
 */
//ccl_device void kernel_filter_set_feature(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
//    int to_pass_offset,
//    int x, int y,
//    const ccl_global float *ccl_restrict from_feature1,
//    int4 rect)
//{
//    ccl_global float *center_buffer = ((ccl_global float*) render_buffer->buffer) + (render_buffer->offset + y*render_buffer->stride + x)
//        * render_buffer->pass_stride;
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//    int sample = render_buffer->samples;
//
//    center_buffer[to_pass_offset] = from_feature1[idx] * sample;
//}

//ccl_device void kernel_filter_set_feature2(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
//    const ccl_global TilesInfo *ccl_restrict tiles,
//    int to_pass_offset,
//    int x, int y,
//    const ccl_global float *ccl_restrict from_feature1,
//    int4 rect)
//{
//    int xtile = (x < tiles->x[1]) ? 0 : ((x < tiles->x[2]) ? 1 : 2);
//    int ytile = (y < tiles->y[1]) ? 0 : ((y < tiles->y[2]) ? 1 : 2);
//    int tile = ytile * 3 + xtile;
//    ccl_global float *ccl_restrict center_buffer = ((ccl_global float* ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
//        * render_buffer->pass_stride;
//
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//    int sample = render_buffer->samples;
//
//    center_buffer[to_pass_offset] = from_feature1[idx] * sample;
//}




ccl_device void kernel_filter_set_color_feature(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
    int to_pass_offset,
    int x, int y,
    const ccl_global float *ccl_restrict from_feature1,
    const ccl_global float *ccl_restrict from_image1,
    const ccl_global float *ccl_restrict from_feature2,
    const ccl_global float *ccl_restrict from_image2,
    int4 rect,
    int pass_stride, 
    int render_buffer_pass_stride)
{
    ccl_global float *center_buffer = ((ccl_global float*) render_buffer->buffer) + (render_buffer->offset + y*render_buffer->stride + x)
        * render_buffer_pass_stride;
    int buffer_w = align_up(rect.z - rect.x, 4);
    int idx = (y - rect.y)*buffer_w + (x - rect.x);
    int sample = render_buffer->samples;

    float3 color;
    float fInvAccum = from_feature1[idx + 3 * pass_stride];
    if (fInvAccum <= 1e-8f)
    {
        color.x = from_image1[idx];
        color.y = from_image1[idx + pass_stride];
        color.z = from_image1[idx + pass_stride*2];
    }
    else
    {
        fInvAccum = 1.f / fInvAccum;
        color.x = from_feature1[idx] * fInvAccum;
        color.y = from_feature1[idx + pass_stride] * fInvAccum;
        color.z = from_feature1[idx + 2 * pass_stride] * fInvAccum;
    }
    if (from_feature2)
    {
        fInvAccum = from_feature2[idx + 3 * pass_stride];
        if (fInvAccum <= 1e-8f)
        {
            color.x += from_image2[idx];
            color.y += from_image2[idx + pass_stride];
            color.z += from_image2[idx + pass_stride * 2];
        }
        else
        {
            fInvAccum = 1.f / fInvAccum;
            color.x += from_feature2[idx] * fInvAccum;
            color.y += from_feature2[idx + pass_stride] * fInvAccum;
            color.z += from_feature2[idx + 2 * pass_stride] * fInvAccum;
        }
    }


    center_buffer[to_pass_offset] = max(color.x, 0.f) * sample;
    center_buffer[to_pass_offset + 1] = max(color.y, 0.f) * sample;
    center_buffer[to_pass_offset + 2] = max(color.z, 0.f) * sample;
}


ccl_device void kernel_filter_get_rgbw_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
    int rgbw_offset,
    int x, int y,
    ccl_global float * rgbw,
    int4 rect,
    int pass_stride,
    int render_buffer_pass_stride)
{
    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float*ccl_restrict) render_buffer->buffer)
        + (render_buffer->offset + y*render_buffer->stride + x)
        * render_buffer_pass_stride;
    int buffer_w = align_up(rect.z - rect.x, 4);
    int idx = (y - rect.y)*buffer_w + (x - rect.x);

    rgbw[idx] = center_buffer[rgbw_offset];
    rgbw[idx + pass_stride] = center_buffer[rgbw_offset+1];
    rgbw[idx + pass_stride*2] = center_buffer[rgbw_offset + 2];
    rgbw[idx + pass_stride * 3] = center_buffer[rgbw_offset + 3];
}


ccl_device void kernel_filter_set_rgbw_to_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
    int rgbw_offset,
    int x, int y,
    ccl_global float * rgbw,
    int4 rect,
    int pass_stride,
    int render_buffer_pass_stride)
{
    ccl_global float * center_buffer = ((ccl_global float*) render_buffer->buffer)
        + (render_buffer->offset + y*render_buffer->stride + x)
        * render_buffer_pass_stride;
    int buffer_w = align_up(rect.z - rect.x, 4);
    int idx = (y - rect.y)*buffer_w + (x - rect.x);

    center_buffer[rgbw_offset] = rgbw[idx];
    center_buffer[rgbw_offset + 1] = rgbw[idx + pass_stride];
    center_buffer[rgbw_offset + 2] = rgbw[idx + pass_stride * 2];
    center_buffer[rgbw_offset + 3] = rgbw[idx + pass_stride * 3];
}


ccl_device void kernel_filter_get_feature_var_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
                                          const ccl_global TilesInfo *ccl_restrict tiles,
                                          int m_offset, int v_offset,
                                          int x, int y,
                                          ccl_global float *mean,
                                          ccl_global float *variance,
                                          int4 rect,
                                          int render_buffer_pass_stride)
{
	int xtile = (x < tiles->x[1])? 0: ((x < tiles->x[2])? 1: 2);
	int ytile = (y < tiles->y[1])? 0: ((y < tiles->y[2])? 1: 2);
	int tile = ytile*3+xtile;
    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float* ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
        * render_buffer_pass_stride;

	int buffer_w = align_up(rect.z - rect.x, 4);
	int idx = (y-rect.y)*buffer_w + (x - rect.x);
    int sample = render_buffer->samples;

	mean[idx] = center_buffer[m_offset] / sample;
	if(sample > 1) {
		/* Approximate variance as E[x^2] - 1/N * (E[x])^2, since online variance
		 * update does not work efficiently with atomics in the kernel. */
//#ifdef __DENOISING_ENHANCE__
		//variance[idx] = max(0.0f, (center_buffer[v_offset] - mean[idx]*mean[idx]*sample) / (sample * (sample-1)));
        variance[idx] = max(0.0f, (center_buffer[v_offset] - mean[idx] * mean[idx] * sample) / (sample * (sample - 1)));
//#endif __DENOISING_ENHANCE__
	}
	else {
		/* Can't compute variance with single sample, just set it very high. */
		variance[idx] = 1e10f;
	}
}


ccl_device void kernel_filter_get_var_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
    const ccl_global TilesInfo *ccl_restrict tiles,
    int v_offset,
    int x, int y,
    ccl_global float *variance,
    int4 rect,
    int render_buffer_pass_stride)
{
    int xtile = (x < tiles->x[1]) ? 0 : ((x < tiles->x[2]) ? 1 : 2);
    int ytile = (y < tiles->y[1]) ? 0 : ((y < tiles->y[2]) ? 1 : 2);
    int tile = ytile * 3 + xtile;
    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float* ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
        * render_buffer_pass_stride;

    int buffer_w = align_up(rect.z - rect.x, 4);
    int idx = (y - rect.y)*buffer_w + (x - rect.x);
    int sample = render_buffer->samples;

    /* Approximate variance as E[x^2] - 1/N * (E[x])^2, since online variance
    * update does not work efficiently with atomics in the kernel. */
    //#ifdef __DENOISING_ENHANCE__
    //variance[idx] = max(0.0f, (center_buffer[v_offset] - mean[idx]*mean[idx]*sample) / (sample * (sample-1)));
    variance[idx] = sqrtf(max(0.0f, center_buffer[v_offset] / sample));
    //#endif __DENOISING_ENHANCE__
}


ccl_device void kernel_filter_get_color_feature_var_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
    const ccl_global TilesInfo *ccl_restrict tiles,
    int m_offset, int v_offset,
    int x, int y,
    ccl_global float *mean,
    ccl_global float *variance,
    int4 rect,
    int pass_stride,
    int render_buffer_pass_stride)
{
    int xtile = (x < tiles->x[1]) ? 0 : ((x < tiles->x[2]) ? 1 : 2);
    int ytile = (y < tiles->y[1]) ? 0 : ((y < tiles->y[2]) ? 1 : 2);
    int tile = ytile * 3 + xtile;
    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float* ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
        * render_buffer_pass_stride;

    int buffer_w = align_up(rect.z - rect.x, 4);
    int idx = (y - rect.y)*buffer_w + (x - rect.x);
    int sample = render_buffer->samples;

    float3 color = make_float3(center_buffer[m_offset] / sample, center_buffer[m_offset + 1] / sample, center_buffer[m_offset + 2] / sample);
    mean[idx] = color.x;
    mean[idx + pass_stride] = color.y;
    mean[idx + 2 * pass_stride] = color.z;
    if (sample > 1) {
        /* Approximate variance as E[x^2] - 1/N * (E[x])^2, since online variance
        * update does not work efficiently with atomics in the kernel. */
        //#ifdef __DENOISING_ENHANCE__
        //variance[idx] = max(0.0f, (center_buffer[v_offset] - mean[idx]*mean[idx]*sample) / (sample * (sample-1)));
        variance[idx] = max(0.0f, (center_buffer[v_offset] - color.x*color.x * sample) / (sample * (sample - 1)));
        variance[idx + pass_stride] = max(0.0f, (center_buffer[v_offset + 1] - color.y*color.y * sample) / (sample * (sample - 1)));
        variance[idx + 2*pass_stride] = max(0.0f, (center_buffer[v_offset + 2] - color.z*color.z * sample) / (sample * (sample - 1)));
        //#endif __DENOISING_ENHANCE__
    }
    else {
        /* Can't compute variance with single sample, just set it very high. */
        variance[idx] = 1e10f;
        variance[idx + pass_stride] = 1e10f;
        variance[idx + 2 * pass_stride] = 1e10f;
    }
}





//ccl_device void kernel_filter_get_light_var_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
//    const ccl_global TilesInfo *ccl_restrict tiles,
//    int m_offset, int v_offset,
//    int x, int y,
//    ccl_global float *mean,
//    ccl_global float *variance,
//    int4 rect)
//{
//    int xtile = (x < tiles->x[1]) ? 0 : ((x < tiles->x[2]) ? 1 : 2);
//    int ytile = (y < tiles->y[1]) ? 0 : ((y < tiles->y[2]) ? 1 : 2);
//    int tile = ytile * 3 + xtile;
//    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float *ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
//        * render_buffer->pass_stride + render_buffer->denoising_data_offset;
//
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//    int sample = render_buffer->samples;
//
//    mean[idx] = max(center_buffer[m_offset] / sample, 0.f);
//
//    if (sample > 1)
//    {
//        variance[idx] = max(0.0f, center_buffer[v_offset] / (sample * (sample - 1)));
//    }
//    else {
//        variance[idx] = 1e10f;
//    }
//}
//
//
//ccl_device void kernel_filter_get_light_a_b_var_from_pass(const ccl_global RenderBufferInfo *ccl_restrict render_buffer,
//    const ccl_global TilesInfo *ccl_restrict tiles,
//    int a_offset, int b_offset, int v_offset,
//    int x, int y,
//    ccl_global float *meana,
//    ccl_global float *meanb,
//    ccl_global float *variance,
//    int4 rect)
//{
//    int xtile = (x < tiles->x[1]) ? 0 : ((x < tiles->x[2]) ? 1 : 2);
//    int ytile = (y < tiles->y[1]) ? 0 : ((y < tiles->y[2]) ? 1 : 2);
//    int tile = ytile * 3 + xtile;
//    const ccl_global float *ccl_restrict center_buffer = ((const ccl_global float *ccl_restrict) tiles->buffers[tile]) + (tiles->offsets[tile] + y*tiles->strides[tile] + x)
//        * render_buffer->pass_stride + render_buffer->denoising_data_offset;
//
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//    int sample = render_buffer->samples;
//    int odd_samples = (sample + 1) / 2;
//    int even_samples = sample / 2;
//
//    meana[idx] = max(center_buffer[a_offset] / max(odd_samples, 1),0.f);
//    meanb[idx] = max(center_buffer[b_offset] / max(even_samples, 1),0.f);
//
//    if (sample > 1)
//    {
//        variance[idx] = max(0.0f, center_buffer[v_offset] / (sample * (sample - 1)));
//    }
//    else {
//        variance[idx] = 1e10f;
//    }
//}


//ccl_device void kernel_filter_copy_feature(
//    int x, int y,
//    const ccl_global float *ccl_restrict from,
//    ccl_global float *to,
//    int4 rect)
//{
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//
//    to[idx] = from[idx];
//}
//
//
//ccl_device void kernel_filter_average_feature(
//    int x, int y,
//    const ccl_global float *ccl_restrict  src1,
//    const ccl_global float *ccl_restrict  src2,
//    ccl_global float *mean,
//    ccl_global float *variance,
//    int4 rect)
//{
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//
//    mean[idx] = 0.5f*(src1[idx] + src2[idx]);
//    variance[idx] = 0.25f*sqr(src1[idx] - src2[idx]);
//}
//
//
//ccl_device void kernel_filter_average_color_feature(
//    int x, int y,
//    const ccl_global float *ccl_restrict src1,
//    const ccl_global float *ccl_restrict src2,
//    ccl_global float *mean,
//    ccl_global float *variance,
//    int4 rect,
//    int pass_stride)
//{
//    int buffer_w = align_up(rect.z - rect.x, 4);
//    int idx = (y - rect.y)*buffer_w + (x - rect.x);
//
//    mean[idx] = 0.5f*(src1[idx] + src2[idx]);
//    variance[idx] = 0.25f*sqr(src1[idx] - src2[idx]);
//    mean[idx + pass_stride] = 0.5f*(src1[idx + pass_stride] + src2[idx + pass_stride]);
//    variance[idx + pass_stride] = 0.25f*sqr(src1[idx + pass_stride] - src2[idx + pass_stride]);
//    mean[idx + 2 * pass_stride] = 0.5f*(src1[idx + 2 * pass_stride] + src2[idx + 2 * pass_stride]);
//    variance[idx + 2*pass_stride] = 0.25f*sqr(src1[idx + 2*pass_stride] - src2[idx + 2*pass_stride]);
//}



//ccl_device void kernel_filter_detect_outliers(int x, int y,
//                                              ccl_global float *image,
//                                              ccl_global float *variance,
////{{ robobeg: 2018-01-15
//                                              //ccl_global float *depth,
////}} robobeg: 2018-01-15
//                                              ccl_global float *out_image,
//                                              ccl_global float *out_variance,
//                                              int4 rect,
//                                              int pass_stride
////{{ robobeg: 2018-01-17
//                                                , int localIdx
////}} robobeg: 2018-01-17
//                                              )
//{
//	int buffer_w = align_up(rect.z - rect.x, 4);
//
//	int n = 0;
//	float values[25];
//	for(int y1 = max(y-2, rect.y); y1 < min(y+3, rect.w); y1++) {
//		for(int x1 = max(x-2, rect.x); x1 < min(x+3, rect.z); x1++) {
//			int idx = (y1-rect.y)*buffer_w + (x1-rect.x);
//			float3 color = make_float3(image[idx], image[idx+pass_stride], image[idx+2*pass_stride]);
////{{ robobeg: 2018-03-07: SHADOW ENHANCE
//			//float L = average(color);
//            float L = linear_rgb_to_gray(color);
////}} robobeg: 2018-03-07: SHADOW ENHANCE
//
//			/* Find the position of L. */
//			int i;
//			for(i = 0; i < n; i++) {
//				if(values[i] > L) break;
//			}
//			/* Make space for L by shifting all following values to the right. */
//			for(int j = n; j > i; j--) {
//				values[j] = values[j-1];
//			}
//			/* Insert L. */
//			values[i] = L;
//			n++;
//		}
//	}
//
//	int idx = (y-rect.y)*buffer_w + (x-rect.x);
//    float3 color =make_float3(image[idx], image[idx + pass_stride], image[idx + 2 * pass_stride]);
//    float3 var = max(make_float3(variance[idx], variance[idx + pass_stride], variance[idx + 2 * pass_stride]), make_float3(0, 0, 0));
////{{ robobeg: 2018-03-07: SHADOW ENHANCE
//    //float L = average(color);
//    float L = linear_rgb_to_gray(color);
////}} robobeg: 2018-03-07: SHADOW ENHANCE  
//
//	float ref = 2.0f*values[(int)(n*0.75f)];
//	if(L > ref) {
//		/* The pixel appears to be an outlier.
//		 * However, it may just be a legitimate highlight. Therefore, it is checked how likely it is that the pixel
//		 * should actually be at the reference value:
//		 * If the reference is within the 3-sigma interval, the pixel is assumed to be a statistical outlier.
//		 * Otherwise, it is very unlikely that the pixel should be darker, which indicates a legitimate highlight.
//		 */
////{{ robobeg: 2018-03-07: SHADOW ENHANCE
//        //float stddev = sqrtf(average(make_float3(variance[idx], variance[idx + pass_stride], variance[idx + 2 * pass_stride])));
//        float stddev = linear_rgb_to_gray(make_float3(sqrtf(var.x), sqrtf(var.y), sqrtf(var.z)));
////}} robobeg: 2018-03-07: SHADOW ENHANCE
//        if(L - 3*stddev < ref) 
//        {
//			/* The pixel is an outlier, so negate the depth value to mark it as one.
//			 * Also, scale its brightness down to the outlier threshold to avoid trouble with the NLM weights. */
////{{ robobeg: 2018-01-18			 
////			depth[idx] = -depth[idx];
////}} robobeg: 2018-01-18			 
//			float fac = ref/L;
//			color *= fac;
//            var.x *= -fac*fac;
////}} robobeg: 2018-01-18			
//            var.y *= fac*fac;
//            var.z *= fac*fac;
//		}
//	}
//    if (out_image)
//    {
//        out_image[idx] = color.x;
//        out_image[idx + pass_stride] = color.y;
//        out_image[idx + 2 * pass_stride] = color.z;
//    }
//    if (out_variance)
//    {
//        out_variance[idx] = var.x;
//        out_variance[idx + pass_stride] = var.y;
//        out_variance[idx + 2 * pass_stride] = var.z;
//    }
//}

/* Combine A/B buffers.
 * Calculates the combined mean and the buffer variance. */
//ccl_device void kernel_filter_combine_halves(int x, int y,
//                                             ccl_global float *mean,
//                                             ccl_global float *variance,
//                                             ccl_global float *a,
//                                             ccl_global float *b,
//                                             int4 rect, int r)
//{
//	int buffer_w = align_up(rect.z - rect.x, 4);
//	int idx = (y-rect.y)*buffer_w + (x - rect.x);
//
//	if(mean)     mean[idx] = 0.5f * (a[idx]+b[idx]);
//	if(variance) {
//		if(r == 0) variance[idx] = 0.25f * (a[idx]-b[idx])*(a[idx]-b[idx]);
//		else {
//			variance[idx] = 0.0f;
//			float values[25];
//			int numValues = 0;
//			for(int py = max(y-r, rect.y); py < min(y+r+1, rect.w); py++) {
//				for(int px = max(x-r, rect.x); px < min(x+r+1, rect.z); px++) {
//					int pidx = (py-rect.y)*buffer_w + (px-rect.x);
//					values[numValues++] = 0.25f * (a[pidx]-b[pidx])*(a[pidx]-b[pidx]);
//				}
//			}
//			/* Insertion-sort the variances (fast enough for 25 elements). */
//			for(int i = 1; i < numValues; i++) {
//				float v = values[i];
//				int j;
//				for(j = i-1; j >= 0 && values[j] > v; j--)
//					values[j+1] = values[j];
//				values[j+1] = v;
//			}
//			variance[idx] = values[(7*numValues)/8];
//		}
//	}
//}

CCL_NAMESPACE_END
