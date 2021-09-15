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

#ifndef __DEVICE_DENOISING_H__
#define __DEVICE_DENOISING_H__

#include "device/device.h"

#include "render/buffers.h"
//{{ robobeg : 2017-10-20
#include "kernel/kernel_types.h"
//}} robobeg : 2017-10-20
#include "kernel/filter/filter_defines.h"
#include "util/util_color.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class DenoisingTask {
public:
	/* Parameters of the denoising algorithm. */
//{{ robobeg: 2018-05-06
    ColorWeightingType color_weighting;
//}} robobeg: 2018-05-06
	int radius;
//{{ robobeg: 2018-05-28
    int final_radius;
    int temporal_radius;
    int final_temporal_radius;
    float temporal_factor;
//}} robobeg: 2018-05-28
//{{ robobeg: 2018-03-13
    //int minmax_radius;
//}} robobeg: 2018-03-13
	float nlm_k_2;
//{{ robobeg: 2018-01-18
    float nlm_k_2_clean;
    float nlm_k_2_ao;
//}} robobeg: 2018-01-18
    //float nlm_k_2_shadow;
    float nlm_k_2_etc;
#ifdef __DENOISING_ENHANCE_DOF__
    float nlm_dof;
    float nlm_dof_clean;
    float nlm_dof_ao;
    float nlm_dof_etc;
#endif  __DENOISING_ENHANCE_DOF__

	float pca_threshold;
//{{ robobeg: 2018-01-02
    int   denoising_flags;
    //bool  use_double;
//}} robobeg: 2018-01-02
//{{ robobeg: 2018-04-08
    float clamp_difference;
    float clean_clamp_difference;
    float ao_clamp_difference;
    float feature_clamp_difference;
    int   ao_offset;
//}} robobeg: 2018-04-08

    int render_buffer_pass_stride;
    int denoising_data_offset;
    int update_frame;

    /* Pointer and parameters of the RenderBuffers. */
//{{ robobeg: 2018-03-21
//	struct RenderBuffers {
//		int denoising_data_offset;
////{{ robobeg: 2018-01-15
//		//int denoising_clean_offset;
////}} robobeg: 2018-01-15
//		int pass_stride;
//		int offset;
//		int stride;
//		device_ptr ptr;
//		int samples;
//	} render_buffer;
//}} robobeg: 2018-03-21

//{{ robobeg: 2018-03-21
	//TilesInfo *tiles;
    //device_vector<int> tiles_mem;

	device_vector<TilesInfo> tiles_mem;
    device_vector<RenderBufferInfo> render_buffer_mem;
    //void tiles_from_rendertiles(RenderTile *rtiles);
//}} robobeg: 2018-03-21

//#ifdef __DENOISING_ENHANCE__
    device_vector<float> gaussian_filter;
#ifndef __DENOISING_ENHANCE_DOF__
    struct BoxToGaussianMap
    {
        int f;
        int offset;
    };
    BoxToGaussianMap    btgMap[6];
#endif  __DENOISING_ENHANCE_DOF__
    device_vector<int2>  radius_coords;
    device_vector<int2>  final_radius_coords;
//#endif __DENOISING_ENHANCE__

	int4 rect;
	int4 filter_area;

    int4 rect_local;
    int4 filter_local;

	struct DeviceFunctions {
		function<bool(device_ptr image_ptr,    /* Contains the values that are smoothed. */
		              device_ptr guide_ptr,    /* Contains the values that are used to calculate weights. */
		              device_ptr variance_ptr, /* Contains the variance of the guide image. */
		              device_ptr out_ptr       /* The filtered output is written into this image. */
		              )> non_local_means;

        //function<bool(device_ptr image_ptr,    /* Contains the values that are smoothed. */
        //    device_ptr guide_ptr,    /* Contains the values that are used to calculate weights. */
        //    device_ptr variance_ptr, /* Contains the variance of the guide image. */
        //    device_ptr out_ptr       /* The filtered output is written into this image. */
        //    )> non_local_means_for_color;

//{{ robobeg: 2018-05-30
        function<bool(device_ptr image_ptr,    /* Contains the values that are smoothed. */
                        device_ptr guide_ptr,
                        device_ptr variance_ptr, /* Contains the variance of the guide image. */
                        device_ptr out_ptr       /* The filtered output is written into this image. */
            )> collaborative_regression;
//}} robobeg: 2018-05-30

#ifdef __DENOISING_ENHANCE_DOF__
        function<bool(device_ptr mean_ptr,
            device_ptr variance_ptr,
            device_ptr dof_ptr,
            device_ptr mean_blur_ptr,
            device_ptr variance_blur_ptr,
            float sigma_base,
            float dof)>  blur_feature_var;

        function<bool(device_ptr mean_ptr,
            device_ptr variance_ptr,
            device_ptr dof_ptr,
            device_ptr mean_blur_ptr,
            device_ptr variance_blur_ptr,
            float sigma_base,
            float dof)>  blur_color_feature_var;
#endif __DENOISING_ENHANCE_DOF__

		function<bool()> construct_transform;

        function<bool(
//{{ robobeg: 2018-05-30
            int frame,
//}} robobeg: 2018-05-30
            int mean_offset,
            int variance_offset,
            device_ptr mean_ptr,
            device_ptr variance_ptr
            )> get_feature_var_from_pass;

        function<bool(
            //{{ robobeg: 2018-05-30
            int frame,
            //}} robobeg: 2018-05-30
            int variance_offset,
            device_ptr variance_ptr
            )> get_var_from_pass;

        function<bool(
            //{{ robobeg: 2018-05-30
            int frame,
            //}} robobeg: 2018-05-30
            int mean_offset,
            int variance_offset,
            device_ptr mean_ptr,
            device_ptr variance_ptr
            )> get_color_feature_var_from_pass;

        function<bool(
            //{{ robobeg: 2018-05-30
            int frame,
            //}} robobeg: 2018-05-30
            int rgbw_offset,
            device_ptr rbgw_ptr
            )> get_rgbw_from_pass;

        function<bool(
            //{{ robobeg: 2018-05-30
            int frame,
            //}} robobeg: 2018-05-30
            int rgbw_offset,
            device_ptr rbgw_ptr
            )> set_rgbw_to_pass;

        function<bool(int iFrame, int to_pass_offset,
            device_ptr from1_ptr,
            device_ptr from1_image_ptr,
            device_ptr from2_ptr,
            device_ptr from2_image_ptr
            )> set_color_feature;

		function<bool(device_ptr*)> set_tiles;

        function<bool()> finalize;

	} functions;

	/* Stores state of the current Reconstruction operation,
	 * which is accessed by the device in order to perform the operation. */
	struct ReconstructionState {
		//device_ptr temporary_1_ptr; /* There two images are used as temporary storage. */
		//device_ptr temporary_2_ptr;

		int4 filter_window;
		//int4 buffer_params;

		//int source_w;
		//int source_h;
	} reconstruction_state;

	/* Stores state of the current NLM operation,
	 * which is accessed by the device in order to perform the operation. */
	struct NLMState {
#ifndef __DENOISING_ENHANCE_DOF__
		device_ptr temporary_0_ptr;
#endif  __DENOISING_ENHANCE_DOF__
		int r;      /* Search radius of the filter. */
#ifdef __DENOISING_ENHANCE_DOF__
        float sigma_base;
#else  __DENOISING_ENHANCE_DOF__
        int f;      /* Patch size of the filter. */
#endif __DENOISING_ENHANCE_DOF__
		float a;    /* Variance compensation factor in the MSE estimation. */
		float k_2;  /* Squared value of the k parameter of the filter. */
        float clamp_difference;

#ifdef __DENOISING_ENHANCE_DOF__
        void set_parameters(int r_, float sigma_basef_, float a_, float k_2_, float cd_)
        { 
            r = r_; sigma_base = sigma_basef_; a = a_, k_2 = k_2_; clamp_difference = cd_;
        }
#else  __DENOISING_ENHANCE_DOF__
        void set_parameters(int r_, int f_, float a_, float k_2_, float cd_) 
        { 
            r = r_; f = f_; a = a_, k_2 = k_2_; clamp_difference = cd_;
        }
#endif __DENOISING_ENHANCE_DOF__  
	} nlm_state;

#ifdef __DENOISING_ENHANCE_DOF__
    device_ptr temporary_0_ptr;
    device_ptr temporary_1_ptr;
    device_ptr temporary_2_ptr;
    device_ptr temporary_3_ptr;
    device_ptr temporary_4_ptr;
    device_ptr temporary_5_ptr;
#endif __DENOISING_ENHANCE_DOF__

	struct Storage {
		device_only_memory<float>  transform;
		device_only_memory<int>    rank;
		device_only_memory<float>  XtWX;
		device_only_memory<float3> XtWY;
        device_only_memory<float>  temporary_mem;
		//device_only_memory<float>  temporary_1;
		//device_only_memory<float>  temporary_2;
		//device_only_memory<float>  temporary_color;
		//int w;
		//int h;

		Storage(Device *device)
		: transform(device, "denoising transform"),
		  rank(device, "denoising rank"),
		  XtWX(device, "denoising XtWX"),
		  XtWY(device, "denoising XtWY"),
          temporary_mem(device, "Denoising temporary_mem")
          //temporary_1(device, "denoising NLM temporary 1"),
		  //temporary_2(device, "denoising NLM temporary 2"),
		  //temporary_color(device, "denoising temporary color")
		{}
	} storage;

#ifdef __DENOISING_ENHANCE_DOF__
    int  m_iMaxKernelRadius;
	bool m_bProcessDOF;
#endif __DENOISING_ENHANCE_DOF__

    DenoisingTask(Device *device, const DeviceTask &task);
	~DenoisingTask();

//{{ robobeg: 2018-03-21
    //void init_from_devicetask(const DeviceTask &task);
    //int init_denoise_buffer(const RenderTile &rtile, const DeviceTask &task);
    void init_from_devicetask(const vector<RenderTile>& vecrtiles);
//}} robobeg: 2018-03-21

	bool run_denoising();

	struct DenoiseBuffers {
		int pass_stride;
//{{ robobeg: 2018-05-30
        int frame_passes;
//}} robobeg: 2018-05-30
		int passes;
		int stride;
		int h;
		int width;
		device_only_memory<float> mem;

		DenoiseBuffers(Device *device)
		: mem(device, "denoising pixel buffer")
	    {}
	} buffer;

	int    get_gaussian_filter(float fRadius, int& offset);

protected:
	Device *device;
	vector<float> gaussian_filter_header;

//{{ robobeg: 2018-03-21
    void tiles_from_rendertiles(const vector<RenderTile>& vecrtiles);
//}} robobeg: 2018-03-21
};

CCL_NAMESPACE_END

#endif /* __DEVICE_DENOISING_H__ */
