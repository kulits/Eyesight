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

#ifdef WITH_CYCLES_DEVICE_OPENCL

#include "device/opencl/opencl.h"

#include "render/buffers.h"

#include "kernel/kernel_types.h"

#include "util/util_md5.h"
#include "util/util_path.h"
#include "util/util_time.h"

CCL_NAMESPACE_BEGIN

class OpenCLDeviceMegaKernel : public OpenCLDeviceBase
{
public:
	OpenCLProgram path_trace_program;

//{{ robobeg : 2017-10-17
	//OpenCLDeviceMegaKernel(DeviceInfo& info, Stats &stats, bool background_)
	//: OpenCLDeviceBase(info, stats, background_),
	OpenCLDeviceMegaKernel(DeviceInfo& info, bool background_)
	: OpenCLDeviceBase(info, background_),
//}} robobeg : 2017-10-17
	  path_trace_program(this, "megakernel", "kernel.cl", "-D__COMPILE_ONLY_MEGAKERNEL__ ")
	{
	}

	virtual bool show_samples() const {
		return true;
	}

	virtual bool load_kernels(const DeviceRequestedFeatures& /*requested_features*/,
	                          vector<OpenCLProgram*> &programs)
	{
		path_trace_program.add_kernel(ustring("path_trace"));
		programs.push_back(&path_trace_program);
		return true;
	}

	~OpenCLDeviceMegaKernel()
	{
		task_pool.stop();
		path_trace_program.release();
	}

    void path_trace(RenderTile& rtile, int sample)
	{
		scoped_timer timer(&rtile.buffers->render_time);

		/* Cast arguments to cl types. */
		cl_mem d_data = CL_MEM_PTR(const_mem_map["__data"]->device_pointer);
		cl_mem d_buffer = CL_MEM_PTR(rtile.buffer);
		cl_int d_x = rtile.x;
		cl_int d_y = rtile.y;
		cl_int d_w = rtile.w;
		cl_int d_h = rtile.h;
		cl_int d_offset = rtile.offset;
		cl_int d_stride = rtile.stride;

		/* Sample arguments. */
		cl_int d_sample = sample;

		cl_kernel ckPathTraceKernel = path_trace_program(ustring("path_trace"));

		cl_uint start_arg_index =
			kernel_set_args(ckPathTraceKernel,
			                0,
			                d_data,
			                d_buffer);

		set_kernel_arg_buffers(ckPathTraceKernel, &start_arg_index);

		start_arg_index += kernel_set_args(ckPathTraceKernel,
		                                   start_arg_index,
		                                   d_sample,
		                                   d_x,
		                                   d_y,
		                                   d_w,
		                                   d_h,
		                                   d_offset,
		                                   d_stride
                                           );

		enqueue_kernel(ckPathTraceKernel, d_w, d_h);
	}


//{{ robobeg: 2018-05-29
    void thread_run(DeviceTask *task)
    {
        if(task->type == DeviceTask::FILM_CONVERT) {
            film_convert(*task, task->buffer, task->rgba_byte, task->rgba_half);
        }
        else if(task->type == DeviceTask::SHADER) {
            shader(*task);
        }
        else if(task->type == DeviceTask::RENDER) {
            thread_render(*task);
        }
    }

    void thread_render(DeviceTask& task)
    {
		RenderTile tile;
        DenoisingTask denoising(this, task);
//{{ robobeg: 2018-05-25
        int iNumFrames = task.denoising_temporal_radius* 2 + 1;
        vector<RenderTile> vecrtiles;
        vecrtiles.resize(iNumFrames * 9);
        {
            denoising.functions.set_tiles = function_bind(&OpenCLDeviceBase::denoising_set_tiles, this, _1, &denoising);
            denoising.functions.construct_transform = function_bind(&OpenCLDeviceBase::denoising_construct_transform, this, &denoising);
            //{{ robobeg: 2018-01-14
            //denoising.functions.reconstruct = function_bind(&OpenCLDeviceBase::denoising_reconstruct, this, _1, _2, _3, &denoising);
            denoising.functions.collaborative_regression = function_bind(&OpenCLDeviceBase::denoising_collaborative_regression, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.reconstruct = function_bind(&OpenCLDeviceBase::denoising_reconstruct, this, _1, _2, _3, _4, &denoising);
            //}} robobeg: 2018-01-14
            //{{ robobeg: 2018-03-21  
            //denoising.functions.divide_a_b = function_bind(&OpenCLDeviceBase::denoising_divide_a_b, this, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, &denoising);
            //}} robobeg: 2018-03-21    
            denoising.functions.non_local_means = function_bind(&OpenCLDeviceBase::denoising_non_local_means, this, _1, _2, _3, _4, &denoising);
            
            //denoising.functions.non_local_means_for_color = function_bind(&OpenCLDeviceBase::denoising_non_local_means_for_color, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.combine_halves = function_bind(&OpenCLDeviceBase::denoising_combine_halves, this, _1, _2, _3, _4, _5, _6, &denoising);
            //denoising.functions.set_feature = function_bind(&OpenCLDeviceBase::denoising_set_feature, this, _1, _2, &denoising);
            denoising.functions.set_color_feature = function_bind(&OpenCLDeviceBase::denoising_set_color_feature, this, _1, _2, _3, _4, _5, _6, &denoising);
//{{ robobeg: 2018-05-30
            //denoising.functions.get_feature_var_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, &denoising);
            denoising.functions.get_feature_var_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, _5, &denoising);
            denoising.functions.get_var_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_var_from_pass, this, _1, _2, _3, &denoising);
            denoising.functions.get_color_feature_var_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_color_feature_var_from_pass, this, _1, _2, _3, _4, _5, &denoising);

            denoising.functions.get_rgbw_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_rgbw_from_pass, this, _1, _2, _3, &denoising);
            denoising.functions.set_rgbw_to_pass = function_bind(&OpenCLDeviceBase::denoising_set_rgbw_to_pass, this, _1, _2, _3, &denoising);

#ifdef __DENOISING_ENHANCE_DOF__
            denoising.functions.blur_feature_var = function_bind(&OpenCLDeviceBase::denoising_blur_feature_var, this, _1, _2, _3, _4, _5, _6, _7, &denoising);
            denoising.functions.blur_color_feature_var = function_bind(&OpenCLDeviceBase::denoising_blur_color_feature_var, this, _1, _2, _3, _4, _5, _6, _7, &denoising);
#endif __DENOISING_ENHANCE_DOF__

//}} robobeg: 2018-05-30
            //denoising.functions.copy_feature = function_bind(&OpenCLDeviceBase::denoising_copy_feature, this, _1, _2, &denoising);
            //denoising.functions.average_feature = function_bind(&OpenCLDeviceBase::denoising_average_feature, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.average_color_feature = function_bind(&OpenCLDeviceBase::denoising_average_color_feature, this, _1, _2, _3, _4, &denoising);
            //#ifdef __DENOISING_ENHANCE__
            //    denoising.functions.calc_min_max = function_bind(&OpenCLDeviceBase::denoising_calc_min_max, this, _1, _2, _3, _4, &denoising);
            //#endif  __DENOISING_ENHANCE__
            //{{ robobeg: 2018-01-015
            //denoising.functions.detect_outliers = function_bind(&OpenCLDeviceBase::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
            //denoising.functions.detect_outliers = function_bind(&OpenCLDeviceBase::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
            //}} robobeg: 2018-01-015
            denoising.functions.finalize = function_bind(&OpenCLDeviceBase::denoising_finalize, this, &denoising);
        }
//}} robobeg: 2018-05-25

		/* Keep rendering tiles until done. */
		while(task.acquire_tile(this, tile)) {
			if(tile.task == RenderTile::PATH_TRACE) {
				int start_sample = tile.start_sample;
				int end_sample = tile.start_sample + tile.num_samples;
                {
					for(int sample = start_sample; sample < end_sample; sample++) {
						if(task.get_cancel()) {
							if(task.need_finish_queue == false)
								break;
						}

                        path_trace(tile, sample);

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
				/* Complete kernel execution before release tile */
				/* This helps in multi-device render;
					* The device that reaches the critical-section function
					* release_tile waits (stalling other devices from entering
					* release_tile) for all kernels to complete. If device1 (a
					* slow-render device) reaches release_tile first then it would
					* stall device2 (a fast-render device) from proceeding to render
					* next tile.
					*/
				clFinish(cqCommandQueue);

//{{ robobeg: 2018-03-29
                if (tile.buffers)
                    tile.buffers->copy_from_device();
//}} robobeg: 2018-03-29

			}
			else if(tile.task == RenderTile::DENOISE) {
//{{ robobeg: 2018-05-25
				//tile.sample = tile.start_sample + tile.num_samples;
				denoise(*task, denoising, vecrtiles, tile);

                if (tile.buffers)
                    tile.buffers->copy_from_device();

//}} robobeg: 2018-05-25
//{{ robobeg: 2018-06-25
				//task.update_progress(&tile, tile.w*tile.h);
                task.update_progress(&tile, 0, tile.w*tile.h);
//}} robobeg: 2018-06-25

			}
////{{ robobeg: 2018-03-29
//                if (tile.buffers)
//                    tile.buffers->copy_from_device();
////}} robobeg: 2018-03-29
			task.release_tile(tile);
		}

//{{ robobeg: 2018-05-25
        task.unmap_neighbor_tiles(vecrtiles, this);
//}} robobeg: 2018-05-25

	}
//}} robobeg: 2018-05-29
	bool is_split_kernel()
	{
		return false;
	}
};

//{{ robobeg : 2017-10-17
//Device *opencl_create_mega_device(DeviceInfo& info, Stats& stats, bool background)
Device *opencl_create_mega_device(DeviceInfo& info, bool background)
//}} robobeg : 2017-10-17
{
	return new OpenCLDeviceMegaKernel(info, /*stats,*/background);
}

CCL_NAMESPACE_END

#endif
