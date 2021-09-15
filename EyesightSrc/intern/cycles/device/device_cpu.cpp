/*
 * Copyright 2011-2013 Blender Foundation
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

#include <stdlib.h>
#include <string.h>

/* So ImathMath is included before our kernel_cpu_compat. */
//#ifdef WITH_OSL
///* So no context pollution happens from indirectly included windows.h */
//#  include "util/util_windows.h"
//#  include <OSL/oslexec.h>
//#endif

#include "device/device.h"
#include "device/device_denoising.h"
#include "device/device_intern.h"
#include "device/device_split_kernel.h"

#include "kernel/kernel.h"
#include "kernel/kernel_compat_cpu.h"
#include "kernel/kernel_types.h"
#include "kernel/split/kernel_split_data.h"
#include "kernel/kernel_globals.h"

#include "kernel/filter/filter.h"

#include "kernel/osl/osl_shader.h"
#include "kernel/osl/osl_globals.h"
#ifdef __DENOISING_ENHANCE_DOF__
#include "kernel/kernel_utils.h"
#endif __DENOISING_ENHANCE_DOF__
#include "render/buffers.h"

#include "util/util_debug.h"
#include "util/util_foreach.h"
#include "util/util_function.h"
#include "util/util_logging.h"
#include "util/util_map.h"
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
#include "util/util_opengl.h"
#endif WITH_CYCLES_OPENGL
//}} robobeg: 2018-03-07
#include "util/util_optimization.h"
#include "util/util_progress.h"
#include "util/util_system.h"
#include "util/util_thread.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class CPUDevice;

/* Has to be outside of the class to be shared across template instantiations. */
static const char *logged_architecture = "";

template<typename F>
class KernelFunctions {
public:
	KernelFunctions()
	{
		kernel = (F)NULL;
	}

	KernelFunctions(F kernel_default,
	                F kernel_sse2,
	                F kernel_sse3,
	                F kernel_sse41,
	                F kernel_avx,
	                F kernel_avx2)
	{
		const char *architecture_name = "default";
		kernel = kernel_default;

		/* Silence potential warnings about unused variables
		 * when compiling without some architectures. */
		(void)kernel_sse2;
		(void)kernel_sse3;
		(void)kernel_sse41;
		(void)kernel_avx;
		(void)kernel_avx2;
#ifdef WITH_CYCLES_OPTIMIZED_KERNEL_AVX2
		if(DebugFlags().cpu.has_avx2() && system_cpu_support_avx2()) {
			architecture_name = "AVX2";
			kernel = kernel_avx2;
		}
		else
#endif
#ifdef WITH_CYCLES_OPTIMIZED_KERNEL_AVX
		if(DebugFlags().cpu.has_avx() && system_cpu_support_avx()) {
			architecture_name = "AVX";
			kernel = kernel_avx;
		}
		else
#endif
#ifdef WITH_CYCLES_OPTIMIZED_KERNEL_SSE41
		if(DebugFlags().cpu.has_sse41() && system_cpu_support_sse41()) {
			architecture_name = "SSE4.1";
			kernel = kernel_sse41;
		}
		else
#endif
#ifdef WITH_CYCLES_OPTIMIZED_KERNEL_SSE3
		if(DebugFlags().cpu.has_sse3() && system_cpu_support_sse3()) {
			architecture_name = "SSE3";
			kernel = kernel_sse3;
		}
		else
#endif
#ifdef WITH_CYCLES_OPTIMIZED_KERNEL_SSE2
		if(DebugFlags().cpu.has_sse2() && system_cpu_support_sse2()) {
			architecture_name = "SSE2";
			kernel = kernel_sse2;
		}
#endif

		if(strcmp(architecture_name, logged_architecture) != 0) {
			VLOG(1) << "Will be using " << architecture_name << " kernels.";
			logged_architecture = architecture_name;
		}
	}

	inline F operator()() const {
		assert(kernel);
		return kernel;
	}
protected:
	F kernel;
};

class CPUSplitKernel : public DeviceSplitKernel {
	CPUDevice *device;
public:
	explicit CPUSplitKernel(CPUDevice *device);

	virtual bool enqueue_split_kernel_data_init(const KernelDimensions& dim,
	                                            RenderTile& rtile,
	                                            int num_global_elements,
	                                            device_memory& kernel_globals,
	                                            device_memory& kernel_data_,
	                                            device_memory& split_data,
	                                            device_memory& ray_state,
	                                            device_memory& queue_index,
	                                            device_memory& use_queues_flag,
	                                            device_memory& work_pool_wgs);

	virtual SplitKernelFunction* get_split_kernel_function(const string& kernel_name,
	                                                       const DeviceRequestedFeatures&);
	virtual int2 split_kernel_local_size();
	virtual int2 split_kernel_global_size(device_memory& kg, device_memory& data, DeviceTask *task);
	virtual uint64_t state_buffer_size(device_memory& kg, device_memory& data, size_t num_threads);
};

class CPUDevice : public Device
{
public:
	TaskPool task_pool;
	KernelGlobals kernel_globals;

	device_vector<TextureInfo> texture_info;
	bool need_texture_info;

//#ifdef WITH_OSL
//	OSLGlobals osl_globals;
//#endif

	bool use_split_kernel;

	DeviceRequestedFeatures requested_features;

	KernelFunctions<void(*)(KernelGlobals *, float *, int, int, int)>             path_trace_kernel;
	KernelFunctions<void(*)(KernelGlobals *, uchar4 *, float *, float, int, int, int, int)>       convert_to_half_float_kernel;
	KernelFunctions<void(*)(KernelGlobals *, uchar4 *, float *, float, int, int, int, int)>       convert_to_byte_kernel;
//{{ robobeg : 2017-10-17
	//KernelFunctions<void(*)(KernelGlobals *, uint4 *, float4 *, float*, int, int, int, int, int)> shader_kernel;
    KernelFunctions<void(*)(KernelGlobals *, uint4 *, float4 *, int, int, int, int)> shader_kernel;
//}} robobeg : 2017-10-17

    //KernelFunctions<void(*)(RenderBufferInfo*, TilesInfo*, int, int, int, int, int, int, float*, float*, float*, float*, float*, float*, int*)> filter_divide_a_b_kernel;
    //KernelFunctions<void(*)(RenderBufferInfo*, int, int, int, float*, int*)>                            filter_set_feature_kernel;
    KernelFunctions<void(*)(RenderBufferInfo*, int, float*, float*, float*, float*, int*, int*, int, int)>               filter_set_color_feature_kernel;
	KernelFunctions<void(*)(RenderBufferInfo*, TilesInfo*, int, int, float*, float*, int*, int)>   filter_get_feature_var_from_pass_kernel;
    KernelFunctions<void(*)(RenderBufferInfo*, TilesInfo*, int, float*, int*, int)>   filter_get_var_from_pass_kernel;

    KernelFunctions<void(*)(RenderBufferInfo*, TilesInfo*, int, int, float*, float*, int*, int, int)>   filter_get_color_feature_var_from_pass_kernel;

    KernelFunctions<void(*)(RenderBufferInfo*, int, float*, int*, int*, int, int)>            filter_get_rgbw_from_pass_kernel;
    KernelFunctions<void(*)(RenderBufferInfo*, int, float*, int*, int*, int, int)>            filter_set_rgbw_to_pass_kernel;

    //KernelFunctions<void(*)(int, int, float*, float*, int*)>               filter_copy_feature_kernel;
    //KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*)>       filter_average_feature_kernel;
    //KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int pass_stride)>       filter_average_color_feature_kernel;

//{{ robobeg: 2018-01-15
	//KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int)>                                     filter_detect_outliers_kernel;
    //KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int)>                                     			filter_detect_outliers_kernel;
//}} robobeg: 2018-01-15
	//KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int)>                                     filter_combine_halves_kernel;

//#ifdef __DENOISING_ENHANCE__
    KernelFunctions<void(*)(int, int, float*, float*, float*, int*, int, float, float, float)> filter_nlm_calc_difference_kernel;
//{{ robobeg: 2018-05-31
    //KernelFunctions<void(*)(int, int, float*, float*, float*, int*, int, int, float, float, float, int)> filter_nlm_calc_color_difference_kernel;
    KernelFunctions<void(*)(int, int, int, float*, float*, float*, int*, int, int, float, int, int, float, float, float, int)> filter_temporal_nlm_calc_color_difference_kernel;
//}} robobeg: 2018-05-31
    //KernelFunctions<void(*)(int, int, float*, float*, float*, int*)> filter_copy_kernel;
    //KernelFunctions<void(*)(int, int, float*, float*, float*, int*, int)> filter_calc_min_max_kernel;

#ifdef __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(const float*, const float*, const float*, float*, float*, int*, int, float, float, const float*)>   filter_blur_feature_var_vertical_kernel;
    KernelFunctions<void(*)(const float*, const float*, const float*, float*, float*, int*, int, float, float, const float*)>   filter_blur_feature_var_horizontal_kernel;
    KernelFunctions<void(*)(const float*, const float*, const float*, float*, float*, int*, int, int, float, float, const float*)>   filter_blur_color_feature_var_vertical_kernel;
    KernelFunctions<void(*)(const float*, const float*, const float*, float*, float*, int*, int, int, float, float, const float*)>   filter_blur_color_feature_var_horizontal_kernel;
#endif __DENOISING_ENHANCE_DOF__

#ifdef __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(int, int, const float*, float*, int*, int, int, const float*)>                                 filter_nlm_blur_kernel;
    KernelFunctions<void(*)(int, int, const float*, float*, int*, int, int, const float*)>                                 filter_temporal_nlm_blur_kernel;
#else  __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(float*, float*, int*, int, int, const float*)>                                 filter_nlm_blur_kernel;
    KernelFunctions<void(*)(float*, float*, int*, int, int, const float*)>                                 filter_temporal_nlm_blur_kernel;
#endif __DENOISING_ENHANCE_DOF__

    //KernelFunctions<void(*)(float*, float*, int*, int, int, const float*)>                                 filter_nlm_calc_weight_kernel;
#ifdef __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(int, int, const float*, const float*, float*, float*, int*, int, int, const float*)>       filter_nlm_update_output_kernel;
#else  __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int, int, const float*)>       filter_nlm_update_output_kernel;
#endif __DENOISING_ENHANCE_DOF__
    //KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int, int, const float*, int)>       filter_nlm_color_update_output_kernel;
//#else  __DENOISING_ENHANCE__
//	KernelFunctions<void(*)(int, int, float*, float*, float*, int*, int, int, float, float)> filter_nlm_calc_difference_kernel;
//    KernelFunctions<void(*)(float*, float*, int*, int, int)>                                 filter_nlm_blur_kernel;
//    KernelFunctions<void(*)(float*, float*, int*, int, int)>                                 filter_nlm_calc_weight_kernel;
//    KernelFunctions<void(*)(int, int, float*, float*, float*, float*, int*, int, int)>       filter_nlm_update_output_kernel;
//#endif  __DENOISING_ENHANCE__

	KernelFunctions<void(*)(float*, float*, int*, int)>                                      filter_nlm_normalize_kernel;

//{{ robobeg: 2018-05-30
	//KernelFunctions<void(*)(float*, int, int, int, float*, int*, int*, int, int, int, float)>                         filter_construct_transform_kernel;
    KernelFunctions<void(*)(float*, float*, int*, int*, int*, int, int, int, int, int, float)>                         filter_construct_transform_kernel;
//}} robobeg: 2018-05-30
    
//{{ robobeg: 2018-01-15
	//KernelFunctions<void(*)(int, int, float*, float*, float*, int*, float*, float3*, int*, int*, int, int, int, int)> filter_nlm_construct_gramian_kernel;
    //KernelFunctions<void(*)(int, int, int, int, int, float*, int*, float*, float3*, int*, int)>                       filter_finalize_kernel;
//#ifdef __DENOISING_ENHANCE__
//{{ robobeg: 2018-05-31
    //KernelFunctions<void(*)(int, int, float*, float*, float*, float*, float*, float*, int*, float*, float3*, int*, int*, int, int, const float*, int)> filter_nlm_construct_gramian_kernel;
#ifdef __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(int, int, int, const float*, const float*, float*, const float*, const float*, int*, float*, float3*, int*, int*, int, int, int, int, const float*, int)> filter_temporal_nlm_construct_gramian_kernel;
#else  __DENOISING_ENHANCE_DOF__
    KernelFunctions<void(*)(int, int, int, float*, float*, float*, float*, float*, int*, float*, float3*, int*, int*, int, int, int, int, const float*, int)> filter_temporal_nlm_construct_gramian_kernel;
#endif __DENOISING_ENHANCE_DOF__
//}} robobeg: 2018-05-31
    KernelFunctions<void(*)(int, int, float*, int*, float*, float3*, float*, int*)> filter_invert_gramian_kernel;
//{{ robobeg: 2018-05-31
    //KernelFunctions<void(*)(int, int, float*, float*, float*, int*, float3*, float*, float*, int*, int*, int, int, int, int, const float*, int)> filter_nlm_accum_inverted_gramian_kernel;
    KernelFunctions<void(*)(int, int, int, float*, float*, float*, int*, float3*, float*, int*, int*, int, int, int, int, int)> filter_temporal_nlm_accum_inverted_gramian_kernel;
//}} robobeg: 2018-05-31


    //KernelFunctions<void(*)(float*, float*, float*, int*, int, int)>                                      filter_nlm_color_normalize_kernel;

//#else  __DENOISING_ENHANCE__
//    KernelFunctions<void(*)(int, int, float*, float*, float*, int*, float*, float3*, int*, int*, int, int, int, int)> filter_nlm_construct_gramian_kernel;
//#endif __DENOISING_ENHANCE__
//#ifdef __DENOISING_ENHANCE__
//    KernelFunctions<void(*)(int, int, int, float*, int*, float*, float3*, int*, int, float*, float*, int, int, int)>                       filter_finalize_kernel;
//#else  __DENOISING_ENHANCE__
    //KernelFunctions<void(*)(int, int, int, float*, int*, float*, float3*, int*, int, int)>                       filter_finalize_kernel;
//#endif __DENOISING_ENHANCE__
//}} robobeg: 2018-01-15

	KernelFunctions<void(*)(KernelGlobals *, ccl_constant KernelData*, ccl_global void*, int, ccl_global char*,
	                       int, int, int, int, int, int, int, int, ccl_global int*, int,
	                       ccl_global char*, ccl_global unsigned int*, unsigned int, ccl_global float*)>        data_init_kernel;
	unordered_map<string, KernelFunctions<void(*)(KernelGlobals*, KernelData*)> > split_kernels;

#define KERNEL_FUNCTIONS(name) \
	      KERNEL_NAME_EVAL(cpu, name), \
	      KERNEL_NAME_EVAL(cpu_sse2, name), \
	      KERNEL_NAME_EVAL(cpu_sse3, name), \
	      KERNEL_NAME_EVAL(cpu_sse41, name), \
	      KERNEL_NAME_EVAL(cpu_avx, name), \
	      KERNEL_NAME_EVAL(cpu_avx2, name)

//{{ robobeg : 2017-10-17
//	CPUDevice(DeviceInfo& info_, Stats &stats, bool background)
//	: Device(info_, stats, background),
	CPUDevice(DeviceInfo& info_, bool background)
	: Device(info_, background),
  	texture_info(this, "__texture_info", MEM_TEXTURE),
//}} robobeg : 2017-10-17
#define REGISTER_KERNEL(name) name ## _kernel(KERNEL_FUNCTIONS(name))
	  REGISTER_KERNEL(path_trace),
	  REGISTER_KERNEL(convert_to_half_float),
	  REGISTER_KERNEL(convert_to_byte),
	  REGISTER_KERNEL(shader),
	  //REGISTER_KERNEL(filter_divide_a_b),
      //REGISTER_KERNEL(filter_set_feature),
      REGISTER_KERNEL(filter_set_color_feature),
      REGISTER_KERNEL(filter_get_feature_var_from_pass),
      REGISTER_KERNEL(filter_get_var_from_pass),
      REGISTER_KERNEL(filter_get_color_feature_var_from_pass),
      
      REGISTER_KERNEL(filter_get_rgbw_from_pass),
      REGISTER_KERNEL(filter_set_rgbw_to_pass),

      //REGISTER_KERNEL(filter_copy_feature),
      //REGISTER_KERNEL(filter_average_feature),
      //REGISTER_KERNEL(filter_average_color_feature),
	  //REGISTER_KERNEL(filter_detect_outliers),
	  //REGISTER_KERNEL(filter_combine_halves),
	  REGISTER_KERNEL(filter_nlm_calc_difference),
//#ifdef __DENOISING_ENHANCE__
      REGISTER_KERNEL(filter_temporal_nlm_calc_color_difference),
      //REGISTER_KERNEL(filter_copy),
      //REGISTER_KERNEL(filter_calc_min_max),
//#endif __DENOISING_ENHANCE__
#ifdef __DENOISING_ENHANCE_DOF__
    REGISTER_KERNEL(filter_blur_feature_var_vertical),
    REGISTER_KERNEL(filter_blur_feature_var_horizontal),
    REGISTER_KERNEL(filter_blur_color_feature_var_vertical),
    REGISTER_KERNEL(filter_blur_color_feature_var_horizontal),
#endif __DENOISING_ENHANCE_DOF__

	  REGISTER_KERNEL(filter_nlm_blur),
      REGISTER_KERNEL(filter_temporal_nlm_blur),
	  //REGISTER_KERNEL(filter_nlm_calc_weight),
	  REGISTER_KERNEL(filter_nlm_update_output),
      //REGISTER_KERNEL(filter_nlm_color_update_output),
	  REGISTER_KERNEL(filter_nlm_normalize),
	  REGISTER_KERNEL(filter_construct_transform),
	  REGISTER_KERNEL(filter_temporal_nlm_construct_gramian),
      REGISTER_KERNEL(filter_invert_gramian),
      REGISTER_KERNEL(filter_temporal_nlm_accum_inverted_gramian),
      //REGISTER_KERNEL(filter_nlm_color_normalize),
	  //REGISTER_KERNEL(filter_finalize),
	  REGISTER_KERNEL(data_init)
#undef REGISTER_KERNEL
	{
		if(info.cpu_threads == 0) {
			info.cpu_threads = TaskScheduler::num_threads();
		}

//#ifdef WITH_OSL
//		kernel_globals.osl = &osl_globals;
//#endif
		use_split_kernel = DebugFlags().cpu.split_kernel;
		if(use_split_kernel) {
			VLOG(1) << "Will be using split kernel.";
		}
		need_texture_info = false;

#define REGISTER_SPLIT_KERNEL(name) split_kernels[#name] = KernelFunctions<void(*)(KernelGlobals*, KernelData*)>(KERNEL_FUNCTIONS(name))
		REGISTER_SPLIT_KERNEL(path_init);
		REGISTER_SPLIT_KERNEL(scene_intersect);
		REGISTER_SPLIT_KERNEL(lamp_emission);
		REGISTER_SPLIT_KERNEL(do_volume);
		REGISTER_SPLIT_KERNEL(queue_enqueue);
		REGISTER_SPLIT_KERNEL(indirect_background);
		REGISTER_SPLIT_KERNEL(shader_setup);
		REGISTER_SPLIT_KERNEL(shader_sort);
		REGISTER_SPLIT_KERNEL(shader_eval);
		REGISTER_SPLIT_KERNEL(holdout_emission_blurring_pathtermination_ao);
		REGISTER_SPLIT_KERNEL(subsurface_scatter);
		REGISTER_SPLIT_KERNEL(direct_lighting);
		REGISTER_SPLIT_KERNEL(shadow_blocked_ao);
		REGISTER_SPLIT_KERNEL(shadow_blocked_dl);
		REGISTER_SPLIT_KERNEL(enqueue_inactive);
		REGISTER_SPLIT_KERNEL(next_iteration_setup);
		REGISTER_SPLIT_KERNEL(indirect_subsurface);
		REGISTER_SPLIT_KERNEL(buffer_update);
#undef REGISTER_SPLIT_KERNEL
#undef KERNEL_FUNCTIONS
	}

	~CPUDevice()
	{
		task_pool.stop();
		texture_info.free();
	}

	virtual bool show_samples() const
	{
		return (info.cpu_threads == 1);
	}

	void load_texture_info()
	{
		if(need_texture_info) {
			texture_info.copy_to_device();
			need_texture_info = false;
		}
	}

	void mem_alloc(device_memory& mem)
	{
		if(mem.type == MEM_TEXTURE) {
			assert(!"mem_alloc not supported for textures.");
		}
		else {
			if(mem.name) {
				VLOG(1) << "Buffer allocate: " << mem.name << ", "
						<< string_human_readable_number(mem.memory_size()) << " bytes. ("
						<< string_human_readable_size(mem.memory_size()) << ")";
			}

			if(mem.type == MEM_DEVICE_ONLY) {
				assert(!mem.host_pointer);
                size_t alignment = MIN_ALIGNMENT_CPU_DATA_TYPES;
				void *data = util_aligned_malloc(mem.memory_size(), alignment, "DeviceCPU::mem_alloc");
				mem.device_pointer = (device_ptr)data;
			}
			else {
				mem.device_pointer = (device_ptr)mem.host_pointer;
			}

			mem.device_size = mem.memory_size();
			stats.mem_alloc(mem.device_size);
		}
	}

	void mem_copy_to(device_memory& mem)
	{
		if(mem.type == MEM_TEXTURE) {
			tex_free(mem);
			tex_alloc(mem);
		}
		else if(mem.type == MEM_PIXELS) {
			assert(!"mem_copy_to not supported for pixels.");
		}
		else {
			if(!mem.device_pointer) {
				mem_alloc(mem);
			}

			/* copy is no-op */
		}
	}

//{{ robobeg: 2018-03-31
    void mem_copy_to(device_memory& mem, int y, int w, int h, int elem)
    {
        if (mem.type == MEM_TEXTURE) {
            assert(!"mem_copy_to (partial) not supported for textures.");
        }
        else if (mem.type == MEM_PIXELS) {
            assert(!"mem_copy_to not supported for pixels.");
        }
        else {
            if (!mem.device_pointer) {
                mem_alloc(mem);
            }

            /* copy is no-op */
        }
    }
//}} robobeg: 2018-03-31


	void mem_copy_from(device_memory& /*mem*/,
	                   int /*y*/, int /*w*/, int /*h*/,
	                   int /*elem*/)
	{
		/* no-op */
	}

	void mem_zero(device_memory& mem)
	{
		if(!mem.device_pointer) {
			mem_alloc(mem);
		}

		if(mem.device_pointer) {
			memset((void*)mem.device_pointer, 0, mem.memory_size());
		}
	}

//{{ robobeg: 2018-03-31
    void mem_zero(device_memory& mem, int y, int w, int h, int elem)
    {
        if (!mem.device_pointer) {
            mem_alloc(mem);
        }

        if (mem.device_pointer) {
            size_t offset = elem*y*w;
            size_t size = elem*w*h;
            memset((uchar*)mem.device_pointer + offset, 0, size);
        }
    }

    void mem_transfer(device_memory& from, device_memory& to)
    {
        mem_free(to);
        if (from.device_pointer)
        {
            to.type = from.type;
            to.device_pointer = from.device_pointer; from.device_pointer = 0;
            to.device_size = from.device_size; from.device_size = 0;
        }
    }
//}} robobeg: 2018-03-31


	void mem_free(device_memory& mem)
	{
		if(mem.type == MEM_TEXTURE) {
			tex_free(mem);
		}
		else if(mem.device_pointer) {
			if(mem.type == MEM_DEVICE_ONLY) {
				util_aligned_free((void*)mem.device_pointer);
			}
			mem.device_pointer = 0;
			stats.mem_free(mem.device_size);
			mem.device_size = 0;
		}
	}

	virtual device_ptr mem_alloc_sub_ptr(device_memory& mem, int offset, int /*size*/)
	{
		return (device_ptr) (((char*) mem.device_pointer) + mem.memory_elements_size(offset));
	}

	void const_copy_to(const char *name, void *host, size_t size)
	{
		kernel_const_copy(&kernel_globals, name, host, size);
	}

	void tex_alloc(device_memory& mem)
	{
		VLOG(1) << "Texture allocate: " << mem.name << ", "
		        << string_human_readable_number(mem.memory_size()) << " bytes. ("
		        << string_human_readable_size(mem.memory_size()) << ")";

		if(mem.interpolation == INTERPOLATION_NONE) {
			/* Data texture. */
			kernel_tex_copy(&kernel_globals,
							mem.name,
							mem.host_pointer,
							mem.data_size);
		}
		else {
			/* Image Texture. */
			int flat_slot = 0;
			if(string_startswith(mem.name, "__tex_image")) {
				int pos =  string(mem.name).rfind("_");
				flat_slot = atoi(mem.name + pos + 1);
			}
			else {
				assert(0);
			}

			if(flat_slot >= texture_info.size()) {
				/* Allocate some slots in advance, to reduce amount
				 * of re-allocations. */
				texture_info.resize(flat_slot + 128);
			}

			TextureInfo& info = texture_info[flat_slot];
			info.data = (uint64_t)mem.host_pointer;
			info.cl_buffer = 0;
			info.interpolation = mem.interpolation;
			info.extension = mem.extension;
			info.width = mem.data_width;
			info.height = mem.data_height;
			info.depth = mem.data_depth;

			need_texture_info = true;
		}

		mem.device_pointer = (device_ptr)mem.host_pointer;
		mem.device_size = mem.memory_size();
		stats.mem_alloc(mem.device_size);
	}

	void tex_free(device_memory& mem)
	{
		if(mem.device_pointer) {
			mem.device_pointer = 0;
			stats.mem_free(mem.device_size);
			mem.device_size = 0;
			need_texture_info = true;
		}
	}

	void *osl_memory()
	{
//#ifdef WITH_OSL
//		return &osl_globals;
//#else
		return NULL;
//#endif
	}

	void thread_run(DeviceTask *task)
	{
		if(task->type == DeviceTask::RENDER) {
			thread_render(*task);
		}
		else if(task->type == DeviceTask::FILM_CONVERT)
			thread_film_convert(*task);
		else if(task->type == DeviceTask::SHADER)
			thread_shader(*task);
	}

	class CPUDeviceTask : public DeviceTask {
	public:
		CPUDeviceTask(CPUDevice *device, DeviceTask& task)
		: DeviceTask(task)
		{
			run = function_bind(&CPUDevice::thread_run, device, this);
		}
	};

	bool denoising_set_tiles(device_ptr *buffers, DenoisingTask *task)
	{
        int iNumFrames = task->temporal_radius * 2 + 1;
        int iCenterFrame = task->temporal_radius;
		TilesInfo *tiles = (TilesInfo*) task->tiles_mem.host_pointer;

        for (int iFrame = 0; iFrame < iNumFrames; iFrame++ )
        {
            TilesInfo& tile = tiles[iFrame];
            int iFrameBase = iFrame * 9;
		    for(int i = 0; i < 9; i++) {
                tile.buffers[i] = buffers[iFrameBase+i];
		    }
        }
		task->tiles_mem.copy_to_device();
//{{ robobeg: 2018-03-21
        int iFinalTemporalRadius = task->final_temporal_radius;
        RenderBufferInfo* render_buffer = (RenderBufferInfo*)task->render_buffer_mem.host_pointer;
        for (int iFrame = iCenterFrame - iFinalTemporalRadius; iFrame <= iCenterFrame + iFinalTemporalRadius; iFrame++, ++render_buffer)
        {
            render_buffer->buffer = buffers[iFrame * 9 + 4];
        }
        task->render_buffer_mem.copy_to_device();
//}} robobeg: 2018-03-21

		return true;
	}

	bool denoising_non_local_means(device_ptr image_ptr, device_ptr guide_ptr, device_ptr variance_ptr
        , device_ptr out_ptr, DenoisingTask *task)
	{
        int stride = task->buffer.stride;
        int w = task->buffer.width;
        int h = task->buffer.h;
        int r = task->nlm_state.r;
        //#ifdef __DENOISING_ENHANCE__
#ifndef __DENOISING_ENHANCE_DOF__
        int   f = task->btgMap[task->nlm_state.f].f;
#endif __DENOISING_ENHANCE_DOF__
        //#else __DENOISING_ENHANCE__
        //        int   f = task->nlm_state.f;
        //#endif __DENOISING_ENHANCE__
        float a = task->nlm_state.a;
        float k_2 = task->nlm_state.k_2;
        float clamp_difference = task->nlm_state.clamp_difference;
        int s = 2 * r + 1;

        int shift_stride = stride*h;
        int num_shifts = s*s;
        //int mem_size = sizeof(float)*shift_stride*num_shifts;
        int data_size = shift_stride*num_shifts;
        int ofs;

        task->storage.temporary_mem.alloc_to_device(2 * data_size, false);

        if (have_error())
            return false;


        float *difference = (float*)task->storage.temporary_mem.device_pointer;
        float *blurDifference = ((float*)task->storage.temporary_mem.device_pointer) + data_size;

//#ifdef __DENOISING_ENHANCE__
#ifdef __DENOISING_ENHANCE_DOF__
        float *weightAccum = (float*)task->temporary_0_ptr;
		int filter_offset = 0;
		int f = task->get_gaussian_filter(task->nlm_state.sigma_base, filter_offset);
		device_sub_ptr filter(task->gaussian_filter, filter_offset, 2*f+1);
		const float* filter_begin = (const float*)(*filter);
#else  __DENOISING_ENHANCE_DOF__
        float *weightAccum = (float*)task->nlm_state.temporary_0_ptr;
        const float *filterOffset = ((const float*)task->gaussian_filter.device_pointer) + task->btgMap[task->nlm_state.f].offset;
#endif __DENOISING_ENHANCE_DOF__
//#endif __DENOISING_ENHANCE__

        memset(weightAccum, 0, sizeof(float)*shift_stride);
        //memset((float*)out_ptr, 0, sizeof(float)*shift_stride);

        for (int i = 0; i < num_shifts; i++) {
            int sx = i % s;
            int sy = i / s;
            int dx = sx - r;
            int dy = sy - r;
//#ifdef __DENOISING_FEATURES__
            if (4 * (dx*dx + dy*dy) >num_shifts)
                continue;
//#endif __DENOISING_FEATURES__
			int local_rect[4] = {max(0, -dx), max(0, -dy), w - max(0, dx), h - max(0, dy)};
            ofs = (sy*s + sx) * shift_stride;
			filter_nlm_calc_difference_kernel()(dx, dy,
			                                    (float*) guide_ptr,
			                                    (float*) variance_ptr,
                                                difference + ofs,
			                                    local_rect,
                                                stride,
//#ifndef __DENOISING_ENHANCE__
//                                                0,
//#endif  __DENOISING_ENHANCE__
                                            a, k_2, clamp_difference
                                            
                                            );

#ifdef __DENOISING_ENHANCE_DOF__
			filter_nlm_blur_kernel()       (dx, dy, difference + ofs, blurDifference + ofs, local_rect, stride, f, filter_begin);
#else  __DENOISING_ENHANCE_DOF__
            filter_nlm_blur_kernel()       (difference + ofs, blurDifference + ofs, local_rect, stride, f, filterOffset);
#endif  __DENOISING_ENHANCE_DOF__
            //filter_nlm_calc_weight_kernel()(blurDifference + ofs, difference + ofs, local_rect, stride, f, filterOffset);
            //filter_nlm_blur_kernel()       (difference + ofs, blurDifference + ofs, local_rect, stride, f, filterOffset);


#ifdef __DENOISING_ENHANCE_DOF__
            filter_nlm_update_output_kernel()(dx, dy,
                blurDifference + ofs,
                (const float*) image_ptr,
                (float*) out_ptr,
                weightAccum,
                local_rect,
                stride,
                f, filter_begin
                );
#else  __DENOISING_ENHANCE_DOF__
			filter_nlm_update_output_kernel()(dx, dy,
                blurDifference + ofs,
			                                  (float*) image_ptr,
			                                  (float*) out_ptr,
			                                  weightAccum,
			                                  local_rect,
                                              stride, f
//#ifdef __DENOISING_ENHANCE__                 
                                              , filterOffset
//#endif __DENOISING_ENHANCE__                                              
                                              );
#endif __DENOISING_ENHANCE_DOF__
		}

		filter_nlm_normalize_kernel()((float*) out_ptr, weightAccum, &task->rect_local.x, stride);

		return true;
	}


	bool denoising_construct_transform(DenoisingTask *task)
	{
//{{ robobeg: 2018-05-30
        int frame_stride = task->buffer.frame_passes * task->buffer.pass_stride;
//}} robobeg: 2018-05-30

		filter_construct_transform_kernel()((float*) task->buffer.mem.device_pointer,
				                            (float*) task->storage.transform.device_pointer,
				                            (int*)   task->storage.rank.device_pointer,
                                            &task->reconstruction_state.filter_window.x,
				                            &task->rect_local.x,
                                            task->buffer.stride,
				                            task->buffer.pass_stride,
				                            task->radius,
//{{ robobeg: 2018-05-30
                                            task->temporal_radius,
                                            frame_stride,
//}} robobeg: 2018-05-30
				                            task->pca_threshold);

		return true;
	}


    bool denoising_collaborative_regression(
        //{{ robobeg: 2018-05-30
        device_ptr image_ptr,    /* Contains the values that are smoothed. */
        device_ptr guide_ptr,    /* Contains the values that are used to calculate weights. */
        device_ptr variance_ptr, /* Contains the variance of the guide image. */
        //device_ptr image2_ptr,
        //}} robobeg: 2018-05-30
        device_ptr out_ptr,       /* The filtered output is written into this image. */
        DenoisingTask *task)
    {
        mem_zero(task->storage.XtWX);
        mem_zero(task->storage.XtWY);
        int stride = task->buffer.stride;
        int w = task->buffer.width;
        int h = task->buffer.h;
        int   r = task->radius;
        int final_r = task->final_radius;
        int s = 2 * r + 1;
        int temporal_radius = task->temporal_radius;
        int final_temporal_radius = task->final_temporal_radius;
        float temporal_factor = task->temporal_factor;
        int num_frames = temporal_radius * 2 + 1;
        int frame_stride = task->buffer.frame_passes * task->buffer.pass_stride;
        //#ifdef __DENOISING_ENHANCE__
#ifndef __DENOISING_ENHANCE_DOF__
        int   f = task->btgMap[task->nlm_state.f].f;
#endif __DENOISING_ENHANCE_DOF__
        //#else __DENOISING_ENHANCE__
        //        int   f = task->nlm_state.f;
        //#endif __DENOISING_ENHANCE__
        float a = task->nlm_state.a;
        float k_2 = task->nlm_state.k_2;
        float clamp_difference = task->nlm_state.clamp_difference;

        int shift_stride = stride*h;
        //{{ robobeg: 2018-05-30
        //int num_shifts = s*s;
        int sxs = s*s;
        int num_shifts = sxs*num_frames;
        //}} robobeg: 2018-05-30
        int data_size = shift_stride*num_shifts;
        int ofs;

        task->storage.temporary_mem.alloc_to_device(2 * data_size, false);

        if (have_error())
            return false;

        float *difference = (float*)task->storage.temporary_mem.device_pointer;
        float *blurDifference = ((float*)task->storage.temporary_mem.device_pointer) + data_size;

        //float *weightAccum = (float*)task->nlm_state.temporary_0_ptr;
#ifdef __DENOISING_ENHANCE_DOF__
		int filter_offset = 0;
		int f = task->get_gaussian_filter(task->nlm_state.sigma_base, filter_offset);
		device_sub_ptr filter(task->gaussian_filter, filter_offset, 2*f+1);
		const float* filter_begin = (const float*)(*filter);
#else  __DENOISING_ENHANCE_DOF__
        const float *filterOffset = ((const float*)task->gaussian_filter.device_pointer) + task->btgMap[task->nlm_state.f].offset;
#endif __DENOISING_ENHANCE_DOF__

        //memset(weightAccum, 0, sizeof(float)*shift_stride);
        //memset(((float*)out_ptr), 0, sizeof(float)*shift_stride);
        //memset(((float*)out_ptr) + task->buffer.pass_stride, 0, sizeof(float)*shift_stride);
        //memset(((float*)out_ptr) + task->buffer.pass_stride * 2, 0, sizeof(float)*shift_stride);

        {
            const int2* radius_coords = (const int2*)task->radius_coords.device_pointer;
            int radius_coords_size = (int)task->radius_coords.size();
            int idx;
            int sx, sy, dx, dy;
            int4 local_rect;

            for (int frame = 0; frame < num_frames; frame++)
            {
                for ( idx = 0; idx < radius_coords_size; idx++)
                {
                    sx = radius_coords[idx].x;
                    sy = radius_coords[idx].y;
                    //int sy = i / s;
                    //}} robobeg: 2018-05-30
                    dx = sx - r;
                    dy = sy - r;
                    //#ifdef __DENOISING_FEATURES__

                    //#endif __DENOISING_FEATURES__
                    local_rect = make_int4(max(0, -dx), max(0, -dy), w - max(0, dx), h - max(0, dy));
                    ofs = (frame * sxs + sy*s + sx) * shift_stride;
                    filter_temporal_nlm_calc_color_difference_kernel()(dx, dy,
                        //{{ robobeg: 2018-05-31
                        frame,
                        //}} robobeg: 2018-05-31
                        (float*)guide_ptr,
                        (float*)variance_ptr,
                        difference + ofs,
                        &local_rect.x,
                        stride,
                        //{{ robobeg: 2018-05-31
                        temporal_radius,
                        temporal_factor,
                        frame_stride,
                        //}} robobeg: 2018-05-31
                        task->buffer.pass_stride,
                        //#ifndef __DENOISING_ENHANCE__
                        //                                                0,
                        //#endif  __DENOISING_ENHANCE__
                        a, k_2, clamp_difference,                   
                        task->color_weighting
                        );

#ifdef __DENOISING_ENHANCE_DOF__
                    filter_temporal_nlm_blur_kernel()       (dx, dy, difference + ofs, blurDifference + ofs, &local_rect.x, stride, f, filter_begin);
#else  __DENOISING_ENHANCE_DOF__
                    filter_temporal_nlm_blur_kernel()       (difference + ofs, blurDifference + ofs, &local_rect.x, stride, f, filterOffset);
#endif __DENOISING_ENHANCE_DOF__
                    //filter_nlm_calc_weight_kernel()(blurDifference + ofs, difference + ofs, &local_rect.x, stride, f, filterOffset);
                    //filter_nlm_blur_kernel()       (difference + ofs, blurDifference + ofs, &local_rect.x, stride, f, filterOffset);

                    filter_temporal_nlm_construct_gramian_kernel()(dx, dy,
                        //{{ robobeg: 2018-05-31
                        frame,
                        //}} robobeg: 2018-05-31
                        (const float*)image_ptr,
                        //{{ robobeg: 2018-05-31
                        //                        (float*)variance_ptr,
                        //}} robobeg: 2018-05-31
                        blurDifference + ofs,
                        difference + ofs,
                        (const float*)task->buffer.mem.device_pointer,
                        (const float*)task->storage.transform.device_pointer,
                        (int*)task->storage.rank.device_pointer,
                        (float*)task->storage.XtWX.device_pointer,
                        (float3*)task->storage.XtWY.device_pointer,
                        &task->reconstruction_state.filter_window.x,
                        &local_rect.x,
                        stride,
                        //{{ robobeg: 2018-05-31
                        temporal_radius,
                        frame_stride,
                        //}} robobeg: 2018-05-31
						f,
#ifdef __DENOISING_ENHANCE_DOF__
                        filter_begin,
#else  __DENOISING_ENHANCE_DOF__
						filterOffset,
#endif __DENOISING_ENHANCE_DOF__
                        task->buffer.pass_stride
                        );
                }
            }
        }

        filter_invert_gramian_kernel()(
            stride,
            task->buffer.pass_stride,
            (float*)0,
            (int*)task->storage.rank.device_pointer,
            (float*)task->storage.XtWX.device_pointer,
            (float3*)task->storage.XtWY.device_pointer,
            (float*)0,
            &task->reconstruction_state.filter_window.x
            );

        {
            const int2* final_radius_coords = (const int2*)task->final_radius_coords.device_pointer;
            int final_radius_coords_size = (int)task->final_radius_coords.size();
            int idx;
            int sx, sy, dx, dy;
            int4 local_rect;

            for (int frame = temporal_radius - final_temporal_radius; frame <= temporal_radius + final_temporal_radius; frame++)
            {
                for ( idx = 0; idx < final_radius_coords_size; idx++)
                {
                    sx = final_radius_coords[idx].x;
                    sy = final_radius_coords[idx].y;
                    dx = sx - r;
                    dy = sy - r;

                    local_rect = make_int4(max(0, -dx), max(0, -dy), w - max(0, dx), h - max(0, dy));

                    ofs = (frame * sxs + sy*s + sx) * shift_stride;

                    filter_temporal_nlm_accum_inverted_gramian_kernel()(dx, dy,
                        //{{ robobeg: 2018-05-31
                        frame,
                        //}} robobeg: 2018-05-31
                        difference + ofs,
                        (float*)task->buffer.mem.device_pointer,
                        (float*)task->storage.transform.device_pointer,
                        (int*)task->storage.rank.device_pointer,
                        (float3*)task->storage.XtWY.device_pointer,
                        (float*)out_ptr,
                        //(float*)weightAccum,

                        &task->reconstruction_state.filter_window.x,
                        &local_rect.x,
                        stride,
                        //{{ robobeg: 2018-05-31
                        temporal_radius,
                        final_temporal_radius,
                        frame_stride,
                        //}} robobeg: 2018-05-31
                        task->buffer.pass_stride
                        );
                }
            }
        }

        //{
        //    float* ref_image = ((float*)image_ptr) + temporal_radius * frame_stride;

        //    filter_nlm_color_normalize_kernel()(ref_image, (float*)out_ptr, weightAccum,
        //        &task->filter_local.x, stride, task->buffer.pass_stride);
        //}

        return true;
    }



	bool denoising_get_feature_var_from_pass(
//{{ robobeg: 2018-05-30
                              int frame,
//}} robobeg: 2018-05-30
                              int mean_offset,
	                           int variance_offset,
	                           device_ptr mean_ptr,
	                           device_ptr variance_ptr,
	                           DenoisingTask *task)
	{
        int iFinalTemporalRadius = task->final_temporal_radius;

        filter_get_feature_var_from_pass_kernel()(((RenderBufferInfo*)task->render_buffer_mem.host_pointer) + iFinalTemporalRadius,
//{{ robobeg: 2018-05-30
				                    //(TilesInfo*) task->tiles_mem.host_pointer,
                                    ((TilesInfo*)task->tiles_mem.host_pointer) + frame,
//}} robobeg: 2018-05-30
				                    mean_offset,
				                    variance_offset,
				                    (float*) mean_ptr,
				                    (float*) variance_ptr,
				                    &task->rect.x,
                                    task->render_buffer_pass_stride);

		return true;
	}

    bool denoising_get_var_from_pass(
        //{{ robobeg: 2018-05-30
        int frame,
        //}} robobeg: 2018-05-30
        int variance_offset,
        device_ptr variance_ptr,
        DenoisingTask *task)
    {
        int iFinalTemporalRadius = task->final_temporal_radius;

        filter_get_var_from_pass_kernel()(((RenderBufferInfo*)task->render_buffer_mem.host_pointer) + iFinalTemporalRadius,
            //{{ robobeg: 2018-05-30
            //(TilesInfo*) task->tiles_mem.host_pointer,
            ((TilesInfo*)task->tiles_mem.host_pointer) + frame,
            //}} robobeg: 2018-05-30
            variance_offset,
            (float*)variance_ptr,
            &task->rect.x,
            task->render_buffer_pass_stride);

        return true;
    }





    bool denoising_get_color_feature_var_from_pass(
        //{{ robobeg: 2018-05-30
        int frame,
        //}} robobeg: 2018-05-30
        int mean_offset,
        int variance_offset,
        device_ptr mean_ptr,
        device_ptr variance_ptr,
        DenoisingTask *task)
    {
        int iFinalTemporalRadius = task->final_temporal_radius;

        filter_get_color_feature_var_from_pass_kernel()((RenderBufferInfo*)task->render_buffer_mem.host_pointer
            + iFinalTemporalRadius,
            //{{ robobeg: 2018-05-30
            //(TilesInfo*) task->tiles_mem.host_pointer,
            ((TilesInfo*)task->tiles_mem.host_pointer) + frame,
            //}} robobeg: 2018-05-30
            mean_offset,
            variance_offset,
            (float*)mean_ptr,
            (float*)variance_ptr,
            &task->rect.x,
            task->buffer.pass_stride,
            task->render_buffer_pass_stride);

        return true;
    }

    bool denoising_set_color_feature(int iFrame, int to_pass_offset,
        device_ptr from1_ptr,
        device_ptr from1_image_ptr,
        device_ptr from2_ptr,
        device_ptr from2_image_ptr,
        DenoisingTask *task)
    {
        int iFinalTemporalRadius = task->final_temporal_radius;

        filter_set_color_feature_kernel()(((RenderBufferInfo*)task->render_buffer_mem.host_pointer) + iFrame,
            to_pass_offset,
            (float*)from1_ptr,
            (float*)from1_image_ptr,
            (float*)from2_ptr,
            (float*)from2_image_ptr,
            &task->rect.x,
            &task->filter_area.x,
            task->buffer.pass_stride,
            task->render_buffer_pass_stride);

        return true;
    }

    bool denoising_get_rgbw_from_pass(
        int frame,
        int rgbw_offset,
        device_ptr rgbw_ptr,
        DenoisingTask* task)
    {
        int iFinalTemporalRadius = task->final_temporal_radius;
        int iTemporalRadius = task->temporal_radius;

        filter_get_rgbw_from_pass_kernel()(((RenderBufferInfo*)task->render_buffer_mem.host_pointer) 
            + frame - iTemporalRadius + iFinalTemporalRadius,
            rgbw_offset,
            (float*)rgbw_ptr,
            &task->rect.x,
            &task->filter_area.x,
            task->buffer.pass_stride,
            task->render_buffer_pass_stride);

        return true;
    }

    bool denoising_set_rgbw_to_pass(
        int frame,
        int rgbw_offset,
        device_ptr rgbw_ptr,
        DenoisingTask* task)
    {
        int iFinalTemporalRadius = task->final_temporal_radius;
        int iTemporalRadius = task->temporal_radius;

        filter_set_rgbw_to_pass_kernel()(((RenderBufferInfo*)task->render_buffer_mem.host_pointer)
            + frame - iTemporalRadius + iFinalTemporalRadius,
            rgbw_offset,
            (float*)rgbw_ptr,
            &task->rect.x,
            &task->filter_area.x,
            task->buffer.pass_stride,
            task->render_buffer_pass_stride);

        return true;
    }



#ifdef __DENOISING_ENHANCE_DOF__
    bool denoising_blur_feature_var(
        device_ptr mean_ptr,
        device_ptr variance_ptr,
        device_ptr dof_ptr,
        device_ptr mean_blur_ptr,
        device_ptr variance_blur_ptr,
        float sigma_base,
        float dof,
        DenoisingTask *task)
    {
        int stride = task->buffer.stride;

        const float *filterOffset = (const float*)task->gaussian_filter.device_pointer;
        float *mean_tmp = (float*)task->temporary_0_ptr;
        float *variance_tmp = (float*)task->temporary_1_ptr;

        filter_blur_feature_var_vertical_kernel()((const float*)mean_ptr, (const float*)variance_ptr, (const float*)dof_ptr
            , mean_tmp, variance_tmp, &task->rect_local.x, stride, sigma_base, dof, filterOffset);
        filter_blur_feature_var_horizontal_kernel()(mean_tmp, variance_tmp, (const float*)dof_ptr
            , (float*)mean_blur_ptr, (float*)variance_blur_ptr, &task->rect_local.x, stride, sigma_base, dof, filterOffset);

        return true;
    }

    bool denoising_blur_color_feature_var(
        device_ptr mean_ptr,
        device_ptr variance_ptr,
        device_ptr dof_ptr,
        device_ptr mean_blur_ptr,
        device_ptr variance_blur_ptr,
        float sigma_base,
        float dof,
        DenoisingTask *task)
    {
        int stride = task->buffer.stride;
        int pass_stride = task->buffer.pass_stride;

        const float *filterOffset = (const float*)task->gaussian_filter.device_pointer;
        float *mean_tmp = (float*)task->temporary_0_ptr;
        float *variance_tmp = (float*)task->temporary_3_ptr;

        filter_blur_color_feature_var_vertical_kernel()((const float*)mean_ptr, (const float*)variance_ptr, (const float*)dof_ptr
            , mean_tmp, variance_tmp, &task->rect_local.x, stride, pass_stride, sigma_base, dof, filterOffset);
        filter_blur_color_feature_var_horizontal_kernel()(mean_tmp, variance_tmp, (const float*)dof_ptr
            , (float*)mean_blur_ptr, (float*)variance_blur_ptr, &task->rect_local.x, stride, pass_stride, sigma_base, dof, filterOffset);

        return true;
    }
#endif __DENOISING_ENHANCE_DOF__


    bool  denoising_finalize(DenoisingTask *task)
    {
        return true;
    }


    void path_trace(DeviceTask &task, DenoisingTask &denoise, RenderTile &tile, KernelGlobals *kg)
	{
		scoped_timer timer(&tile.buffers->render_time);

 		float *render_buffer = (float*)tile.buffer;

		int start_sample = tile.start_sample;
		int end_sample = tile.start_sample + tile.num_samples;

        {
            for (int sample = start_sample; sample < end_sample; sample++) {
                //{{ robobeg : 2017-10-24
                if (have_error() == true)
                    break;
                //}} robobeg : 2017-10-24
                if (task.get_cancel() || task_pool.canceled()) {
                    if (task.need_finish_queue == false)
                        break;
                }

                for (int dy = 0; dy < tile.h; dy++) {
                    for (int dx = 0; dx < tile.w; dx++)
                    {
                        int x = tile.x + dx;
                        int y = tile.y + dy;

//if (x != 576 || y != 468)
//    continue;

                        float* buffer = render_buffer + (tile.offset + x + y * tile.stride) * kg->__data.film.pass_stride;
                        path_trace_kernel()(kg, buffer,
                            sample, x, y
                            );
                    }
                }

                tile.sample = sample + 1;
//{{ robobeg: 2018-03-29
                if (tile.buffers)
                    tile.buffers->mark_device_data_modified();
//}} robobeg: 2018-03-29
//{{ robobeg: 2018-06-25
                //task.update_progress(&tile, tile.w*tile.h);
                task.update_progress(&tile, tile.w*tile.h, 0);
//}} robobeg: 2018-06-25
            }
        }
	}

//{{ robobeg: 2018-05-25
    //void denoise(DeviceTask &task, DenoisingTask& denoising, RenderTile &tile, KernelGlobals *kg)
    void denoise(const DeviceTask &task, DenoisingTask& denoising, vector<RenderTile>& vecrtiles, RenderTile &tile, KernelGlobals *kg)
//}} robobeg: 2018-05-25
	{

		tile.sample = tile.start_sample + tile.num_samples;

//		denoising.functions.construct_transform = function_bind(&CPUDevice::denoising_construct_transform, this, &denoising);
////{{ robobeg: 2018-01-15
//		//denoising.functions.reconstruct = function_bind(&CPUDevice::denoising_reconstruct, this, _1, _2, _3, &denoising);
//        denoising.functions.collaborative_regression = function_bind(&CPUDevice::denoising_collaborative_regression, this, _1, _2, _3, _4, _5, &denoising);
//        //denoising.functions.reconstruct = function_bind(&CPUDevice::denoising_reconstruct, this, _1, _2, _3, _4, &denoising);
////}} robobeg: 2018-01-15
////{{ robobeg: 2018-03-21
//        denoising.functions.divide_a_b = function_bind(&CPUDevice::denoising_divide_a_b, this, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, &denoising);
////}} robobeg: 2018-03-21
//		denoising.functions.non_local_means = function_bind(&CPUDevice::denoising_non_local_means, this, _1, _2, _3, _4, &denoising);
//        //denoising.functions.non_local_means_for_color = function_bind(&CPUDevice::denoising_non_local_means_for_color, this, _1, _2, _3, _4, &denoising);
//		denoising.functions.combine_halves = function_bind(&CPUDevice::denoising_combine_halves, this, _1, _2, _3, _4, _5, _6, &denoising);
//        denoising.functions.set_feature = function_bind(&CPUDevice::denoising_set_feature, this, _1, _2, &denoising);
//        denoising.functions.set_color_feature = function_bind(&CPUDevice::denoising_set_color_feature, this, _1, _2, _3, &denoising);
//        denoising.functions.get_feature_var_from_pass = function_bind(&CPUDevice::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, &denoising);
//        denoising.functions.copy_feature = function_bind(&CPUDevice::denoising_copy_feature, this, _1, _2, &denoising);
//        denoising.functions.average_feature = function_bind(&CPUDevice::denoising_average_feature, this, _1, _2, _3, _4, &denoising);
//        denoising.functions.average_color_feature = function_bind(&CPUDevice::denoising_average_color_feature, this, _1, _2, _3, _4, &denoising);
////#ifdef __DENOISING_ENHANCE__
////        denoising.functions.calc_min_max = function_bind(&CPUDevice::denoising_calc_min_max, this, _1, _2, _3, _4, &denoising);
////#endif  __DENOISING_ENHANCE__
////{{ robobeg: 2018-01-15
//		//denoising.functions.detect_outliers = function_bind(&CPUDevice::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
//        //denoising.functions.detect_outliers = function_bind(&CPUDevice::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
////}} robobeg: 2018-01-15
//		denoising.functions.set_tiles = function_bind(&CPUDevice::denoising_set_tiles, this, _1, &denoising);
//
//        denoising.functions.finalize = function_bind(&CPUDevice::denoising_finalize, this, &denoising);

		denoising.filter_area = make_int4(tile.x, tile.y, tile.w, tile.h);
//{{ robobeg: 2018-03-21
		//denoising.render_buffer.samples = tile.sample;
//}} robobeg: 2018-03-21
#ifdef __DENOISING_ENHANCE_DOF__
		denoising.m_bProcessDOF = kernel_utils_is_use_denoising_dof(&kernel_globals.__data.cam);
#endif __DENOISING_ENHANCE_DOF__
//{{ robobeg: 2018-05-25
		//RenderTile rtiles[9];
		//rtiles[4] = tile;
//}} robobeg: 2018-05-25

//{{ robobeg: 2018-05-25
        task.map_neighbor_tiles(vecrtiles, &tile, this);
        //denoising.tiles_from_rendertiles(rtiles);
        //denoising.init_from_devicetask(task);
        denoising.init_from_devicetask(vecrtiles);

        denoising.run_denoising();
        //task.unmap_neighbor_tiles(rtiles, this);

//{{ robobeg: 2018-05-29
        int icframe = task.denoising_temporal_radius;
        int icfinal_temporal = task.denoising_final_temporal_radius;
        for (int i = icframe - icfinal_temporal; i <= icframe + icfinal_temporal; i++)
        {
            int icindex = i * 9 + 4;
            if (icindex >= 0 && icindex < vecrtiles.size() && vecrtiles[icindex].buffers != nullptr)
            {
                vecrtiles[icindex].buffers->set_host_data_updated();
            }
        }
//}} robobeg: 2018-05-29
	}

	void thread_render(DeviceTask& task)
	{
//{{ robobeg : 2017-10-24
        if (have_error() == true)
            return;
//}} robobeg : 2017-10-24
		if(task_pool.canceled())
        {
			if(task.need_finish_queue == false)
				return;
		}

		/* allocate buffer for kernel globals */
		device_only_memory<KernelGlobals> kgbuffer(this, "kernel_globals");
		kgbuffer.alloc_to_device(1);

		KernelGlobals *kg = new ((void*) kgbuffer.device_pointer) KernelGlobals(thread_kernel_globals_init());

		CPUSplitKernel *split_kernel = NULL;
		if(use_split_kernel) {
			split_kernel = new CPUSplitKernel(this);
            if (!split_kernel->load_kernels(requested_features)) {
				thread_kernel_globals_free((KernelGlobals*)kgbuffer.device_pointer);
				kgbuffer.free();
				delete split_kernel;
				return;
			}
		}

		RenderTile tile;
		DenoisingTask denoising(this, task);
//{{ robobeg: 2018-05-25
        int iNumFrames = task.denoising_temporal_radius* 2 + 1;
        vector<RenderTile> vecrtiles;
        vecrtiles.resize(iNumFrames * 9);
        {
            denoising.functions.construct_transform = function_bind(&CPUDevice::denoising_construct_transform, this, &denoising);
            //{{ robobeg: 2018-01-15
            //denoising.functions.reconstruct = function_bind(&CPUDevice::denoising_reconstruct, this, _1, _2, _3, &denoising);
            denoising.functions.collaborative_regression = function_bind(&CPUDevice::denoising_collaborative_regression, this, _1, _2, _3, _4, &denoising);
            
            //denoising.functions.reconstruct = function_bind(&CPUDevice::denoising_reconstruct, this, _1, _2, _3, _4, &denoising);
            //}} robobeg: 2018-01-15
            //{{ robobeg: 2018-03-21
            //denoising.functions.divide_a_b = function_bind(&CPUDevice::denoising_divide_a_b, this, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, &denoising);
            //}} robobeg: 2018-03-21
            denoising.functions.non_local_means = function_bind(&CPUDevice::denoising_non_local_means, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.non_local_means_for_color = function_bind(&CPUDevice::denoising_non_local_means_for_color, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.combine_halves = function_bind(&CPUDevice::denoising_combine_halves, this, _1, _2, _3, _4, _5, _6, &denoising);
            //denoising.functions.set_feature = function_bind(&CPUDevice::denoising_set_feature, this, _1, _2, &denoising);
            denoising.functions.set_color_feature = function_bind(&CPUDevice::denoising_set_color_feature, this, _1, _2, _3, _4, _5, _6, &denoising);
//{{ robobeg: 2018-05-30
            //denoising.functions.get_feature_var_from_pass = function_bind(&CPUDevice::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, &denoising);
            denoising.functions.get_feature_var_from_pass = function_bind(&CPUDevice::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, _5, &denoising);
            denoising.functions.get_var_from_pass = function_bind(&CPUDevice::denoising_get_var_from_pass, this, _1, _2, _3, &denoising);
            denoising.functions.get_color_feature_var_from_pass = function_bind(&CPUDevice::denoising_get_color_feature_var_from_pass, this, _1, _2, _3, _4, _5, &denoising);

            denoising.functions.get_rgbw_from_pass = function_bind(&CPUDevice::denoising_get_rgbw_from_pass, this, _1, _2, _3, &denoising);
            denoising.functions.set_rgbw_to_pass = function_bind(&CPUDevice::denoising_set_rgbw_to_pass, this, _1, _2, _3, &denoising);

#ifdef __DENOISING_ENHANCE_DOF__
            denoising.functions.blur_feature_var = function_bind(&CPUDevice::denoising_blur_feature_var, this, _1, _2, _3, _4, _5, _6, _7, &denoising);
            denoising.functions.blur_color_feature_var = function_bind(&CPUDevice::denoising_blur_color_feature_var, this, _1, _2, _3, _4, _5, _6, _7, &denoising);
#endif __DENOISING_ENHANCE_DOF__


//}} robobeg: 2018-05-30
            //denoising.functions.copy_feature = function_bind(&CPUDevice::denoising_copy_feature, this, _1, _2, &denoising);
            //denoising.functions.average_feature = function_bind(&CPUDevice::denoising_average_feature, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.average_color_feature = function_bind(&CPUDevice::denoising_average_color_feature, this, _1, _2, _3, _4, &denoising);
            //#ifdef __DENOISING_ENHANCE__
            //        denoising.functions.calc_min_max = function_bind(&CPUDevice::denoising_calc_min_max, this, _1, _2, _3, _4, &denoising);
            //#endif  __DENOISING_ENHANCE__
            //{{ robobeg: 2018-01-15
            //denoising.functions.detect_outliers = function_bind(&CPUDevice::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.detect_outliers = function_bind(&CPUDevice::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
            //}} robobeg: 2018-01-15
            denoising.functions.set_tiles = function_bind(&CPUDevice::denoising_set_tiles, this, _1, &denoising);

            denoising.functions.finalize = function_bind(&CPUDevice::denoising_finalize, this, &denoising);
        }
//}} robobeg: 2018-05-25

		while(task.acquire_tile(this, tile)) {
			if(tile.task == RenderTile::PATH_TRACE) {
				if(use_split_kernel) {
					device_only_memory<uchar> void_buffer(this, "void_buffer");
					split_kernel->path_trace(&task, tile, kgbuffer, void_buffer);
				}
				else {
                    path_trace(task, denoising, tile, kg);
				}

//{{ robobeg: 2018-03-29
                if (tile.buffers)
                    tile.buffers->copy_from_device();
//}} robobeg: 2018-03-29

			}
			else if(tile.task == RenderTile::DENOISE) 
            {
//{{ robobeg: 2018-05-25
                //denoise(task, denoising, tile, kg);
                denoise(task, denoising, vecrtiles, tile, kg);

                if (tile.buffers)
                    tile.buffers->copy_from_device();

//{{ robobeg: 2018-06-25
                //task.update_progress(&tile, tile.w*tile.h);
                task.update_progress(&tile, 0, tile.w*tile.h);
//}} robobeg: 2018-06-25
//}} robobeg: 2018-05-25
			}

			task.release_tile(tile);
//{{ robobeg : 2017-10-24
            if (have_error() == true)
                break;
//}} robobeg : 2017-10-24
			if(task_pool.canceled())
            {
				if(task.need_finish_queue == false)
					break;
			}
		}
//{{ robobeg: 2018-05-25
        task.unmap_neighbor_tiles(vecrtiles, this);
//}} robobeg: 2018-05-25
		thread_kernel_globals_free((KernelGlobals*)kgbuffer.device_pointer);
		kg->~KernelGlobals();
		kgbuffer.free();
		delete split_kernel;
	}

	void thread_film_convert(DeviceTask& task)
	{
		float sample_scale = 1.0f/(task.sample + 1);

		if(task.rgba_half) {
			for(int y = task.y; y < task.y + task.h; y++)
				for(int x = task.x; x < task.x + task.w; x++)
					convert_to_half_float_kernel()(&kernel_globals, (uchar4*)task.rgba_half, (float*)task.buffer,
					                               sample_scale, x, y, task.offset, task.stride);
		}
		else {
			for(int y = task.y; y < task.y + task.h; y++)
				for(int x = task.x; x < task.x + task.w; x++)
					convert_to_byte_kernel()(&kernel_globals, (uchar4*)task.rgba_byte, (float*)task.buffer,
					                         sample_scale, x, y, task.offset, task.stride);

		}
	}

	void thread_shader(DeviceTask& task)
	{
		KernelGlobals kg = kernel_globals;

//#ifdef WITH_OSL
//		OSLShader::thread_init(&kg, &kernel_globals, &osl_globals);
//#endif
		for(int sample = 0; sample < task.num_samples; sample++) {
			for(int x = task.shader_x; x < task.shader_x + task.shader_w; x++)
				shader_kernel()(&kg,
				                (uint4*)task.shader_input,
				                (float4*)task.shader_output,
				                task.shader_eval_type,
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
                                //task.shader_filter,
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
				                x,
				                task.offset,
				                sample);

			if(task.get_cancel() || task_pool.canceled())
				break;

			task.update_progress(NULL);

		}

//#ifdef WITH_OSL
//		OSLShader::thread_free(&kg);
//#endif
	}

	int get_split_task_count(DeviceTask& task)
	{
		if(task.type == DeviceTask::SHADER)
			return task.get_subtask_count(info.cpu_threads, 256);
		else
			return task.get_subtask_count(info.cpu_threads);
	}

	void task_add(DeviceTask& task)
	{
		/* Load texture info. */
		load_texture_info();

		/* split task into smaller ones */
		list<DeviceTask> tasks;

		if(task.type == DeviceTask::SHADER)
			task.split(tasks, info.cpu_threads, 256);
		else
			task.split(tasks, info.cpu_threads);

		foreach(DeviceTask& task, tasks)
        {
//{{ robobeg : 2017-10-23
            //task_pool.push(new CPUDeviceTask(this, task));
            std::shared_ptr<Task> spTask(new CPUDeviceTask(this, task));
			//task_pool.push(new CPUDeviceTask(this, task));
            task_pool.push(spTask);
//}} robobeg : 2017-10-23
        }
	}

//{{ robobeg : 2017-10-23
	//void task_wait()
    bool task_wait(bool bAsync)
//}} robobeg : 2017-10-23
	{
//{{ robobeg : 2017-10-23
		//task_pool.wait_work();
        return task_pool.wait(bAsync);
//}} robobeg : 2017-10-23
	}

//{{ robobeg : 2017-10-23
	//void task_cancel()
    bool task_cancel(bool bAsync)
//}} robobeg : 2017-10-23
	{
//{{ robobeg : 2017-10-23
		//task_pool.cancel();
        return task_pool.cancel(bAsync);
//}} robobeg : 2017-10-23
	}

//{{ robobeg : 2017-10-23
    bool task_is_canceling__threadsafe()
    {
        return task_pool.canceled() || have_error();
    }
//}} robobeg : 2017-10-23

protected:
	inline KernelGlobals thread_kernel_globals_init()
	{
		KernelGlobals kg = kernel_globals;
		kg.transparent_shadow_intersections = NULL;
		const int decoupled_count = sizeof(kg.decoupled_volume_steps) /
		                            sizeof(*kg.decoupled_volume_steps);
		for(int i = 0; i < decoupled_count; ++i) {
			kg.decoupled_volume_steps[i] = NULL;
		}
		kg.decoupled_volume_steps_index = 0;
//#ifdef WITH_OSL
//		OSLShader::thread_init(&kg, &kernel_globals, &osl_globals);
//#endif
		return kg;
	}

	inline void thread_kernel_globals_free(KernelGlobals *kg)
	{
		if(kg == NULL) {
			return;
		}

		if(kg->transparent_shadow_intersections != NULL) {
			free(kg->transparent_shadow_intersections);
		}
		const int decoupled_count = sizeof(kg->decoupled_volume_steps) /
		                            sizeof(*kg->decoupled_volume_steps);
		for(int i = 0; i < decoupled_count; ++i) {
			if(kg->decoupled_volume_steps[i] != NULL) {
				free(kg->decoupled_volume_steps[i]);
			}
		}
//#ifdef WITH_OSL
//		OSLShader::thread_free(kg);
//#endif
	}

	virtual bool load_kernels(const DeviceRequestedFeatures& requested_features_) 
    {
		requested_features = requested_features_;

		return true;
	}
};

/* split kernel */

class CPUSplitKernelFunction : public SplitKernelFunction {
public:
	CPUDevice* device;
	void (*func)(KernelGlobals *kg, KernelData *data);

	CPUSplitKernelFunction(CPUDevice* device) : device(device), func(NULL) {}
	~CPUSplitKernelFunction() {}

	virtual bool enqueue(const KernelDimensions& dim, device_memory& kernel_globals, device_memory& data)
	{
		if(!func) {
			return false;
		}

		KernelGlobals *kg = (KernelGlobals*)kernel_globals.device_pointer;
		kg->global_size = make_int2(dim.global_size[0], dim.global_size[1]);

		for(int y = 0; y < dim.global_size[1]; y++) {
			for(int x = 0; x < dim.global_size[0]; x++) {
				kg->global_id = make_int2(x, y);

				func(kg, (KernelData*)data.device_pointer);
			}
		}

		return true;
	}
};

CPUSplitKernel::CPUSplitKernel(CPUDevice *device) : DeviceSplitKernel(device), device(device)
{
}

bool CPUSplitKernel::enqueue_split_kernel_data_init(const KernelDimensions& dim,
                                                    RenderTile& rtile,
                                                    int num_global_elements,
                                                    device_memory& kernel_globals,
                                                    device_memory& data,
                                                    device_memory& split_data,
                                                    device_memory& ray_state,
                                                    device_memory& queue_index,
                                                    device_memory& use_queues_flags,
                                                    device_memory& work_pool_wgs)
{
	KernelGlobals *kg = (KernelGlobals*)kernel_globals.device_pointer;
	kg->global_size = make_int2(dim.global_size[0], dim.global_size[1]);

	for(int y = 0; y < dim.global_size[1]; y++) {
		for(int x = 0; x < dim.global_size[0]; x++) {
			kg->global_id = make_int2(x, y);

			device->data_init_kernel()((KernelGlobals*)kernel_globals.device_pointer,
			                           (KernelData*)data.device_pointer,
			                           (void*)split_data.device_pointer,
			                           num_global_elements,
			                           (char*)ray_state.device_pointer,
			                           rtile.start_sample,
			                           rtile.start_sample + rtile.num_samples,
			                           rtile.x,
			                           rtile.y,
			                           rtile.w,
			                           rtile.h,
			                           rtile.offset,
			                           rtile.stride,
			                           (int*)queue_index.device_pointer,
			                           dim.global_size[0] * dim.global_size[1],
			                           (char*)use_queues_flags.device_pointer,
			                           (uint*)work_pool_wgs.device_pointer,
			                           rtile.num_samples,
			                           (float*)rtile.buffer);
		}
	}

	return true;
}

SplitKernelFunction* CPUSplitKernel::get_split_kernel_function(const string& kernel_name,
                                                               const DeviceRequestedFeatures&)
{
	CPUSplitKernelFunction *kernel = new CPUSplitKernelFunction(device);

	kernel->func = device->split_kernels[kernel_name]();
	if(!kernel->func) {
		delete kernel;
		return NULL;
	}

	return kernel;
}

int2 CPUSplitKernel::split_kernel_local_size()
{
	return make_int2(1, 1);
}

int2 CPUSplitKernel::split_kernel_global_size(device_memory& /*kg*/, device_memory& /*data*/, DeviceTask * /*task*/) {
	return make_int2(1, 1);
}

uint64_t CPUSplitKernel::state_buffer_size(device_memory& kernel_globals, device_memory& /*data*/, size_t num_threads) {
	KernelGlobals *kg = (KernelGlobals*)kernel_globals.device_pointer;

	return split_data_buffer_size(kg, num_threads);
}

//{{ robobeg : 2017-10-17
//Device *device_cpu_create(DeviceInfo& info, Stats &stats, bool background)
Device *device_cpu_create(DeviceInfo& info, bool background)
//}} robobeg : 2017-10-17
{
	return new CPUDevice(info, /*stats,*/ background);
}

void device_cpu_info(vector<DeviceInfo>& devices)
{
	DeviceInfo info;

	info.type = DEVICE_CPU;
	info.description = system_cpu_brand_string();
	info.id = "CPU";
	info.num = 0;
	info.advanced_shading = true;
	info.bvh_layout_mask = BVH_LAYOUT_BVH2;
	if (system_cpu_support_sse2()) {
		info.bvh_layout_mask |= BVH_LAYOUT_BVH4;
	}
	info.has_volume_decoupled = true;
	info.has_osl = true;
	info.has_half_images = true;

	devices.insert(devices.begin(), info);
}

string device_cpu_capabilities(void)
{
	string capabilities = "";
	capabilities += system_cpu_support_sse2() ? "SSE2 " : "";
	capabilities += system_cpu_support_sse3() ? "SSE3 " : "";
	capabilities += system_cpu_support_sse41() ? "SSE41 " : "";
	capabilities += system_cpu_support_avx() ? "AVX " : "";
	capabilities += system_cpu_support_avx2() ? "AVX2" : "";
	if(capabilities[capabilities.size() - 1] == ' ')
		capabilities.resize(capabilities.size() - 1);
	return capabilities;
}

CCL_NAMESPACE_END
