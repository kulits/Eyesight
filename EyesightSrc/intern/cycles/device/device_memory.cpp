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

#include "device/device.h"
#include "device/device_memory.h"

CCL_NAMESPACE_BEGIN

/* Device Memory */

device_memory::device_memory(Device *device, const char *name, MemoryType type)
: data_type(device_type_traits<uchar>::data_type),
  data_elements(device_type_traits<uchar>::num_elements),
  data_size(0),
  device_size(0),
  data_width(0),
  data_height(0),
  data_depth(0),
  type(type),
  name(name),
  interpolation(INTERPOLATION_NONE),
  extension(EXTENSION_REPEAT),
  device(device),
  device_pointer(0),
  host_pointer(0),
  shared_pointer(0)
//{{ robobeg: 2019-10-21, MULTIDEVICE MEMORY CHAOS
  , shared_counter(0)
//}} robobeg: 2019-10-21, MULTIDEVICE MEMORY CHAOS
{
}

device_memory::~device_memory()
{
//{{ robobeg: 2019-10-21, MULTIDEVICE MEMORY CHAOS
    assert(shared_pointer == NULL);
    assert(shared_counter == 0);
//}} robobeg: 2019-10-21, MULTIDEVICE MEMORY CHAOS
}

void *device_memory::host_alloc(size_t size)
{
	if(!size) {
		return 0;
	}

//{{ robobeg: 2018-05-25
    //size_t alignment = device->mem_sub_ptr_alignment();
    size_t alignment = (device) ? device->mem_sub_ptr_alignment() : MIN_ALIGNMENT_CPU_DATA_TYPES;
//}} robobeg: 2018-05-25
	void *ptr = util_aligned_malloc(size, alignment, "device_memory::host_alloc");

	if(ptr) {
		util_guarded_mem_alloc(size);
	}
	else {
		throw std::bad_alloc();
	}

	return ptr;
}

void device_memory::host_free()
{
	if(host_pointer) {
		util_guarded_mem_free(memory_size());
		util_aligned_free((void*)host_pointer);
		host_pointer = 0;
	}
}

void device_memory::device_alloc()
{
//{{ robobeg: 2018-05-25
	assert(!device_pointer && type != MEM_TEXTURE);
    if (device)
	    device->mem_alloc(*this);
//}} robobeg: 2018-05-25
}

void device_memory::device_free()
{
	if(device_pointer) {
//{{ robobeg: 2018-05-25
        assert(device);
        if ( device )
		    device->mem_free(*this);
        else
        {
            device_pointer = 0;
            device_size = 0;
        }
//}} robobeg: 2018-05-25
	}
}

void device_memory::device_copy_to()
{
	if(host_pointer) 
    {
//{{ robobeg: 2018-05-25
        if ( device)
//}} robobeg: 2018-05-25
		    device->mem_copy_to(*this);
	}
}

//{{ robobeg: 2018-03-30
void device_memory::device_copy_to(int y, int w, int h, int elem)
{
    if (host_pointer) {
//{{ robobeg: 2018-05-25
        if (device)
//}} robobeg: 2018-05-25
            device->mem_copy_to(*this, y, w, h, elem);
    }
}
//}} robobeg: 2018-03-30

void device_memory::device_copy_from(int y, int w, int h, int elem)
{
//{{ robobeg: 2018-05-25
    assert(device);
//}} robobeg: 2018-05-25
	assert(type != MEM_TEXTURE && type != MEM_READ_ONLY);
//{{ robobeg: 2018-05-25
    if ( device)
//}} robobeg: 2018-05-25
	    device->mem_copy_from(*this, y, w, h, elem);
}

void device_memory::device_zero()
{
	if(data_size) {
//{{ robobeg: 2018-05-25
        if (device)
//}} robobeg: 2018-05-25
		    device->mem_zero(*this);
//{{ robobeg: 2018-05-25
        else if (host_pointer)
        {
            memset(host_pointer, 0, memory_size());
        }
//}} robobeg: 2018-05-25
	}
}

//{{ robobeg: 2018-03-30
void device_memory::device_zero(int y, int w, int h, int elem)
{
    size_t size = elem*w*h;
    if (size) {
//{{ robobeg: 2018-05-25
        if (device )
            device->mem_zero(*this, y, w, h, elem);
        else if (host_pointer)
        {
            size_t offset = elem*y*w;
            memset((uchar*)host_pointer + offset, 0, size);
        }
///}} robobeg: 2018-05-25
    }

}
//}} robobeg: 2018-03-30

/* Device Sub Ptr */

device_sub_ptr::device_sub_ptr(device_memory& mem, int offset, int size)
: device(mem.device)
{
	ptr = device->mem_alloc_sub_ptr(mem, offset, size);
}

device_sub_ptr::~device_sub_ptr()
{
	device->mem_free_sub_ptr(ptr);
}

CCL_NAMESPACE_END

