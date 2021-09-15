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

#ifndef __DEVICE_TASK_H__
#define __DEVICE_TASK_H__

#include "device/device_memory.h"

#include "util/util_color.h"
#include "util/util_function.h"
#include "util/util_list.h"
#include "util/util_task.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

/* Device Task */

class Device;
class RenderBuffers;
class RenderTile;
class Tile;

class DeviceTask : public Task {
public:
	typedef enum { RENDER, FILM_CONVERT, SHADER } Type;
	Type type;

	int x, y, w, h;
	device_ptr rgba_byte;
	device_ptr rgba_half;
	device_ptr buffer;
	int sample;
	int num_samples;
	int offset, stride;

	device_ptr shader_input;
	device_ptr shader_output;
	int shader_eval_type;
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//int shader_filter;
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	int shader_x, shader_w;
	int passes_size;
//{{ robobeg: 2018-04-01
    //bool keep_tile_buffers;
    bool benchmark;
    bool subtask;
    int  device_occupation;
    int update_frame;
//}} robobeg: 2018-04-01

	explicit DeviceTask(Type type = RENDER);

	int get_subtask_count(int num, int max_size = 0);
	void split(list<DeviceTask>& tasks, int num, int max_size = 0);

//{{ robobeg: 2018-06-25
	//void update_progress(RenderTile *rtile, int pixel_samples = -1);
    void update_progress(RenderTile *rtile, int pixel_samples = -1, int denoise_samples = 0);
//}} robobeg: 2018-06-25

//{{ robobeg : 2017-10-18
	//function<unsigned(Device*device)>  get_num_tiles;
//}} robobeg : 2017-10-18
	function<bool(Device *device, RenderTile&)> acquire_tile;
//{{ robobeg: 2018-06-25
	//function<void(long, int)> update_progress_sample;
    function<void(long, long, int)> update_progress_sample;
//}} robobeg: 2018-06-25
	function<void(RenderTile&)> update_tile_sample;
	function<void(RenderTile&)> release_tile;
	function<bool(void)> get_cancel;
//{{ robobeg: 2018-03-31
	//function<void(RenderTile*, Device*)> map_neighbor_tiles;
    //function<void(RenderTile*, Device*)> unmap_neighbor_tiles;
    function<void(vector<RenderTile>&, RenderTile*, Device*)> map_neighbor_tiles;
    function<void(vector<RenderTile>&, Device*)> unmap_neighbor_tiles;
//}} robobeg: 2018-03-31


	int denoising_radius;
//{{ robobeg : 2018-05-28
    int denoising_final_radius;
    int denoising_temporal_radius;
    int denoising_final_temporal_radius;
    float denoising_temporal_factor;
//}} robobeg : 2018-05-28
//{{ robobeg: 2018-03-13
    //int denoising_minmax_radius;
//}} robobeg: 2018-03-13
//{{ robobeg: 2018-05-06
    ColorWeightingType denoising_color_weighting;
//}} robobeg: 2018-05-06
	float denoising_strength;

//{{ robobeg: 2018-01-18
    float denoising_clean_strength;
    float denoising_ao_strength;
//}} robobeg: 2018-01-18
	float denoising_feature_strength;
    //float denoising_shadow_strength;
    float denoising_etc_strength;
//{{ robobeg: 2019-09-24, DENOISE EHNAHCE DOF
    float denoising_dof_radius;
    float denoising_clean_dof_radius;
    float denoising_ao_dof_radius;
    float denoising_etc_dof_radius;
//}} robobeg: 2019-09-24, DENOISE EHNAHCE DOF
	bool denoising_relative_pca;
	int pass_stride;
	int pass_denoising_data;
//{{ robobeg: 23018-01-12
	//int pass_denoising_clean;
    int denoising_flags;
    //bool denoising_double;
    float denoising_clamp_difference;
    float denoising_clean_clamp_difference;
    float denoising_ao_clamp_difference;
    float denoising_feature_clamp_difference;

    int denoising_ao_offset;
//}} robobeg: 23018-01-12

	bool need_finish_queue;
//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
	//bool integrator_branched;
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
	int2 requested_tile_size;



protected:
	double last_update_time;
};

CCL_NAMESPACE_END

#endif /* __DEVICE_TASK_H__ */

