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

#include "render/buffers.h"
#include "device/device.h"

#include "util/util_foreach.h"
#include "util/util_hash.h"
#include "util/util_image.h"
#include "util/util_math.h"
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
#include "util/util_opengl.h"
#endif WITH_CYCLES_OPENGL
//}} robobeg: 2018-03-07
#include "util/util_time.h"
#include "util/util_types.h"
#include "util/util_atomic.h"

CCL_NAMESPACE_BEGIN

/* Buffer Params */

BufferParams::BufferParams()
{
	width = 0;
	height = 0;

	full_x = 0;
	full_y = 0;
	full_width = 0;
	full_height = 0;

//{{ robobeg: 2018-01-15
	//denoising_data_pass = false;
	//denoising_clean_pass = false;
    denoising_flags = 0;
//}} robobeg: 2018-01-15

	Pass::add(PASS_COMBINED, passes);
}

void BufferParams::get_offset_stride(int& offset, int& stride) const
{
	offset = -(full_x + full_y*width);
	stride = width;
}

bool BufferParams::modified(const BufferParams& params) const
{
	return !(full_x == params.full_x
		&& full_y == params.full_y
		&& width == params.width
		&& height == params.height
		&& full_width == params.full_width
		&& full_height == params.full_height
		&& Pass::equals(passes, params.passes));
}

bool BufferParams::have_denoising_pass() const
{
    return (denoising_flags & DENOISING_ALL_PASSES) != 0;
}

int BufferParams::get_passes_size() const
{
	int size = 0;

	for(size_t i = 0; i < passes.size(); i++)
		size += passes[i].components;

//{{ robobeg: 2018-01-15
    //if(denoising_data_pass) 
    //   {
    //	size += DENOISING_PASS_SIZE_BASE;
    //	if(denoising_clean_pass) size += DENOISING_PASS_SIZE_CLEAN;
    //}
    if ( ( denoising_flags & DENOISING_ALL_PASSES ) != 0 )
    {
        if ((denoising_flags & DENOISING_ALL_PASSES) == DENOISING_ALL_PASSES)
        {
            size += DENOISING_PASS_SIZE_BASE;
//{{ robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
            if (denoising_flags & DENOISING_TEMPORAL_RESULT )
            {
                size += ((DENOISING_PASS_SIZE_BASE - DENOISING_PASS_COLOR_BASE) / 3) * 2;
            }
//}} robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
        }
        else
        {
            size += DENOISING_PASS_BOTH_BASE;
//{{ robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
            if (denoising_flags & DENOISING_TEMPORAL_RESULT)
            {
                size += ((DENOISING_PASS_BOTH_BASE - DENOISING_PASS_COLOR_BASE) / 3) * 2;
            }
//}} robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
        }
    }
//}} robobeg: 2018-01-15

	return align_up(size, 4);
}

int BufferParams::get_denoising_offset() const
{
	int offset = 0;

	for(size_t i = 0; i < passes.size(); i++)
		offset += passes[i].components;

	return offset;
}


//{{ robobeg : 2017-10-18
//bool RenderBuffers::get_pass_rect(PassType type, float exposure, int sample, int components, float *pixels)
int  BufferParams::get_pass_offset(PassType type) const
{
    int pass_offset = 0;

    for (size_t j = 0; j < passes.size(); j++) {
        const Pass& pass = passes[j];
        int pass_components = pass.components;;

        if (pass.type != type) {
            pass_offset += pass_components;
            continue;
        }
        /* RGB lighting passes that need to divide out color */
        if (pass.divide_type != PASS_NONE)
        {
            pass_offset = 0;
            for (size_t k = 0; k < passes.size(); k++) {
                const Pass& color_pass = passes[k];
                if (color_pass.type == pass.divide_type)
                    break;
                pass_offset += color_pass.components;
            }
        }
        return pass_offset;
    }
    return 0;
}


/* Render Buffer Task */

RenderTile::RenderTile()
{
    reset();
}

//{{ robobeg: 2018-05-25
void    RenderTile::reset()
{
    task = PATH_TRACE;

    x = 0;
    y = 0;
    w = 0;
    h = 0;

    start_sample = 0;
    num_samples = 0;
    sample = 0;
    resolution = 0;

    offset = 0;
    stride = 0;
    tile_index = -1;

    buffer = 0;

    buffers = nullptr;
}
//}} robobeg: 2018-05-25


/* Render Buffers */

RenderBuffers::RenderBuffers(Device *device)
: buffer(device, "RenderBuffers", MEM_READ_WRITE),
//{{ robobeg: 2018-03-29
  //map_neighbor_copied(false), 
state(STATE_ZERO),
//flags(0),
//}} robobeg: 2018-03-29
  render_time(0.0f)
{
//{{ robobeg: 2018-03-29
    //combined_color = make_float4(0, 0, 0, 0);
    denoising_offset = 0;
    passes_stride = 0;
    device_task_mem = 0;
//}} robobeg: 2018-03-29
}

//{{ robobeg: 2018-03-31
void    RenderBuffers::_buffer_free()
{
    if (device_task_mem)
    {
        if (buffer.device)
        {
            buffer.device->task_device_free(buffer);
        }
        device_task_mem = false;
    }
    buffer.free();
}

void RenderBuffers::device_free()
{
    if (device_task_mem)
    {
        if (buffer.device)
        {
            buffer.device->task_device_free(buffer);
        }
        device_task_mem = false;
    }
    buffer.device_free();
}
//}} robobeg: 2018-03-31

RenderBuffers::~RenderBuffers()
{
//{{ robobeg: 2018-03-29
    //buffer.free();
    _buffer_free();
//}} robobeg: 2018-03-29
}

//{{ robobeg: 2018-03-31
//void RenderBuffers::reset(BufferParams& params_)
void RenderBuffers::reset(const BufferParams& params_, bool bTaskAlloc)
//}} robobeg: 2018-03-31
{
//{{ robobeg: 2018-03-31
    _buffer_free();
//}} robobeg: 2018-03-31

	params = params_;

	/* re-allocate buffer */
//{{ robobeg: 2018-03-29
	//buffer.alloc(params.width*params.height*params.get_passes_size());
    passes_stride = params.get_passes_size();
    denoising_offset = params.get_denoising_offset();
    buffer.alloc(params.width*params.height*passes_stride);
    if (bTaskAlloc == true && buffer.device != nullptr)
    {
        if (buffer.device->task_device_alloc(buffer))
            device_task_mem = true;
    }
    buffer.zero_to_device(0, params.width * passes_stride, params.height);
//}} robobeg: 2018-03-29
    state = STATE_ZERO;
    //flags = 0;
}

void RenderBuffers::zero()
{
//{{ robobeg: 2018-03-29
    //buffer.zero_to_device();
    buffer.zero_to_device(0, params.width * get_passes_stride(), params.height);
//}} robobeg: 2018-03-29
    state = STATE_ZERO;
    //flags = 0;
}

bool RenderBuffers::copy_from_device()
{
	if(!buffer.device_pointer)
		return false;
//{{ robobeg: 2018-03-29
    if (atomic_cas_uint32(&state, STATE_DEVICE_MODIFIED, STATE_DEVICE_TO_HOST_TRANSFERING) == STATE_DEVICE_MODIFIED )
    {
        buffer.copy_from_device(0, params.width * get_passes_stride(), params.height);
        state = STATE_HOST_UPDATED;
    }
//}} robobeg: 2018-03-29

	return true;
}

//{{ robobeg: 2018-03-29
void RenderBuffers::mark_device_data_modified()
{
    state = STATE_DEVICE_MODIFIED;
    //flags = 0;
}

void RenderBuffers::set_host_data_updated()
{
    state = STATE_HOST_UPDATED;
}
//}} robobeg: 2018-03-29


//#ifdef __DENOISING_ENHANCE__
static inline int _get_denoising_component(int offset)
{
    switch (offset)
    {
    case DENOISING_PASS_NORMAL:
    case DENOISING_PASS_NORMAL_VAR:
    case DENOISING_PASS_ALBEDO:
    case DENOISING_PASS_ALBEDO_VAR:
    case DENOISING_PASS_NOISY:
    case DENOISING_PASS_NOISY_VAR:
    case DENOISING_PASS_CLEAN:
    case DENOISING_PASS_CLEAN_VAR:
        return 3;
    case DENOISING_PASS_DEPTH:
    case DENOISING_PASS_DEPTH_VAR:
    //case DENOISING_PASS_TRANSMISSION:
    //case DENOISING_PASS_TRANSMISSION_VAR:
    //case DENOISING_PASS_SHADOW:
    //case DENOISING_PASS_SHADOW_VAR:
#ifdef __DENOISING_ENHANCE_DOF__
    case DENOISING_PASS_DOF:
#endif __DENOISING_ENHANCE_DOF__
        return 1;
    }
    return 0;
}
//#endif __DENOISING_ENHANCE__


bool RenderBuffers::get_denoising_pass_rect(int offset, float exposure, int sample, int components_, const BoundBox2Di& box, float *pixels, int pixel_stride)
//}} robobeg: 2018-03-17
{
    if (buffer.data() == NULL || is_host_data_updated() == false) {
        return false;
    }
    BoundBox2Di clip;
    clip.left = box.left;
    clip.right = min(box.right, params.width);
    clip.bottom = box.bottom;
    clip.top = min(box.top, params.height);
    if (clip.empty())
        return false;

    //#ifdef __DENOISING_ENHANCE__
    int components = _get_denoising_component(offset);
    if (components == 0)
        return false;
    //if (offset == DENOISING_PASS_SHADOW_A || offset == DENOISING_PASS_SHADOW_A_VAR)
    //    sample = (sample + 1) / 2;
    //else if (offset == DENOISING_PASS_SHADOW_B || offset == DENOISING_PASS_SHADOW_B_VAR)
    //    sample = sample / 2;
    ////#endif __DENOISING_ENHANCE__

    float invsample = 1.0f / max(sample, 1);
    float scale = invsample;
    float fOffset = 0.f;
    bool variance = (offset == DENOISING_PASS_NORMAL_VAR) ||
        (offset == DENOISING_PASS_ALBEDO_VAR) ||
        (offset == DENOISING_PASS_DEPTH_VAR) 
        //#ifdef __DENOISING_ENHANCE__
        //||  (offset == DENOISING_PASS_TRANSMISSION_VAR)
        //|| (offset == DENOISING_PASS_SHADOW_VAR)
        //#endif __DENOISING_ENHANCE__
        ;
    if (offset == DENOISING_PASS_NORMAL)
    {
        scale *= 0.5f;
        fOffset = 0.5f;
    }

    if (offset == DENOISING_PASS_NOISY
        || offset == DENOISING_PASS_CLEAN)
    {
        scale *= exposure;
    }
    else if (offset == DENOISING_PASS_NOISY_VAR
        || offset == DENOISING_PASS_CLEAN_VAR)
    {
        scale *= exposure*exposure;
    }

    offset += get_denoising_offset();
    int pass_stride_ = get_passes_stride();
    //int size = params.width*params.height;
    //{{ robobeg : 2017-10-18
    //int width = params.width;
    //int height = params.height;
    int width = clip.width();
    int height = clip.height();

    if (pixel_stride > 0 )
    {
        assert(pixel_stride >= width);
        pixel_stride = (pixel_stride - width ) * components_;
    }
    //}} robobeg : 2017-10-18
    //#ifdef __DENOISING_ENHANCE__
    int buffer_stride = (params.width - width)*pass_stride_;

    if (variance) {
        /* Approximate variance as E[x^2] - 1/N * (E[x])^2, since online variance
        * update does not work efficiently with atomics in the kernel. */
        assert(offset - components >= 0);
        float *var = buffer.data() + offset + (params.width*clip.bottom + clip.left) * pass_stride_;
        float *mean = var - components;

        if (components_ == 1)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, mean += buffer_stride, var += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, mean += pass_stride_, var += pass_stride_, pixels++)
                {
                    pixels[0] = max(0.0f, var[0] - mean[0] * mean[0] * invsample)*scale;
                }
            //}} robobeg : 2017-10-18
        }
        else if (components_ == 2)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, mean += buffer_stride, var += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, mean += pass_stride_, var += pass_stride_, pixels += 2)
                {
                    pixels[0] = max(0.0f, var[0] - mean[0] * mean[0] * invsample)*scale;
                    pixels[1] = (components >= 2) ? max(0.0f, var[1] - mean[1] * mean[1] * invsample)*scale : 0.f;
                }
            //}} robobeg : 2017-10-18
        }
        else if (components_ == 3)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, mean += buffer_stride, var += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, mean += pass_stride_, var += pass_stride_, pixels += 3)
                {
                    pixels[0] = max(0.0f, var[0] - mean[0] * mean[0] * invsample)*scale;
                    pixels[1] = (components >= 2) ? max(0.0f, var[1] - mean[1] * mean[1] * invsample)*scale : 0.f;
                    pixels[2] = (components >= 3) ? max(0.0f, var[2] - mean[2] * mean[2] * invsample)*scale : 0.f;
                }
            //}} robobeg : 2017-10-18
        }
        else if (components_ == 4)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, mean += buffer_stride, var += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, mean += pass_stride_, var += pass_stride_, pixels += 4)
                {
                    pixels[0] = max(0.0f, var[0] - mean[0] * mean[0] * invsample)*scale;
                    pixels[1] = (components >= 2) ? max(0.0f, var[1] - mean[1] * mean[1] * invsample)*scale : 0.f;
                    pixels[2] = (components >= 3) ? max(0.0f, var[2] - mean[2] * mean[2] * invsample)*scale : 0.f;
                    pixels[3] = (components >= 4) ? max(0.0f, var[3] - mean[3] * mean[3] * invsample)*scale : 1.f;
                }
            //}} robobeg : 2017-10-18
        }
        else
            return false;
    }
    else {
        float *in = buffer.data() + offset + (params.width*clip.bottom + clip.left) * pass_stride_;

        if (components_ == 1)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels++)
                {
                    pixels[0] = in[0] * scale + fOffset;
                }
        }
        else if (components_ == 2)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += 2)
                {
                    pixels[0] = in[0] * scale + fOffset;
                    pixels[1] = (components >= 2) ? (in[1] * scale + fOffset) : 0.f;
                }
        }
        else if (components_ == 3)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += 3)
                {
                    pixels[0] = in[0] * scale + fOffset;
                    pixels[1] = (components >= 2) ? (in[1] * scale + fOffset) : 0.f;
                    pixels[2] = (components >= 3) ? (in[2] * scale + fOffset) : 0.f;
                }
        }
        else if (components_ == 4)
        {
            int x, y;
            for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += 4)
                {
                    pixels[0] = in[0] * scale;
                    pixels[1] = (components >= 2) ? (in[1] * scale + fOffset) : 0.f;
                    pixels[2] = (components >= 3) ? (in[2] * scale + fOffset) : 0.f;
                    pixels[3] = (components >= 4) ? (in[3] * scale + fOffset) : 1.f;
                }
        }
        else {
            return false;
        }
    }

    return true;
}

//{{ robobeg : 2017-10-18
//bool RenderBuffers::get_pass_rect(PassType type, float exposure, int sample, int components, float *pixels)

bool RenderBuffers::get_pass_rect(PassType type, float exposure, int sample, int components, const BoundBox2Di& box, float *pixels, int pixel_stride)
//}} robobeg : 2017-10-18
{
    if (buffer.data() == NULL || is_host_data_updated() == false ) {
		return false;
	}

    BoundBox2Di clip;
    clip.left = box.left;
    clip.right = min(box.right, params.width);
    clip.bottom = box.bottom;
    clip.top = min(box.top, params.height);
    if (clip.empty())
        return false;

	int pass_offset = 0;
    int width = clip.width();
    int height = clip.height();
    int pass_stride_ = get_passes_stride();
    if (pixel_stride > 0)
    {
        assert(pixel_stride >= width);
        pixel_stride = (pixel_stride - width) * components;
    }

//    if (width == params.width && height == params.height)
//    {
//        for (size_t j = 0; j < params.passes.size(); j++) {
//            Pass& pass = params.passes[j];
//            int pass_components = pass.components;;
//
//            if (pass.type != type) {
//                pass_offset += pass_components;
//                continue;
//            }
//
//            float *in = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
//            float scale = (pass.filter) ? 1.0f / (float)sample : 1.0f;
//            float scale_exposure = (pass.exposure) ? scale*exposure : scale;
//
//            /* RGB lighting passes that need to divide out color */
//            if (pass.divide_type != PASS_NONE)
//            {
//                pass_offset = 0;
//                for (size_t k = 0; k < params.passes.size(); k++) {
//                    Pass& color_pass = params.passes[k];
//                    if (color_pass.type == pass.divide_type)
//                        break;
//                    pass_offset += color_pass.components;
//                }
//
//                if (pass.divide_type == PASS_MOTION_WEIGHT)
//                {
//                    assert(pass_components == 4);
//                    float *in_weight = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
//                    int x, y;
//                    for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, in_weight += pass_stride_, pixels += components)
//                            //}} robobeg : 2017-10-18
//                        {
//                            float4 f = make_float4(in[0], in[1], in[2], in[3]);
//                            float w = in_weight[0];
//                            float invw = (w > 0.0f) ? 1.0f / w : 0.0f;
//
//                            pixels[0] = f.x*invw;
//                            if (components >= 2)
//                                pixels[1] = f.y*invw;
//                            if (components >= 3)
//                                pixels[2] = f.z*invw;
//                            if (components >= 4)
//                                pixels[3] = f.w*invw;
//                        }
//                }
//                else
//                {
//                    float *in_divide = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
//                    int x, y;
//                    for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, in_divide += pass_stride_, pixels += components)
//                        {
//                            float3 f = make_float3(in[0], in[1], in[2]);
//                            float3 f_divide = make_float3(in_divide[0], in_divide[1], in_divide[2]);
//
//                            f = safe_divide_even_color(f*exposure, f_divide);
//
//                            pixels[0] = f.x;
//                            if (components >= 2)
//                                pixels[1] = f.y;
//                            if (components >= 3)
//                                pixels[2] = f.z;
//                            if (components >= 4)
//                                pixels[3] = 1.f;
//                        }
//                }
//                return true;
//            }
//
//            switch (type)
//            {
//            case PASS_RENDER_TIME:
//            {
//                assert(pass_components == 0);
//                float val = (float)(1000.0 * render_time / (params.width * params.height * sample));
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, pixels += components)
//                    {
//                        pixels[0] = val;
//                        if (components >= 2)
//                            pixels[1] = val;
//                        if (components >= 3)
//                            pixels[2] = val;
//                        if (components >= 4)
//                            pixels[3] = 1.f;
//                    }
//            }
//            break;
//            case PASS_DEPTH:
//            {
//                assert(pass_components == 1);
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                    {
//                        float f = *in;
//                        f = (f == 0.0f) ? 1e10f : f*scale_exposure;
//                        pixels[0] = f;
//                        if (components >= 2)
//                            pixels[1] = f;
//                        if (components >= 3)
//                            pixels[2] = f;
//                        if (components >= 4)
//                            pixels[3] = 1.f;
//                    }
//            }
//            break;
//            case PASS_MIST:
//            {
//                assert(pass_components == 1);
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                        //}} robobeg : 2017-10-18
//                    {
//                        float f = *in;
//                        f = saturate(f*scale_exposure);
//                        pixels[0] = f;
//                        if (components >= 2)
//                            pixels[1] = f;
//                        if (components >= 3)
//                            pixels[2] = f;
//                        if (components >= 4)
//                            pixels[3] = 1.f;
//                    }
//            }
//            break;
//#ifdef WITH_CYCLES_DEBUG
//            case PASS_BVH_TRAVERSED_NODES:
//            case PASS_BVH_TRAVERSED_INSTANCES:
//            case PASS_BVH_INTERSECTIONS:
//            case PASS_RAY_BOUNCES:
//            {
//                //{{ robobeg : 2017-10-18
//                assert(pass_components == 1);
//                //for(int i = 0; i < size; i++, in += pass_stride_, pixels++) 
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                        //}} robobeg : 2017-10-18
//                    {
//                        float f = (*in)*scale;
//                        pixels[0] = f;
//                        if (components >= 2)
//                            pixels[1] = f;
//                        if (components >= 3)
//                            pixels[2] = f;
//                        if (components >= 4)
//                            pixels[3] = 1.f;
//                    }
//            }
//            break;
//#endif
//            case PASS_SHADOW:
//            {
//                assert(pass_components == 4);
//                //{{ robobeg : 2017-10-18
//                //for(int i = 0; i < size; i++, in += pass_stride_, pixels += 4) 
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                        //}} robobeg : 2017-10-18
//                    {
//                        float4 f = make_float4(in[0], in[1], in[2], in[3]);
//                        float invw = (f.w > 0.0f) ? 1.0f / f.w : 1.0f;
//
//                        pixels[0] = f.x*invw;
//                        if (components >= 2)
//                            pixels[1] = f.y*invw;
//                        if (components >= 3)
//                            pixels[2] = f.z*invw;
//                        if (components >= 4)
//                            pixels[3] = 1.0f;
//                    }
//            }
//            break;
//            case PASS_COMBINED:
//            {
//                assert(pass_components == 4);
//                uint32_t flags_copy = flags;
//                if (flags_copy & FLAG_COMBINED_CHECKED)
//                {
//                    int x, y;
//                    for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                            //}} robobeg : 2017-10-18
//                        {
//                            pixels[0] = in[0] * scale_exposure;
//                            if (components >= 2)
//                                pixels[1] = in[1] * scale_exposure;
//                            if (components >= 3)
//                                pixels[2] = in[2] * scale_exposure;
//                            /* clamp since alpha might be > 1.0 due to russian roulette */
//                            if (components >= 4)
//                                pixels[3] = saturate(in[3] * scale) * scale_exposure;
//                        }
//                }
//                else
//                {
//                    float4 combined = make_float4(in[0], in[1], in[2], in[3]);
//                    float4 value;
//                    bool bDifferent = false;
//                    int x, y;
//                    for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                            //}} robobeg : 2017-10-18
//                        {
//                            value = make_float4(in[0], in[1], in[2], in[3]);
//                            if (value.x != combined.x || value.y != combined.y || value.z != combined.z || value.w != combined.w )
//                                bDifferent = true;
//                            pixels[0] = value.x * scale_exposure;
//                            if (components >= 2)
//                                pixels[1] = value.y * scale_exposure;
//                            if (components >= 3)
//                                pixels[2] = value.z * scale_exposure;
//                            /* clamp since alpha might be > 1.0 due to russian roulette */
//                            if (components >= 4)
//                                pixels[3] = saturate(value.w * scale);
//                        }
//                    if (bDifferent == true)
//                    {
//                        flags = FLAG_COMBINED_CHECKED;
//                    }
//                    else
//                    {
//                        combined_color = combined;
//                        flags = FLAG_COMBINED_CHECKED | FLAG_COMBINED_CONSTANT;
//                    }
//                }
//            }
//            break;
//            default:
//            {
//                int x, y;
//                for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
//                    for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
//                        //}} robobeg : 2017-10-18
//                    {
//                        pixels[0] = in[0] * scale_exposure;
//                        if (components >= 2)
//                            pixels[1] = (pass_components >= 2) ? in[1] * scale_exposure : 0.f;
//                        if (components >= 3)
//                            pixels[2] = (pass_components >= 3) ? in[2] * scale_exposure : 0.f;
//                        /* clamp since alpha might be > 1.0 due to russian roulette */
//                        if (components >= 4)
//                            pixels[3] = (pass_components >= 4) ? saturate(in[3] * scale) : 0.f;
//                    }
//            }
//            break;
//            }//switch;
//
//            return true;
//        }
//        return false;
//    }
//    else
    {

        int buffer_stride = (params.width - width)*pass_stride_;

	    for(size_t j = 0; j < params.passes.size(); j++) {
		    Pass& pass = params.passes[j];
            int pass_components = pass.components;;

		    if(pass.type != type) {
                pass_offset += pass_components;
			    continue;
		    }

            float *in = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
		    float scale = (pass.filter)? 1.0f/(float)sample: 1.0f;
		    float scale_exposure = (pass.exposure)? scale*exposure: scale;

            /* RGB lighting passes that need to divide out color */
            if (pass.divide_type != PASS_NONE)
            {
                pass_offset = 0;
                for (size_t k = 0; k < params.passes.size(); k++) {
                    Pass& color_pass = params.passes[k];
                    if (color_pass.type == pass.divide_type)
                        break;
                    pass_offset += color_pass.components;
                }

                if (pass.divide_type == PASS_MOTION_WEIGHT)
                {
                    assert(pass_components == 4);
                    float *in_weight = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, in_weight += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, in_weight += pass_stride_, pixels += components)
                            //}} robobeg : 2017-10-18
                        {
                            float4 f = make_float4(in[0], in[1], in[2], in[3]);
                            float w = in_weight[0];
                            float invw = (w > 0.0f) ? 1.0f / w : 0.0f;

                            pixels[0] = f.x*invw;
                            if ( components >= 2 )
                                pixels[1] = f.y*invw;
                            if ( components >= 3 )
                                pixels[2] = f.z*invw;
                            if ( components >= 4 )
                                pixels[3] = f.w*invw;
                        }
                }
                else
                {
                    float *in_divide = buffer.data() + pass_offset + (params.width*clip.bottom + clip.left) * pass_stride_;
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, in_divide += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, in_divide += pass_stride_, pixels += components)
                        {
                            float3 f = make_float3(in[0], in[1], in[2]);
                            float3 f_divide = make_float3(in_divide[0], in_divide[1], in_divide[2]);

                            f = safe_divide_even_color(f*exposure, f_divide);

                            pixels[0] = f.x;
                            if ( components >= 2 )
                                pixels[1] = f.y;
                            if ( components >= 3 )
                                pixels[2] = f.z;
                            if (components >= 4)
                                pixels[3] = 1.f;
                        }
                }
                return true;
            }

            switch (type)
            {
            case PASS_RENDER_TIME:
                {
                    assert(pass_components == 0);
                    float val = (float)(1000.0 * render_time / (params.width * params.height * sample));
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, pixels += components)
                        {
                            pixels[0] = val;
                            if (components >= 2)
                                pixels[1] = val;
                            if (components >= 3)
                                pixels[2] = val;
                            if (components >= 4)
                                pixels[3] = 1.f;
                        }
                }
                break;
            case PASS_DEPTH:
                {
                    assert(pass_components == 1);
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
                        {
                            float f = *in;
                            f = (f == 0.0f) ? 1e10f : f*scale_exposure;
                            pixels[0] = f;
                            if (components >= 2)
                                pixels[1] = f;
                            if (components >= 3)
                                pixels[2] = f;
                            if (components >= 4)
                                pixels[3] = 1.f;
                        }
                }
                break;
            case PASS_MIST:
                {
                    assert(pass_components == 1);
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
                            //}} robobeg : 2017-10-18
                        {
                            float f = *in;
                            f = saturate(f*scale_exposure);
                            pixels[0] = f;
                            if (components >= 2)
                                pixels[1] = f;
                            if (components >= 3)
                                pixels[2] = f;
                            if (components >= 4)
                                pixels[3] = 1.f;
                        }
                }
                break;
    #ifdef WITH_CYCLES_DEBUG
            case PASS_BVH_TRAVERSED_NODES:
            case PASS_BVH_TRAVERSED_INSTANCES:
            case PASS_BVH_INTERSECTIONS:
            case PASS_RAY_BOUNCES:
                {
                    //{{ robobeg : 2017-10-18
                    assert(pass_components == 1);
                    //for(int i = 0; i < size; i++, in += pass_stride_, pixels++) 
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
                            //}} robobeg : 2017-10-18
                        {
                            float f = (*in)*scale;
                            pixels[0] = f;
                            if (components >= 2)
                                pixels[1] = f;
                            if (components >= 3)
                                pixels[2] = f;
                            if (components >= 4)
                                pixels[3] = 1.f;
                        }
                }
                break;
    #endif
            case PASS_SHADOW:
                {
                    assert(pass_components == 4);
                    //{{ robobeg : 2017-10-18
                    //for(int i = 0; i < size; i++, in += pass_stride_, pixels += 4) 
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
                            //}} robobeg : 2017-10-18
                        {
                            float4 f = make_float4(in[0], in[1], in[2], in[3]);
                            float invw = (f.w > 0.0f) ? 1.0f / f.w : 1.0f;

                            pixels[0] = f.x*invw;
                            if (components >= 2)
                                pixels[1] = f.y*invw;
                            if (components >= 3)
                                pixels[2] = f.z*invw;
                            if (components >= 4)
                                pixels[3] = 1.0f;
                        }
                }
                break;
            default:
                {
                    int x, y;
                    for (y = clip.bottom; y < clip.top; y++, in += buffer_stride, pixels += pixel_stride)
                        for (x = clip.left; x < clip.right; x++, in += pass_stride_, pixels += components)
                            //}} robobeg : 2017-10-18
                        {
                            pixels[0] = in[0] * scale_exposure;
                            if (components >= 2)
                                pixels[1] = (pass_components >= 2) ? in[1] * scale_exposure : 0.f;
                            if (components >= 3)
                                pixels[2] = (pass_components >= 3) ? in[2] * scale_exposure : 0.f;
                            /* clamp since alpha might be > 1.0 due to russian roulette */
                            if (components >= 4)
                                pixels[3] = (pass_components >= 4) ? saturate(in[3] * scale) : 1.f;
                        }
                }
                break;
            }//switch;

		    return true;
	    }
	    return false;
    }
}

//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL

/* Display Buffer */

DisplayBuffer::DisplayBuffer(Device *device, bool linear)
: draw_width(0),
  draw_height(0),
  transparent(true), /* todo: determine from background */
  half_float(linear),
  rgba_byte(device, "display buffer byte"),
  rgba_half(device, "display buffer half")
{
}

DisplayBuffer::~DisplayBuffer()
{
	rgba_byte.free();
	rgba_half.free();
}

void DisplayBuffer::reset(const BufferParams& params_)
{
	draw_width = 0;
	draw_height = 0;

	params = params_;

	/* allocate display pixels */
	if(half_float) {
		rgba_half.alloc_to_device(params.width, params.height);
	}
	else {
		rgba_byte.alloc_to_device(params.width, params.height);
	}
}

void DisplayBuffer::draw_set(int width, int height)
{
	assert(width <= params.width && height <= params.height);

	draw_width = width;
	draw_height = height;
}

void DisplayBuffer::draw(Device *device, const DeviceDrawParams& draw_params)
{
	if(draw_width != 0 && draw_height != 0) {
		device_memory& rgba = (half_float)? (device_memory&)rgba_half:
		                                    (device_memory&)rgba_byte;

		device->draw_pixels(rgba, 0, draw_width, draw_height, params.full_x, params.full_y, params.width, params.height, transparent, draw_params);
	}
}

bool DisplayBuffer::draw_ready()
{
	return (draw_width != 0 && draw_height != 0);
}

void DisplayBuffer::write(const string& filename)
{
	int w = draw_width;
	int h = draw_height;

	if(w == 0 || h == 0)
		return;
	
	if(half_float)
		return;

	/* read buffer from device */
	uchar4 *pixels = rgba_byte.copy_from_device(0, w, h);

	/* write image */
	ImageOutput *out = ImageOutput::create(filename);
	ImageSpec spec(w, h, 4, TypeDesc::UINT8);

	out->open(filename, spec);

	/* conversion for different top/bottom convention */
	out->write_image(TypeDesc::UINT8,
		(uchar*)(pixels + (h-1)*w),
		AutoStride,
		-w*sizeof(uchar4),
		AutoStride);

	out->close();

	delete out;
}

#endif /* WITH_CYCLES_OPENGL */
//}} robobeg: 2018-03-07

CCL_NAMESPACE_END

