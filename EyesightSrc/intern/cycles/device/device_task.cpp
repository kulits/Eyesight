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

#include "device/device_task.h"

#include "render/buffers.h"

#include "util/util_algorithm.h"
#include "util/util_time.h"

CCL_NAMESPACE_BEGIN

/* Device Task */

DeviceTask::DeviceTask(Type type_)
: type(type_), x(0), y(0), w(0), h(0), rgba_byte(0), rgba_half(0), buffer(0),
  sample(0), num_samples(1),
  shader_input(0), shader_output(0),
  shader_eval_type(0), 
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
  //shader_filter(0), 
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
  shader_x(0), shader_w(0)
{
	last_update_time = time_dt();


    offset = 0;
    stride = 0;
    passes_size = 0;
//{{ robobeg: 2018-05-06
    denoising_color_weighting = COLOR_WEIGHTING_LUMINANCE;
//}} robobeg: 2018-05-06
    denoising_radius = 0;
    denoising_final_radius = 0;
    denoising_temporal_radius = 0;
    denoising_final_temporal_radius = 0;
    denoising_temporal_factor = 1.f;
    denoising_strength = 0.f;
    denoising_clean_strength = 0.f;
    denoising_ao_strength = 0.f;
    denoising_feature_strength = 0.f;
    //denoising_shadow_strength = 0.f;
    denoising_etc_strength = 0.f;
//{{ robobeg: 2019-09-24, DENOISE EHNAHCE DOF
    denoising_dof_radius = FLT_MAX;
    denoising_clean_dof_radius = FLT_MAX;
    denoising_ao_dof_radius = FLT_MAX;
    denoising_etc_dof_radius = FLT_MAX;
//}} robobeg: 2019-09-24, DENOISE EHNAHCE DOF
    denoising_relative_pca = false;
    denoising_clamp_difference = 0.f;
    denoising_clean_clamp_difference = 0.f;
    denoising_ao_clamp_difference = 0.f;
    denoising_feature_clamp_difference = 0.f;
    denoising_ao_offset = 0;
    pass_stride = 0;
    pass_denoising_data = 0;
    denoising_flags = 0;
    need_finish_queue = false;
    requested_tile_size = make_int2(0, 0);
//{{ robobeg: 2018-04-01
    subtask = false;
    //keep_tile_buffers = false;
    benchmark = false;
    device_occupation = 256;
    update_frame = -1;
//}} robobeg: 2018-04-01
}

int DeviceTask::get_subtask_count(int num, int max_size)
{
	if(max_size != 0) {
		int max_size_num;

		if(type == SHADER) {
			max_size_num = (shader_w + max_size - 1)/max_size;
		}
		else {
			max_size = max(1, max_size/w);
			max_size_num = (h + max_size - 1)/max_size;
		}

		num = max(max_size_num, num);
	}

	if(type == SHADER) {
		num = min(shader_w, num);
	}
	else if(type == RENDER) {
	}
	else {
		num = min(h, num);
	}

	return num;
}

void DeviceTask::split(list<DeviceTask>& tasks, int num, int max_size)
{
	num = get_subtask_count(num, max_size);

	if(type == SHADER) {
		for(int i = 0; i < num; i++) {
			int tx = shader_x + (shader_w/num)*i;
			int tw = (i == num-1)? shader_w - i*(shader_w/num): shader_w/num;

			DeviceTask task = *this;

			task.shader_x = tx;
			task.shader_w = tw;

			tasks.push_back(task);
		}
	}
	else if(type == RENDER) {
		for(int i = 0; i < num; i++)
			tasks.push_back(*this);
	}
	else {
		for(int i = 0; i < num; i++) {
			int ty = y + (h/num)*i;
			int th = (i == num-1)? h - i*(h/num): h/num;

			DeviceTask task = *this;

			task.y = ty;
			task.h = th;

			tasks.push_back(task);
		}
	}
}


//{{ robobeg: 2018-06-25
//void DeviceTask::update_progress(RenderTile *rtile, int pixel_samples)
void DeviceTask::update_progress(RenderTile *rtile, int pixel_samples, int denoise_samples)
//}} robobeg: 2018-06-25
{
	if((type != RENDER) &&
	   (type != SHADER))
		return;

	if(update_progress_sample) {
		if(pixel_samples == -1) {
			pixel_samples = shader_w;
		}
//{{ robobeg: 2018-06-25
		//update_progress_sample(pixel_samples, rtile? rtile->sample : 0);
        update_progress_sample(pixel_samples, denoise_samples, rtile ? rtile->sample : 0);
//}} robobeg: 2018-06-25
	}

	if(update_tile_sample) {
		double current_time = time_dt();

		if(current_time - last_update_time >= 1.0) {
			update_tile_sample(*rtile);

			last_update_time = current_time;
		}
	}
}

CCL_NAMESPACE_END

