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

#ifndef __BUFFERS_H__
#define __BUFFERS_H__

#include "device/device_memory.h"

#include "render/film.h"

#include "kernel/kernel_types.h"

#include "util/util_half.h"
#include "util/util_string.h"
#include "util/util_thread.h"
#include "util/util_types.h"
//{{ robobeg: 2018-03-30
#include "util/util_boundbox.h"
//}} robobeg: 2018-03-30

CCL_NAMESPACE_BEGIN

class Device;
struct DeviceDrawParams;
struct float4;

/* Buffer Parameters
 * Size of render buffer and how it fits in the full image (border render). */

class BufferParams {
public:
	/* width/height of the physical buffer */
	int width;
	int height;

	/* offset into and width/height of the full buffer */
	int full_x;
	int full_y;
	int full_width;
	int full_height;

	/* passes */
	array<Pass> passes;
//{{ robobeg: 2018-01-15
    //bool denoising_data_pass;
    ///* If only some light path types should be denoised, an additional pass is needed. */
    //bool denoising_clean_pass;
    int  denoising_flags;
//}} robobeg: 2018-01-15

	/* functions */
	BufferParams();

	void get_offset_stride(int& offset, int& stride) const;
	bool modified(const BufferParams& params) const;
	void add_pass(PassType type);
	int get_passes_size() const;
	int get_denoising_offset() const;
    bool have_denoising_pass() const;
    int  get_pass_offset(PassType type) const;
};

/* Render Buffers */

class RenderBuffers {
public:
	/* buffer parameters */
//{{ robobeg: 2018-03-31
	//BufferParams params;
//}} robobeg: 2018-03-31

	/* float buffer */
	device_vector<float> buffer;
//{{ robobeg: 2018-03-29
	//bool map_neighbor_copied;
    enum EState
    {
        STATE_ZERO = 0,
        STATE_DEVICE_MODIFIED = 1,
        STATE_DEVICE_TO_HOST_TRANSFERING = 2,
        STATE_HOST_UPDATED = 3,
    };
    //enum EFlag
    //{
    //    FLAG_COMBINED_CHECKED = 1,
    //    FLAG_COMBINED_CONSTANT = 2,
    //};
private:
    uint32_t     state;
    //uint32_t     flags;
    //float4       combined_color;
    BufferParams params;
    int          denoising_offset;
    int          passes_stride;
    bool         device_task_mem;

    void         _buffer_free();
public:
//}} robobeg: 2018-03-29
	double render_time;

	explicit RenderBuffers(Device *device);
	~RenderBuffers();

//{{ robobeg: 2018-01-21
    const BufferParams& get_params() const { return params; }
//	void reset(BufferParams& params);
	void reset(const BufferParams& params, bool bTaskAlloc = false);
//}} robobeg: 2018-01-21
	void zero();
//{{ robobeg: 2018-03-29
    void mark_device_data_modified();
    void set_host_data_updated();
    bool is_host_data_updated() const { return state == STATE_HOST_UPDATED; }
    //bool is_combined_constant() const {
    //    return (flags & (FLAG_COMBINED_CHECKED | FLAG_COMBINED_CONSTANT)) == (FLAG_COMBINED_CHECKED | FLAG_COMBINED_CONSTANT);
    //}
    //const float4& get_combined_color() const {
    //    return combined_color;
    //}
    int get_width() const { return params.width; }
    int get_height() const { return params.height; }
    int get_passes_stride() const { return passes_stride; }
    int get_denoising_offset() const { return denoising_offset; }
//}} robobeg: 2018-03-29

	bool copy_from_device();
//{{ robobeg : 2017-10-18
    void device_free();
	//bool get_pass_rect(PassType type, float exposure, int sample, int components, float *pixels);
    //bool get_denoising_pass_rect(int offset, float exposure, int sample, int components, float *pixels);
    bool get_pass_rect(PassType type, float exposure, int sample, int components, const BoundBox2Di& box, float *pixels, int pixel_stride = 0);
    bool get_denoising_pass_rect(int offset, float exposure, int sample, int components, const BoundBox2Di& box, float *pixels, int pixel_stride = 0);

//}} robobeg : 2017-10-18
};

/* Display Buffer
 *
 * The buffer used for drawing during render, filled by converting the render
 * buffers to byte of half float storage */

//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL

class DisplayBuffer {
public:
	/* buffer parameters */
	BufferParams params;
	/* dimensions for how much of the buffer is actually ready for display.
	 * with progressive render we can be using only a subset of the buffer.
	 * if these are zero, it means nothing can be drawn yet */
	int draw_width, draw_height;
	/* draw alpha channel? */
	bool transparent;
	/* use half float? */
	bool half_float;
	/* byte buffer for converted result */
	device_pixels<uchar4> rgba_byte;
	device_pixels<half4> rgba_half;

	DisplayBuffer(Device *device, bool linear = false);
	~DisplayBuffer();

//{{ robobeg: 2018-01-21
//	void reset(BufferParams& params);
	void reset(const BufferParams& params);	
//}} robobeg: 2018-01-21	
	void write(const string& filename);

	void draw_set(int width, int height);
	void draw(Device *device, const DeviceDrawParams& draw_params);
	bool draw_ready();
};

#endif /* WITH_CYCLES_OPENGL */
//{{ robobeg: 2018-03-07

/* Render Tile
 * Rendering task on a buffer */

class RenderTile {
public:
//{{ robobeg: 2018-06-25
	//typedef enum { PATH_TRACE, DENOISE } Task;
	typedef enum { PATH_TRACE, DENOISE, FINISH } Task;
//}} robobeg: 2018-06-25

	Task task;
	int x, y, w, h;
	int start_sample;
	int num_samples;
	int sample;
	int resolution;
	int offset;
	int stride;
	int tile_index;

	device_ptr buffer;

	RenderBuffers *buffers;

	RenderTile();
//{{ robobeg: 2018-05-25
    void    reset();
//}} robobeg: 2018-05-25
};

CCL_NAMESPACE_END

#endif /* __BUFFERS_H__ */

