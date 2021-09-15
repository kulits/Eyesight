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

#include "device/device_denoising.h"

//{{ robobeg: 2018-03-09
//#include "kernel/filter/filter_defines.h"
#include "util/util_static_assert.h"
//}} robobeg: 2018-03-09

CCL_NAMESPACE_BEGIN

#ifndef __DENOISING_ENHANCE_DOF__
static float s_afZero[1] = { 1.f };
static float s_afOne[5] = { 0.032067f, 0.237572f, 0.460722f, 0.237572f, 0.032067f };
static float s_afTwo[7] = { 0.032316f, 0.107302f, 0.220352f, 0.280059f, 0.220352f, 0.107302f, 0.032316f };
static float s_afThree[9] = { 0.028532f, 0.067234f, 0.124009f, 0.179044f, 0.20236f, 0.179044f, 0.124009f, 0.067234f, 0.028532f };
static float s_afFour[11] = { 0.024927f, 0.048552f, 0.081543f, 0.118093f, 0.147478f, 0.158816f, 0.147478f, 0.118093f, 0.081543f, 0.048552f, 0.024927f };
static float s_afFive[13] = { 0.021953f, 0.037878f, 0.059184f, 0.083743f, 0.107305f, 0.124515f, 0.130845f, 0.124515f, 0.107305f, 0.083743f, 0.059184f, 0.037878f, 0.021953f };
#endif __DENOISING_ENHANCE_DOF__


static int _fill_gaussian_filter(vector<float>& vecFilter, float fStep, float fKernelFactor, float fMaxSigma)
{
    int iNumTable = 1 + (int)(fMaxSigma / fStep);
    int iDataSize = 2 + 2 * iNumTable;

    vecFilter.resize(2 + 2 * iNumTable);
    vecFilter[0] = __int_as_float(iNumTable);
    vecFilter[1] = 1.f/fStep;

    vecFilter[2] = __int_as_float((int)vecFilter.size());
    vecFilter[3] = __int_as_float(0);
    vecFilter.push_back(1.f);

    int iKernelRadius = 0;
    int iKernelSize = 0;
    int iMaxKernelRadius = 0;
    float fX;
    float fSigma = 0.f;
    float fWeight = 0.f;
    float fSumWeight = 0.f;
    int iOffset = 0;
    for (int iTable = 1; iTable < iNumTable; iTable++)
    {
        fSigma = iTable * fStep;
        iKernelRadius = (int)(fSigma * fKernelFactor);
        iMaxKernelRadius = max(iKernelRadius, iMaxKernelRadius);
        iKernelSize = iKernelRadius * 2 + 1;
        iOffset = (int)vecFilter.size();
        vecFilter.resize(iOffset + iKernelSize);
        vecFilter[2 + iTable * 2] = __int_as_float(iOffset);
        vecFilter[2 + iTable * 2 + 1] = __int_as_float(iKernelRadius);
        fSumWeight = 0.f;
        for (int i = 0; i < iKernelSize; i++)
        {
            fX = ((float)(i-iKernelRadius))/ fSigma;
            vecFilter[iOffset + i ] = fWeight = expf(-0.5f * fX * fX);
            fSumWeight += fWeight;
        }
        fSumWeight = 1.f / fSumWeight;
        for (int i = 0; i < iKernelSize; i++)
        {
            vecFilter[iOffset + i] *= fSumWeight;
        }
    }

    return iMaxKernelRadius;
}


int    DenoisingTask::get_gaussian_filter(float fRadius, int& offset)
{
	int iNumTables = __float_as_int(gaussian_filter_header[0]);
	float fInvSigmaStep = gaussian_filter_header[1];
	int table = clamp((int)(fRadius * fInvSigmaStep), 0, iNumTables - 1);
	int f = __float_as_int(gaussian_filter_header[2 + 2 * table + 1]);
	offset = __float_as_int(gaussian_filter_header[2 + 2 * table]);
	return f;
}



DenoisingTask::DenoisingTask(Device *device, const DeviceTask &task)
: tiles_mem(device, "denoising tiles_mem", MEM_READ_WRITE),
//{{ robobeg: 2018-03-21
render_buffer_mem(device, "denoising render_buffer_mem", MEM_READ_WRITE),
//}} robobeg: 2018-03-21
//#ifdef __DENOISING_ENHANCE__
gaussian_filter(device, "denoising gaussian_filter", MEM_READ_WRITE),
radius_coords(device, "denoising_radius_coords", MEM_READ_WRITE),
final_radius_coords(device, "dnoising_final-radius_coords", MEM_READ_WRITE),
//#endif __DENOISING_ENHANCE__
  storage(device),
  buffer(device),
  device(device)
{
#ifdef __DENOISING_ENHANCE_DOF__
    m_iMaxKernelRadius = 0;
    {
		m_iMaxKernelRadius = _fill_gaussian_filter(gaussian_filter_header, 0.01f, 2.5f, 5.0f);

		float* pGaussian = (float*)gaussian_filter.alloc(gaussian_filter_header.size());
		memcpy(pGaussian, gaussian_filter_header.data(), gaussian_filter_header.size() * sizeof(float));
        gaussian_filter.copy_to_device();
		int iNumTable = __float_as_int(gaussian_filter_header[0]);
		gaussian_filter_header.resize(2 + iNumTable * 2);
		//gaussian_filter_header.shrink_to_fit();
    }
	m_bProcessDOF = false;
#else   __DENOISING_ENHANCE_DOF__
    ASDF
#endif __DENOISING_ENHANCE_DOF__

    /* Parameters of the denoising algorithm. */

//{{ robobeg: 2018-05-28
    radius = task.denoising_radius;
    int limit = min(task.w, task.h);
    assert(radius <= limit);
    if (radius > limit)
    {
        radius = limit;
    }
    final_radius = clamp(task.denoising_final_radius, 0, radius);

    //radius_coords;
    //final_radius_coords;
    vector<int2> vecRadiusCoords;
    vector<int2> vecFinalRadiusCoords;
    for (int sy = 0; sy <= 2 * radius; sy++)
    {
        for (int sx = 0; sx <= 2 * radius; sx++)
        {
            int2 sp = make_int2(sx, sy);
            int2 co = make_int2(sx - radius, sy - radius);

            if ((co.x*co.x + co.y*co.y) * 4 <= (2 * radius + 1)*(2 * radius + 1))
                vecRadiusCoords.push_back(sp);
            if ((co.x*co.x + co.y*co.y) * 4 <= (2 * final_radius + 1)*(2 * final_radius + 1))
                vecFinalRadiusCoords.push_back(sp);
        }
    }
    {
        int2* pRadiusCoords = (int2*)radius_coords.alloc(vecRadiusCoords.size());
        memcpy(pRadiusCoords, vecRadiusCoords.data(), sizeof(int2)*vecRadiusCoords.size());
        radius_coords.copy_to_device();

        int2* pFinaRadiusCoords = (int2*)final_radius_coords.alloc(vecFinalRadiusCoords.size());
        memcpy(pFinaRadiusCoords, vecFinalRadiusCoords.data(), sizeof(int2)*vecFinalRadiusCoords.size());
        final_radius_coords.copy_to_device();
    }


    temporal_radius = task.denoising_temporal_radius;
    final_temporal_radius = clamp(task.denoising_final_temporal_radius, 0, temporal_radius);
    temporal_factor = task.denoising_temporal_factor;
//}} robobeg: 2018-05-28

    clamp_difference = max(0.f, task.denoising_clamp_difference);
    clean_clamp_difference = max(0.f, task.denoising_clean_clamp_difference);
    ao_clamp_difference = max(0.f, task.denoising_ao_clamp_difference);
    feature_clamp_difference = max(0.f, task.denoising_feature_clamp_difference);

    nlm_k_2 = powf(2.0f, lerp(-5.0f, 3.0f, task.denoising_strength));
    nlm_k_2_clean = powf(2.0f, lerp(-5.0f, 3.0f, task.denoising_clean_strength));
    nlm_k_2_ao = powf(2.0f, lerp(-5.0f, 3.0f, task.denoising_ao_strength));
    nlm_k_2_etc = powf(2.0f, lerp(-5.0f, 3.0f, task.denoising_etc_strength));
    if (task.denoising_relative_pca) {
        pca_threshold = -powf(10.0f, lerp(-8.0f, 0.0f, task.denoising_feature_strength));
    }
    else {
        pca_threshold = powf(10.0f, lerp(-5.0f, 3.0f, task.denoising_feature_strength));
    }
#ifdef __DENOISING_ENHANCE_DOF__
    nlm_dof = 1.f / task.denoising_dof_radius;
    nlm_dof_clean = 1.f / task.denoising_clean_dof_radius;
    nlm_dof_ao = 1.f / task.denoising_ao_dof_radius;
    nlm_dof_etc = 1.f / task.denoising_etc_dof_radius;
#endif  __DENOISING_ENHANCE_DOF__

    denoising_flags = task.denoising_flags;
    ao_offset = task.denoising_ao_offset;
//#endif __DENOISING_ENHANCE__

    render_buffer_pass_stride = task.pass_stride;
    denoising_data_offset = task.pass_denoising_data;

    color_weighting = task.denoising_color_weighting;

    update_frame = task.update_frame;

}

DenoisingTask::~DenoisingTask()
{
	storage.XtWX.free();
	storage.XtWY.free();
	storage.transform.free();
	storage.rank.free();
    storage.temporary_mem.free();
	//storage.temporary_1.free();
	//storage.temporary_2.free();
	//storage.temporary_color.free();
	buffer.mem.free();
//{{ robobeg: 2018-03-21
    render_buffer_mem.free();
//}} robobeg: 2018-03-21
	tiles_mem.free();
//#ifdef __DENOISING_ENHANCE__
    gaussian_filter.free();
//#endif __DENOISING_ENHANCE__
}

//{{ robobeg: 2018-03-21
//void DenoisingTask::init_from_devicetask(const DeviceTask &task)
void DenoisingTask::init_from_devicetask(const vector<RenderTile>& vecrtiles)
//}} robobeg: 2018-03-21
{
//{{ robobeg: 2018-05-29
    int iNumFrames = temporal_radius * 2 + 1;
    int iCenterFrame = temporal_radius ;
    assert(vecrtiles.size() == iNumFrames * 9);
//}} robobeg: 2018-05-29

//{{ robobeg: 2018-03-21
    tiles_from_rendertiles(vecrtiles);
//}} robobeg: 2018-03-21

	/* Expand filter_area by radius pixels and clamp the result to the extent of the neighboring tiles */
	rect = rect_from_shape(filter_area.x, filter_area.y, filter_area.z, filter_area.w);
//#ifdef __DENOISING_ENHANCE__
//    rect = rect_expand(rect, max(radius, minmax_radius) );
//#else  __DENOISING_ENHANCE__
#ifdef __DENOISING_ENHANCE_DOF__
    rect = rect_expand(rect, radius * 2 + m_iMaxKernelRadius);
#else  __DENOISING_ENHANCE_DOF__
    rect = rect_expand(rect, max(radius * 2, 6) + 5);
#endif __DENOISING_ENHANCE_DOF__
//#endif  __DENOISING_ENHANCE__
//{{ robobeg: 2018-03-21
	//rect = rect_clip(rect, make_int4(tiles->x[0], tiles->y[0], tiles->x[3], tiles->y[3]));
    rect = rect_clip(rect, make_int4(vecrtiles[iCenterFrame * 9 + 3].x, vecrtiles[iCenterFrame * 9 + 1].y, vecrtiles[iCenterFrame * 9 + 5].x + vecrtiles[iCenterFrame * 9 + 5].w, vecrtiles[iCenterFrame * 9 + 7].y + vecrtiles[iCenterFrame * 9 + 7].h));
//}} robobeg: 2018-03-21
}


//{{ robobeg: 2018-03-21
//void DenoisingTask::tiles_from_rendertiles(RenderTile *rtiles)
void DenoisingTask::tiles_from_rendertiles(const vector<RenderTile>& vecrtiles)
//}} robobeg: 2018-03-21
{
    //{{ robobeg: 2018-03-21

    int iNumFrames = temporal_radius * 2 + 1;
    int iCenterFrame = temporal_radius;
    assert(vecrtiles.size() == iNumFrames * 9);

    //tiles = (TilesInfo*) tiles_mem.alloc(sizeof(TilesInfo)/sizeof(int));
    TilesInfo* tiles = (TilesInfo*)tiles_mem.alloc(iNumFrames);
    vector<device_ptr> vecBuffers;
    vecBuffers.resize(iNumFrames * 9, 0);

    for (int iFrame = 0; iFrame < iNumFrames; iFrame++)
    {
        TilesInfo& tileFrame = tiles[iFrame];
        int iFrameBase = iFrame * 9;
        for (int i = 0; i < 9; i++)
        {
            vecBuffers[iFrameBase + i] = vecrtiles[iFrameBase + i].buffer;
            tileFrame.offsets[i] = vecrtiles[iFrameBase + i].offset;
            tileFrame.strides[i] = vecrtiles[iFrameBase + i].stride;
        }
        tileFrame.x[0] = vecrtiles[iFrameBase + 3].x;
        tileFrame.x[1] = vecrtiles[iFrameBase + 4].x;
        tileFrame.x[2] = vecrtiles[iFrameBase + 5].x;
        tileFrame.x[3] = vecrtiles[iFrameBase + 5].x + vecrtiles[iFrameBase + 5].w;
        tileFrame.y[0] = vecrtiles[iFrameBase + 1].y;
        tileFrame.y[1] = vecrtiles[iFrameBase + 4].y;
        tileFrame.y[2] = vecrtiles[iFrameBase + 7].y;
        tileFrame.y[3] = vecrtiles[iFrameBase + 7].y + vecrtiles[iFrameBase + 7].h;
    }

    //{{ robobeg: 2018-03-21
    //   render_buffer.samples = rtiles[4].sample;
    //   render_buffer.pass_stride = task.pass_stride;
    //   render_buffer.denoising_data_offset = task.pass_denoising_data;

    //render_buffer.offset = rtiles[4].offset;
    //render_buffer.stride = rtiles[4].stride;
    //render_buffer.ptr    = rtiles[4].buffer;

    int iNumFinalTemporalFrames = final_temporal_radius * 2 + 1;
    RenderBufferInfo* render_buffer = (RenderBufferInfo*)render_buffer_mem.alloc(iNumFinalTemporalFrames);
    for (int iFrame = temporal_radius - final_temporal_radius; iFrame <= temporal_radius + final_temporal_radius; iFrame++, render_buffer++)
    {
        render_buffer->samples = vecrtiles[iFrame * 9 + 4].sample;
        //render_buffer->pass_stride = pass_stride;
        //render_buffer->denoising_data_offset = denoising_data_offset;
        render_buffer->offset = vecrtiles[iFrame * 9 + 4].offset;
        render_buffer->stride = vecrtiles[iFrame * 9 + 4].stride;
    }
//}} robobeg: 2018-03-21
    functions.set_tiles(vecBuffers.data());
}



bool DenoisingTask::run_denoising() 
{
    int iNumFrames = temporal_radius * 2 + 1;
    int iNumFinalFrames = final_temporal_radius * 2 + 1;

	/* Allocate denoising buffer. */
//{{ robobeg: 2018-01-15
    DenoiseMode denoise_mode = DENOISE_DATA;
    if ((denoising_flags & DENOISING_ALL_PASSES) != DENOISING_ALL_PASSES )
    {
        //denoise_mode = DENOISE_DATA_ADD_CLEAN;
        //if (denoising_flags & DENOISING_BOTH)
        denoise_mode = DENOISE_BOTH_DATA_AND_CLEAN;
    }
    
    buffer.frame_passes = 0;
#ifdef __DENOISING_ENHANCE_DOF__
    int feature_buffer = -1;
#endif __DENOISING_ENHANCE_DOF__
    int noisy_buffer = -1;
    int ao_buffer = -1;
    int clean_buffer = -1;
    int temp_buffer = -1;
    int noisy_filtered_buffer = -1;
    int ao_filtered_buffer = -1;
    int clean_filtered_buffer = -1;

#ifdef __DENOISING_ENHANCE_DOF__
	buffer.frame_passes = ( m_bProcessDOF ) ? DENOISING_BUFFER_SIZE_BASE : DENOISING_BUFFER_FEATURE_SIZE_BASE;
#else  __DENOISING_ENHANCE_DOF__
    buffer.frame_passes = DENOISING_BUFFER_FEATURE_SIZE_BASE;
#endif __DENOISING_ENHANCE_DOF__

    noisy_buffer = buffer.frame_passes;
#ifdef __DENOISING_ENHANCE_DOF__
	int iColorBufferSize = ( m_bProcessDOF ) ? 9 : 6;
#else  __DENOISING_ENHANCE_DOF__
    int iColorBufferSize = 6;
#endif __DENOISING_ENHANCE_DOF__
    buffer.frame_passes += iColorBufferSize;

    if (denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN)
    {
        clean_buffer = buffer.frame_passes;
        buffer.frame_passes += iColorBufferSize;
    }
    if (ao_offset != 0 )
    {
        ao_buffer = buffer.frame_passes;
        buffer.frame_passes += iColorBufferSize;
    }

    buffer.passes = buffer.frame_passes * iNumFrames;
    noisy_filtered_buffer = buffer.passes;
    buffer.passes += 4 * iNumFinalFrames;
    if (denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN)
    {
        clean_filtered_buffer = buffer.passes;
        buffer.passes += 4 * iNumFinalFrames;
    }
    if (ao_offset != 0)
    {
        ao_filtered_buffer = buffer.passes;
        buffer.passes += 4 * iNumFinalFrames;
    }

    temp_buffer = buffer.passes;
#ifdef __DENOISING_ENHANCE_DOF__
	buffer.passes += 6;
#else  __DENOISING_ENHANCE_DOF__
    buffer.passes += 3;
#endif __DENOISING_ENHANCE_DOF__
//}} robobeg: 2018-01-15

	buffer.width = rect.z - rect.x;
    buffer.h = rect.w - rect.y;

	buffer.stride = align_up(buffer.width, 4);
    rect_local = make_int4(0, 0, buffer.width, buffer.h);
    filter_local = make_int4(filter_area.x - rect.x, filter_area.y - rect.y,
        filter_area.x + filter_area.z - rect.x, filter_area.y + filter_area.w - rect.y);

	buffer.pass_stride = align_up(buffer.stride * buffer.h, divide_up(device->mem_sub_ptr_alignment(), sizeof(float)));
	buffer.mem.alloc_to_device(buffer.pass_stride * buffer.passes, false);
//{{ robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
    buffer.mem.zero_to_device();
//}} robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING


	device_ptr null_ptr = (device_ptr) 0;

    device_sub_ptr nlm_temporary_0(buffer.mem, temp_buffer * buffer.pass_stride, buffer.pass_stride);
#ifdef __DENOISING_ENHANCE_DOF__
    device_sub_ptr nlm_temporary_1(buffer.mem, (temp_buffer + 1) * buffer.pass_stride, buffer.pass_stride);
    device_sub_ptr nlm_temporary_2(buffer.mem, (temp_buffer + 2) * buffer.pass_stride, buffer.pass_stride);
    device_sub_ptr nlm_temporary_3(buffer.mem, (temp_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
    device_sub_ptr nlm_temporary_4(buffer.mem, (temp_buffer + 4) * buffer.pass_stride, buffer.pass_stride);
    device_sub_ptr nlm_temporary_5(buffer.mem, (temp_buffer + 5) * buffer.pass_stride, buffer.pass_stride);
    temporary_0_ptr = *nlm_temporary_0;
    temporary_1_ptr = *nlm_temporary_1;
    temporary_2_ptr = *nlm_temporary_2;
    temporary_3_ptr = *nlm_temporary_3;
    temporary_4_ptr = *nlm_temporary_4;
    temporary_5_ptr = *nlm_temporary_5;
#else  __DENOISING_ENHANCE_DOF__
    nlm_state.temporary_0_ptr = *nlm_temporary_0;
#endif __DENOISING_ENHANCE_DOF__

    /* Prefilter general features. */
#ifdef __DENOISING_ENHANCE_DOF__
    {
        int mean_from[] = { DENOISING_PASS_NORMAL, DENOISING_PASS_NORMAL + 1, DENOISING_PASS_NORMAL + 2, DENOISING_PASS_DEPTH, DENOISING_PASS_ALBEDO, DENOISING_PASS_ALBEDO + 1, DENOISING_PASS_ALBEDO + 2 };// , DENOISING_PASS_TRANSMISSION };// , DENOISING_PASS_SHADOW };
        int variance_from[] = { DENOISING_PASS_NORMAL_VAR, DENOISING_PASS_NORMAL_VAR + 1, DENOISING_PASS_NORMAL_VAR + 2, DENOISING_PASS_DEPTH_VAR, DENOISING_PASS_ALBEDO_VAR, DENOISING_PASS_ALBEDO_VAR + 1, DENOISING_PASS_ALBEDO_VAR + 2 };// , DENOISING_PASS_TRANSMISSION_VAR };// , DENOISING_PASS_SHADOW_VAR };
        int pass_to[] = { DENOISING_BUFFER_NORMAL_FEATURE, DENOISING_BUFFER_NORMAL_FEATURE + 1, DENOISING_BUFFER_NORMAL_FEATURE + 2
            , DENOISING_BUFFER_DEPTH_FEATURE, DENOISING_BUFFER_ALBEDO_FEATURE, DENOISING_BUFFER_ALBEDO_FEATURE + 1, DENOISING_BUFFER_ALBEDO_FEATURE + 2 };
        //, DENOISING_BUFFER_TRANSMISSION_FEATURE };// , DENOISING_BUFFER_SHADOW_FEATURE };

        static_assert(_countof(mean_from) == DENOISING_BUFFER_FEATURE_SIZE_BASE, "_countof(mean_from[]) mismatch");
        static_assert(_countof(variance_from) == DENOISING_BUFFER_FEATURE_SIZE_BASE, "_countof(variance_from[]) mismatch");
        static_assert(_countof(pass_to) == DENOISING_BUFFER_FEATURE_SIZE_BASE, "_countof(pass_to[]) mismatch");

        for (int frame = 0; frame < iNumFrames; frame++)
        {

            device_sub_ptr dof_ptr(buffer.mem, (frame*buffer.frame_passes + DENOISING_BUFFER_DOF) * buffer.pass_stride, buffer.pass_stride);
            functions.get_var_from_pass(frame, denoising_data_offset + DENOISING_PASS_DOF, *dof_ptr);

            for (int pass = 0; pass < DENOISING_BUFFER_FEATURE_SIZE_BASE; pass++)
            {
                device_ptr mean = temporary_2_ptr;
                device_ptr variance = temporary_3_ptr;
                device_sub_ptr feature_pass(buffer.mem, (frame*buffer.frame_passes + pass_to[pass]) * buffer.pass_stride, buffer.pass_stride);

                functions.get_feature_var_from_pass(frame, denoising_data_offset + mean_from[pass], denoising_data_offset + variance_from[pass], mean, variance);

				nlm_state.set_parameters(2, 1.5f, 1.0f, nlm_k_2_etc, feature_clamp_difference);

				if (m_bProcessDOF)
				{
					device_ptr guide = temporary_4_ptr;
					device_ptr guide_variance = temporary_3_ptr;
					functions.blur_feature_var(mean, variance, *dof_ptr, guide, guide_variance, 0.0f, nlm_dof_etc);
					functions.non_local_means(mean, guide, guide_variance, *feature_pass);
				}
				else
				{
					functions.non_local_means(mean, mean, variance, *feature_pass);
				}
            }

            for (int i = 0; i < 3; i++)
            {
                int to_buffer = -1;
                int mean_from = -1;
                int variance_from = -1;
                float dof = 1.f;
                switch (i)
                {
                case 0:
                    mean_from = denoising_data_offset + DENOISING_PASS_NOISY;
                    variance_from = denoising_data_offset + DENOISING_PASS_NOISY_VAR;
                    to_buffer = noisy_buffer;
                    dof = nlm_dof;
                    break;
                case 1:
                    mean_from = denoising_data_offset + DENOISING_PASS_CLEAN;
                    variance_from = denoising_data_offset + DENOISING_PASS_CLEAN_VAR;
                    to_buffer = clean_buffer;
                    dof = nlm_dof_clean;
                    break;
                default://case 2:
                    mean_from = denoising_data_offset + DENOISING_PASS_AO;
                    variance_from = denoising_data_offset + DENOISING_PASS_AO_VAR;
                    to_buffer = ao_buffer;
                    dof = nlm_dof_ao;
                    break;
                }
                if (to_buffer < 0)
                    continue;

                device_sub_ptr mean(buffer.mem, (frame*buffer.frame_passes + to_buffer + 0) * buffer.pass_stride, buffer.pass_stride);
                device_sub_ptr variance(buffer.mem, (frame*buffer.frame_passes + to_buffer + 3) * buffer.pass_stride, buffer.pass_stride);

				functions.get_color_feature_var_from_pass(frame, mean_from + 0, variance_from + 0, *mean, *variance);

				if ( m_bProcessDOF )
				{
					device_sub_ptr guide(buffer.mem, (frame*buffer.frame_passes + to_buffer + 6) * buffer.pass_stride, buffer.pass_stride);
					device_sub_ptr guide_variance(buffer.mem, (frame*buffer.frame_passes + to_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
					functions.blur_color_feature_var(*mean, *variance, *dof_ptr, *guide, *guide_variance, 0.0f, dof);
				}
            }
        }
    }
#else  __DENOISING_ENHANCE_DOF__
    {
        device_sub_ptr mean(buffer.mem, (temp_buffer + 1) * buffer.pass_stride, buffer.pass_stride);
        device_sub_ptr variance(buffer.mem, (temp_buffer + 2) * buffer.pass_stride, buffer.pass_stride);

        int mean_from[] = { DENOISING_PASS_NORMAL, DENOISING_PASS_NORMAL + 1, DENOISING_PASS_NORMAL + 2, DENOISING_PASS_DEPTH, DENOISING_PASS_ALBEDO, DENOISING_PASS_ALBEDO + 1, DENOISING_PASS_ALBEDO + 2 };// , DENOISING_PASS_TRANSMISSION };// , DENOISING_PASS_SHADOW };
        int variance_from[] = { DENOISING_PASS_NORMAL_VAR, DENOISING_PASS_NORMAL_VAR + 1, DENOISING_PASS_NORMAL_VAR + 2, DENOISING_PASS_DEPTH_VAR, DENOISING_PASS_ALBEDO_VAR, DENOISING_PASS_ALBEDO_VAR + 1, DENOISING_PASS_ALBEDO_VAR + 2 };// , DENOISING_PASS_TRANSMISSION_VAR };// , DENOISING_PASS_SHADOW_VAR };
        int pass_to[] = { DENOISING_BUFFER_NORMAL_FEATURE, DENOISING_BUFFER_NORMAL_FEATURE + 1, DENOISING_BUFFER_NORMAL_FEATURE + 2
            , DENOISING_BUFFER_DEPTH_FEATURE, DENOISING_BUFFER_ALBEDO_FEATURE, DENOISING_BUFFER_ALBEDO_FEATURE + 1, DENOISING_BUFFER_ALBEDO_FEATURE + 2 };
            //, DENOISING_BUFFER_TRANSMISSION_FEATURE };// , DENOISING_BUFFER_SHADOW_FEATURE };

        static_assert(_countof(mean_from) == DENOISING_BUFFER_FEATURE_SIZE_BASE , "_countof(mean_from[]) mismatch");
        static_assert(_countof(variance_from) == DENOISING_BUFFER_FEATURE_SIZE_BASE, "_countof(variance_from[]) mismatch");
        static_assert(_countof(pass_to) == DENOISING_BUFFER_FEATURE_SIZE_BASE, "_countof(pass_to[]) mismatch");

        for (int frame = 0; frame < iNumFrames; frame++ )
        {
            for (int pass = 0; pass < DENOISING_BUFFER_FEATURE_SIZE_BASE; pass++)
            {
                device_sub_ptr feature_pass(buffer.mem, (frame*buffer.frame_passes + pass_to[pass]) * buffer.pass_stride, buffer.pass_stride);
                /* Get the mean pass and its variance from the RenderBuffers. */
                functions.get_feature_var_from_pass(frame, denoising_data_offset + mean_from[pass], denoising_data_offset + variance_from[pass], *mean, *variance);

                /* Smooth the pass and store the result in the denoising buffers. */
                //nlm_state.set_parameters(5, 3, 2.0f, 2.0f * (0.5f*0.5f));
                //nlm_state.set_parameters(2, 2, 1.0f, 0.25f);
                //if (pass_to[pass] == DENOISING_BUFFER_SHADOW_FEATURE )
                //    nlm_state.set_parameters(5, 3, 1.0f, nlm_k_2_shadow, feature_clamp_difference);
                //else
                //nlm_state.set_parameters(2, 2, 1.0f, nlm_k_2_etc, feature_clamp_difference);
                nlm_state.set_parameters(2, 2, 1.0f, nlm_k_2_etc, feature_clamp_difference);

                functions.non_local_means(*mean, *mean, *variance
                    , *feature_pass);
            }

            for (int i = 0; i < 3; i++)
            {
                int to_buffer = -1;
                int mean_from = -1;
                int variance_from = -1;
                switch (i)
                {
                case 0:
                    mean_from = denoising_data_offset + DENOISING_PASS_NOISY;
                    variance_from = denoising_data_offset + DENOISING_PASS_NOISY_VAR;
                    to_buffer = noisy_buffer;
                    break;
                case 1:
                    mean_from = denoising_data_offset + DENOISING_PASS_CLEAN;
                    variance_from = denoising_data_offset + DENOISING_PASS_CLEAN_VAR;
                    to_buffer = clean_buffer;
                    break;
                default://case 2:
                    mean_from = denoising_data_offset + DENOISING_PASS_AO;
                    variance_from = denoising_data_offset + DENOISING_PASS_AO_VAR;
                    to_buffer = ao_buffer;
                    break;
                }
                if (to_buffer < 0)
                    continue;
                {
                    device_sub_ptr unfiltered(buffer.mem, (frame*buffer.frame_passes + to_buffer + 0) * buffer.pass_stride, buffer.pass_stride);
                    device_sub_ptr sample_var(buffer.mem, (frame*buffer.frame_passes + to_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
                    functions.get_color_feature_var_from_pass(frame, mean_from + 0, variance_from + 0, *unfiltered, *sample_var);

                }
            }
        }
    }
#endif  __DENOISING_ENHANCE_DOF__


//{{ robobeg: 2018-08-20
    if (final_temporal_radius > 0)
    {
        for (int i = 0; i < 3; i++)
        {
            int to_buffer = -1;
            int from = -1;
            switch (i)
            {
            case 0:
                from = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE : DENOISING_PASS_SIZE_BASE);
                to_buffer = noisy_filtered_buffer;
                break;
            case 1:
                from = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE + 4 : DENOISING_PASS_SIZE_BASE + 4);
                to_buffer = clean_filtered_buffer;
                break;
            default://case 2:
                from = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE + 8 : DENOISING_PASS_SIZE_BASE + 8);
                to_buffer = ao_filtered_buffer;
                break;
            }
            if (to_buffer < 0)
                continue;

            for (int frame = temporal_radius - final_temporal_radius; frame <= temporal_radius + final_temporal_radius; frame++)
            {
                device_sub_ptr filtered(buffer.mem, ((frame - temporal_radius + final_temporal_radius) * 4 + to_buffer + 0) * buffer.pass_stride, buffer.pass_stride);
                functions.get_rgbw_from_pass(frame, from, *filtered);
            }
        }
    }
//}} robobeg: 2018-08-20

    {

        int4 final_rect = filter_local;
        final_rect = rect_expand(final_rect, radius);
        final_rect = rect_clip(final_rect, rect_local);

        //int4 final_rect = rect;
        int storage_w = final_rect.z - final_rect.x;
        int storage_h = final_rect.w - final_rect.y;

        storage.transform.alloc_to_device(storage_w*storage_h*TRANSFORM_SIZE , false);
        storage.rank.alloc_to_device(storage_w*storage_h , false);
        storage.XtWX.alloc_to_device(storage_w*storage_h*XTWX_SIZE , false);
        storage.XtWY.alloc_to_device(storage_w*storage_h*XTWY_SIZE , false);
        reconstruction_state.filter_window = final_rect;
//{{ robobeg: 2018-05-30
        //nlm_state.r = radius;
//}} robobeg: 2018-05-30
        functions.construct_transform();

        for (int i = 0; i < 3; i++)
        {
            int image_buffer = -1;
            int guide_buffer = -1;

            int variance_buffer = -1;
            int to_buffer = -1;
            float k_2 = 1.f;
            float clamp_dif = 1.f;

            switch (i)
            {
            case 0:
#ifdef __DENOISING_ENHANCE_DOF__
                image_buffer = (m_bProcessDOF) ? noisy_buffer + 6 : noisy_buffer;
                variance_buffer = noisy_buffer + 3;
                guide_buffer = (m_bProcessDOF) ? noisy_buffer + 6 : noisy_buffer;
#else  __DENOISING_ENHANCE_DOF__
                image_buffer = noisy_buffer;
                variance_buffer = image_buffer + 3;
                guide_buffer = image_buffer;
#endif __DENOISING_ENHANCE_DOF__
                to_buffer = noisy_filtered_buffer;
                k_2 = nlm_k_2;
                clamp_dif = clamp_difference;
                break;
            case 1:
                image_buffer = clean_buffer;
                variance_buffer = image_buffer + 3;
#ifdef __DENOISING_ENHANCE_DOF__
				guide_buffer = (m_bProcessDOF) ? image_buffer + 6 : image_buffer;
#else  __DENOISING_ENHANCE_DOF__
                guide_buffer = image_buffer;
#endif __DENOISING_ENHANCE_DOF__
                to_buffer = clean_filtered_buffer;
                k_2 = nlm_k_2_clean;
                clamp_dif = clean_clamp_difference;
                break;
            default:
            //case 2:
                image_buffer = ao_buffer;
                variance_buffer = image_buffer + 3;
#ifdef __DENOISING_ENHANCE_DOF__
				guide_buffer = (m_bProcessDOF) ? image_buffer + 6 : image_buffer;
#else  __DENOISING_ENHANCE_DOF__
                guide_buffer = image_buffer;
#endif __DENOISING_ENHANCE_DOF__
                to_buffer = ao_filtered_buffer;
                k_2 = nlm_k_2_ao;
                clamp_dif = ao_clamp_difference;
                break;
            }
            if (to_buffer < 0 )
                continue;

            device_sub_ptr image(buffer.mem, image_buffer * buffer.pass_stride, buffer.pass_stride);
            device_sub_ptr guide(buffer.mem, guide_buffer * buffer.pass_stride, buffer.pass_stride);
            device_sub_ptr variance(buffer.mem, variance_buffer * buffer.pass_stride, buffer.pass_stride);
            device_sub_ptr filtered(buffer.mem, to_buffer * buffer.pass_stride, buffer.pass_stride);

#ifdef  __DENOISING_ENHANCE_DOF__
            nlm_state.set_parameters(radius, 2.5f, 1.0f, k_2, clamp_dif);
            //nlm_state.set_parameters(radius, 1.5f, 1.0f, k_2, clamp_dif);
#else  __DENOISING_ENHANCE_DOF__
            nlm_state.set_parameters(radius, 4, 1.0f, k_2, clamp_dif);
#endif __DENOISING_ENHANCE_DOF__
            functions.collaborative_regression(*image, *guide, *variance, *filtered);

        }


        //{
        //    //
        //    nlm_state.set_parameters(radius, 4, 1.0f, nlm_k_2, clamp_difference);
        //    //nlm_state.set_parameters(radius, 3, 2.0f, 2.0f*nlm_k_2*nlm_k_2);
        //    device_sub_ptr image(buffer.mem, DENOISING_BUFFER_NOISY * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr variance(buffer.mem, DENOISING_BUFFER_NOISY_VAR * buffer.pass_stride, buffer.pass_stride);
        //    //device_sub_ptr image_temp(buffer.mem, (temp_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr filtered(buffer.mem, DENOISING_BUFFER_NOISY_FILTERED * buffer.pass_stride, buffer.pass_stride);
        //    //functions.detect_outliers(*image, *variance, *image_temp, *variance);
        //    functions.collaborative_regression(*image, *image, *variance, *image, *filtered);
        //}
        //if (denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN)
        //{
        //    nlm_state.set_parameters(radius, 4, 1.0f, nlm_k_2_clean, clean_clamp_difference);
        //    //nlm_state.set_parameters(radius, 3, 2.0f, 2.0f*nlm_k_2_clean*nlm_k_2_clean);
        //    device_sub_ptr image(buffer.mem, DENOISING_BUFFER_CLEAN * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr variance(buffer.mem, DENOISING_BUFFER_CLEAN_VAR * buffer.pass_stride, buffer.pass_stride);
        //    //device_sub_ptr image_temp(buffer.mem, (temp_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr filtered(buffer.mem, DENOISING_BUFFER_CLEAN_FILTERED * buffer.pass_stride, buffer.pass_stride);
        //    //functions.detect_outliers(*image, *variance, *image_temp, *variance);
        //    functions.collaborative_regression(*image, *image, *variance, *image, *filtered);
        //}
        //if (ao_offset)
        //{
        //    nlm_state.set_parameters(radius, 4, 1.0f, nlm_k_2_ao, clean_ao_difference);
        //    device_sub_ptr image(buffer.mem, DENOISING_BUFFER_AO * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr variance(buffer.mem, DENOISING_BUFFER_AO_VAR * buffer.pass_stride, buffer.pass_stride);
        //    //device_sub_ptr image_temp(buffer.mem, (temp_buffer + 3) * buffer.pass_stride, buffer.pass_stride);
        //    device_sub_ptr filtered(buffer.mem, DENOISING_BUFFER_AO_FILTERED * buffer.pass_stride, buffer.pass_stride);
        //    //functions.detect_outliers(*image, *variance, *image_temp, *variance);
        //    functions.collaborative_regression(*image, *image, *variance, *image, *filtered);
        //}
    }

    if (final_temporal_radius > 0)
    {
        for (int i = 0; i < 3; i++)
        {
            int from_buffer = -1;
            int to = -1;
            switch (i)
            {
            case 0:
                to = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE : DENOISING_PASS_SIZE_BASE);
                from_buffer = noisy_filtered_buffer;
                break;
            case 1:
                to = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE + 4 : DENOISING_PASS_SIZE_BASE + 4);
                from_buffer = clean_filtered_buffer;
                break;
            default://case 2:
                to = denoising_data_offset + ((denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN) ? DENOISING_PASS_BOTH_BASE + 8 : DENOISING_PASS_SIZE_BASE + 8);
                from_buffer = ao_filtered_buffer;
                break;
            }
            if (from_buffer < 0)
                continue;
            for (int frame = temporal_radius - final_temporal_radius; frame <= temporal_radius + final_temporal_radius; frame++)
            {
                device_sub_ptr filtered(buffer.mem, ((frame - temporal_radius + final_temporal_radius) * 4 + from_buffer + 0) * buffer.pass_stride, buffer.pass_stride);
                functions.set_rgbw_to_pass(frame, to, *filtered);
            }
        }
    }

    if (update_frame >= 0 && update_frame < iNumFinalFrames)
    {
        int   frame_stride = buffer.frame_passes * buffer.pass_stride;

        device_sub_ptr noisy_image(buffer.mem, (noisy_buffer + (temporal_radius - final_temporal_radius) * buffer.frame_passes) * buffer.pass_stride, buffer.pass_stride);
        //device_sub_ptr noisy(buffer.mem, ( noisy_filtered_buffer + final_temporal_radius * 4 ) * buffer.pass_stride, buffer.pass_stride);
        device_sub_ptr noisy(buffer.mem, noisy_filtered_buffer * buffer.pass_stride, buffer.pass_stride);

        if (denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN)
        {
            device_sub_ptr clean_image(buffer.mem, (clean_buffer + (temporal_radius - final_temporal_radius) * buffer.frame_passes) * buffer.pass_stride, buffer.pass_stride);
            //device_sub_ptr clean(buffer.mem, (clean_filtered_buffer + final_temporal_radius * 4) * buffer.pass_stride, buffer.pass_stride);
            device_sub_ptr clean(buffer.mem, clean_filtered_buffer * buffer.pass_stride, buffer.pass_stride);
            functions.set_color_feature(update_frame, 0, *noisy, *noisy_image, *clean, *clean_image);
        }
        else
        {
            functions.set_color_feature(update_frame, 0, *noisy, *noisy_image, null_ptr, null_ptr);
        }
        if (ao_offset)
        {
            device_sub_ptr ao_image(buffer.mem, (ao_buffer + (temporal_radius - final_temporal_radius) * buffer.frame_passes) * buffer.pass_stride, buffer.pass_stride);
            //device_sub_ptr ao(buffer.mem, (ao_filtered_buffer + final_temporal_radius * 4) * buffer.pass_stride, buffer.pass_stride);
            device_sub_ptr ao(buffer.mem, ao_filtered_buffer * buffer.pass_stride, buffer.pass_stride);
            functions.set_color_feature(update_frame, ao_offset, *ao, *ao_image, null_ptr, null_ptr);
        }
    }

	   // //reconstruction_state.filter_rect = make_int4(filter_area.x-rect.x, filter_area.y-rect.y, storage_w, storage_h);
    //    
	   // int tile_coordinate_offset = filter_area.y*render_buffer.stride + filter_area.x;
	   // reconstruction_state.buffer_params = make_int4(render_buffer.offset + tile_coordinate_offset,
	   //                                                render_buffer.stride,
	   //                                                render_buffer.pass_stride,
    ////{{ robobeg: 2018-01-15
    //                                                        //(denoise_mode == DENOISE_DATA_ADD_CLEAN)
    //                                                        //    ? render_buffer.denoising_data_offset + DENOISING_PASS_CLEAN  : -1
    //                                                        -1
    ////}} robobeg: 2018-01-15
    //                                                   );
	   // reconstruction_state.source_w = rect.z-rect.x;
	   // reconstruction_state.source_h = rect.w-rect.y;

	   // {
    ////{{ robobeg: 2018-01-15
		  //  //device_sub_ptr color_ptr    (buffer.mem,  8*buffer.pass_stride, 3*buffer.pass_stride);
		  //  //device_sub_ptr color_var_ptr(buffer.mem, 11*buffer.pass_stride, 3*buffer.pass_stride);
		  //  //functions.reconstruct(*color_ptr, *color_var_ptr, render_buffer.ptr);
    //        functions.reconstruct(DENOISING_BUFFER_NOISY, render_buffer.ptr, render_buffer.denoising_data_offset + DENOISING_PASS_NOISY_A, render_buffer.denoising_data_offset + DENOISING_PASS_NOISY_B, nlm_k_2);
    ////}} robobeg: 2018-01-15
	   // }

    ////{{ robobeg: 2018-01-15
    //    if (denoise_mode == DENOISE_BOTH_DATA_AND_CLEAN )
    //    {
    //        reconstruction_state.buffer_params.w = 0;
    //        functions.reconstruct(DENOISING_BUFFER_CLEAN, render_buffer.ptr, render_buffer.denoising_data_offset + DENOISING_PASS_CLEAN_A, render_buffer.denoising_data_offset + DENOISING_PASS_CLEAN_B, nlm_k_2_clean);
    //    }

    ////}} robobeg: 2018-01-15

    functions.finalize();

	return true;
}

CCL_NAMESPACE_END

