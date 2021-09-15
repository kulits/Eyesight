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

#include "kernel/kernel_types.h"
#ifdef __DENOISING_ENHANCE_DOF__
#include "kernel/kernel_utils.h"
#endif __DENOISING_ENHANCE_DOF__

#include "util/util_algorithm.h"
#include "util/util_debug.h"
#include "util/util_foreach.h"
#include "util/util_logging.h"
#include "util/util_md5.h"
#include "util/util_path.h"
#include "util/util_time.h"

CCL_NAMESPACE_BEGIN

struct texture_slot_t {
	texture_slot_t(const string& name, int slot)
		: name(name),
		  slot(slot) {
	}
	string name;
	int slot;
};

bool OpenCLDeviceBase::opencl_error(cl_int err)
{
	if(err != CL_SUCCESS) {
		string message = string_printf("OpenCL error (%d): %s", err, clewErrorString(err));
		if(error_msg == "")
			error_msg = message;
		fprintf(stderr, "%s\n", message.c_str());
		return true;
	}

	return false;
}

void OpenCLDeviceBase::opencl_error(const string& message)
{
	if(error_msg == "")
		error_msg = message;
	fprintf(stderr, "%s\n", message.c_str());
}

void OpenCLDeviceBase::opencl_assert_err(cl_int err, const char* where)
{
	if(err != CL_SUCCESS) {
		string message = string_printf("OpenCL error (%d): %s in %s", err, clewErrorString(err), where);
		if(error_msg == "")
			error_msg = message;
		fprintf(stderr, "%s\n", message.c_str());
#ifndef NDEBUG
		abort();
#endif
	}
}

//{{ robobeg : 2017-10-17
//OpenCLDeviceBase::OpenCLDeviceBase(DeviceInfo& info, Stats &stats, bool background_)
//: Device(info, stats, background_),
OpenCLDeviceBase::OpenCLDeviceBase(DeviceInfo& info, bool background_)
: Device(info, background_),
//}} robobeg : 2017-10-17
  memory_manager(this),
  texture_info(this, "__texture_info", MEM_TEXTURE)
{
	cpPlatform = NULL;
	cdDevice = NULL;
	cxContext = NULL;
	cqCommandQueue = NULL;
	null_mem = 0;
	device_initialized = false;
	textures_need_update = true;

	vector<OpenCLPlatformDevice> usable_devices;
	OpenCLInfo::get_usable_devices(&usable_devices);
	if(usable_devices.size() == 0) {
		opencl_error("OpenCL: no devices found.");
		return;
	}
	assert(info.num < usable_devices.size());
	OpenCLPlatformDevice& platform_device = usable_devices[info.num];
	cpPlatform = platform_device.platform_id;
	cdDevice = platform_device.device_id;
	platform_name = platform_device.platform_name;
	device_name = platform_device.device_name;
	VLOG(2) << "Creating new Eyesight device for OpenCL platform "
	        << platform_name << ", device "
	        << device_name << ".";

	{
		/* try to use cached context */
		thread_scoped_lock cache_locker;
		cxContext = OpenCLCache::get_context(cpPlatform, cdDevice, cache_locker);

		if(cxContext == NULL) {
			/* create context properties array to specify platform */
			const cl_context_properties context_props[] = {
				CL_CONTEXT_PLATFORM, (cl_context_properties)cpPlatform,
				0, 0
			};

			/* create context */
			cxContext = clCreateContext(context_props, 1, &cdDevice,
				context_notify_callback, cdDevice, &ciErr);

			if(opencl_error(ciErr)) {
				opencl_error("OpenCL: clCreateContext failed");
				return;
			}

			/* cache it */
			OpenCLCache::store_context(cpPlatform, cdDevice, cxContext, cache_locker);
		}
	}

	cqCommandQueue = clCreateCommandQueue(cxContext, cdDevice, 0, &ciErr);
	if(opencl_error(ciErr)) {
		opencl_error("OpenCL: Error creating command queue");
		return;
	}

	null_mem = (device_ptr)clCreateBuffer(cxContext, CL_MEM_READ_ONLY, 1, NULL, &ciErr);
	if(opencl_error(ciErr)) {
		opencl_error("OpenCL: Error creating memory buffer for NULL");
		return;
	}

	/* Allocate this right away so that texture_info is placed at offset 0 in the device memory buffers */
	texture_info.resize(1);
	memory_manager.alloc("texture_info", texture_info);

	fprintf(stderr, "Device init success\n");
	device_initialized = true;
}

OpenCLDeviceBase::~OpenCLDeviceBase()
{
	task_pool.stop();

	memory_manager.free();

	if(null_mem)
		clReleaseMemObject(CL_MEM_PTR(null_mem));

	ConstMemMap::iterator mt;
	for(mt = const_mem_map.begin(); mt != const_mem_map.end(); mt++) {
		delete mt->second;
	}

	base_program.release();
	if(cqCommandQueue)
		clReleaseCommandQueue(cqCommandQueue);
	if(cxContext)
		clReleaseContext(cxContext);
}

void CL_CALLBACK OpenCLDeviceBase::context_notify_callback(const char *err_info,
	const void * /*private_info*/, size_t /*cb*/, void *user_data)
{
	string device_name = OpenCLInfo::get_device_name((cl_device_id)user_data);
	fprintf(stderr, "OpenCL error (%s): %s\n", device_name.c_str(), err_info);
}

bool OpenCLDeviceBase::opencl_version_check()
{
	string error;
	if(!OpenCLInfo::platform_version_check(cpPlatform, &error)) {
		opencl_error(error);
		return false;
	}
	if(!OpenCLInfo::device_version_check(cdDevice, &error)) {
		opencl_error(error);
		return false;
	}
	return true;
}

string OpenCLDeviceBase::device_md5_hash(string kernel_custom_build_options)
{
	MD5Hash md5;
	char version[256], driver[256], name[256], vendor[256];

	clGetPlatformInfo(cpPlatform, CL_PLATFORM_VENDOR, sizeof(vendor), &vendor, NULL);
	clGetDeviceInfo(cdDevice, CL_DEVICE_VERSION, sizeof(version), &version, NULL);
	clGetDeviceInfo(cdDevice, CL_DEVICE_NAME, sizeof(name), &name, NULL);
	clGetDeviceInfo(cdDevice, CL_DRIVER_VERSION, sizeof(driver), &driver, NULL);

	md5.append((uint8_t*)vendor, strlen(vendor));
	md5.append((uint8_t*)version, strlen(version));
	md5.append((uint8_t*)name, strlen(name));
	md5.append((uint8_t*)driver, strlen(driver));

	string options = kernel_build_options();
	options += kernel_custom_build_options;
	md5.append((uint8_t*)options.c_str(), options.size());

	return md5.get_hex();
}

bool OpenCLDeviceBase::load_kernels(const DeviceRequestedFeatures& requested_features)
{
	VLOG(2) << "Loading kernels for platform " << platform_name
	        << ", device " << device_name << ".";
	/* Verify if device was initialized. */
	if(!device_initialized) {
		fprintf(stderr, "OpenCL: failed to initialize device.\n");
		return false;
	}

	/* Verify we have right opencl version. */
	if(!opencl_version_check())
		return false;

	base_program = OpenCLProgram(this, "base", "kernel.cl", build_options_for_base_program(requested_features));

	base_program.add_kernel(ustring("convert_to_byte"));
	base_program.add_kernel(ustring("convert_to_half_float"));
	base_program.add_kernel(ustring("displace"));
	base_program.add_kernel(ustring("background"));
	base_program.add_kernel(ustring("bake"));
	base_program.add_kernel(ustring("zero_buffer"));

	denoising_program = OpenCLProgram(this, "denoising", "filter.cl", "");
	//denoising_program.add_kernel(ustring("filter_divide_a_b"));
    //denoising_program.add_kernel(ustring("filter_set_feature"));
    denoising_program.add_kernel(ustring("filter_set_color_feature"));
    denoising_program.add_kernel(ustring("filter_get_feature_var_from_pass"));
    denoising_program.add_kernel(ustring("filter_get_var_from_pass"));
    denoising_program.add_kernel(ustring("filter_get_color_feature_var_from_pass"));
    denoising_program.add_kernel(ustring("filter_get_rgbw_from_pass"));
    denoising_program.add_kernel(ustring("filter_set_rgbw_to_pass"));
    //denoising_program.add_kernel(ustring("filter_get_light_var_from_pass"));
    //denoising_program.add_kernel(ustring("filter_get_light_a_b_var_from_pass"));
    //denoising_program.add_kernel(ustring("filter_copy_feature"));
    //denoising_program.add_kernel(ustring("filter_average_feature"));
    //denoising_program.add_kernel(ustring("filter_average_color_feature"));
	//denoising_program.add_kernel(ustring("filter_detect_outliers"));
	//denoising_program.add_kernel(ustring("filter_combine_halves"));
    denoising_program.add_kernel(ustring("filter_construct_transform"));
	denoising_program.add_kernel(ustring("filter_nlm_calc_difference"));
//#ifdef __DENOISING_ENHANCE__
    denoising_program.add_kernel(ustring("filter_temporal_nlm_calc_color_difference"));
    //denoising_program.add_kernel(ustring("filter_copy"));
    //denoising_program.add_kernel(ustring("filter_calc_min_max"));
//#endif  __DENOISING_ENHANCE__
	denoising_program.add_kernel(ustring("filter_nlm_blur"));
	//denoising_program.add_kernel(ustring("filter_nlm_calc_weight"));
	denoising_program.add_kernel(ustring("filter_nlm_update_output"));
	denoising_program.add_kernel(ustring("filter_nlm_normalize"));
    denoising_program.add_kernel(ustring("filter_temporal_nlm_construct_gramian"));
    denoising_program.add_kernel(ustring("filter_invert_gramian"));
    denoising_program.add_kernel(ustring("filter_nlm_accum_inverted_gramian"));
    //denoising_program.add_kernel(ustring("filter_nlm_color_normalize"));
#ifdef __DENOISING_ENHANCE_DOF__
    denoising_program.add_kernel(ustring("filter_blur_feature_var_vertical"));
    denoising_program.add_kernel(ustring("filter_blur_feature_var_horizontal"));
    denoising_program.add_kernel(ustring("filter_blur_color_feature_var_vertical"));
    denoising_program.add_kernel(ustring("filter_blur_color_feature_var_horizontal"));
#endif __DENOISING_ENHANCE_DOF__
    "
	//denoising_program.add_kernel(ustring("filter_finalize"));
	denoising_program.add_kernel(ustring("filter_set_tiles"));

	vector<OpenCLProgram*> programs;
	programs.push_back(&base_program);
	programs.push_back(&denoising_program);
	/* Call actual class to fill the vector with its programs. */
	if(!load_kernels(requested_features, programs)) {
		return false;
	}

	/* Parallel compilation is supported by Cycles, but currently all OpenCL frameworks
	 * serialize the calls internally, so it's not much use right now.
	 * Note: When enabling parallel compilation, use_stdout in the OpenCLProgram constructor
	 * should be set to false as well. */
#if 0
	TaskPool task_pool;
	foreach(OpenCLProgram *program, programs) {
		task_pool.push(function_bind(&OpenCLProgram::load, program));
	}
//{{ robobeg : 2017-10-24
	//task_pool.wait_work();
    task_pool.wait(false, true);
//}} robobeg : 2017-10-24

	foreach(OpenCLProgram *program, programs) {
		VLOG(2) << program->get_log();
		if(!program->is_loaded()) {
			program->report_error();
			return false;
		}
	}
#else
	foreach(OpenCLProgram *program, programs) {
		program->load();
		if(!program->is_loaded()) {
			return false;
		}
	}
#endif

	return true;
}

void OpenCLDeviceBase::mem_alloc(device_memory& mem)
{
	if(mem.name) {
		VLOG(1) << "Buffer allocate: " << mem.name << ", "
			    << string_human_readable_number(mem.memory_size()) << " bytes. ("
			    << string_human_readable_size(mem.memory_size()) << ")";
	}

	size_t size = mem.memory_size();

	/* check there is enough memory available for the allocation */
	cl_ulong max_alloc_size = 0;
	clGetDeviceInfo(cdDevice, CL_DEVICE_MAX_MEM_ALLOC_SIZE, sizeof(cl_ulong), &max_alloc_size, NULL);

	if(DebugFlags().opencl.mem_limit) {
		max_alloc_size = min(max_alloc_size,
		                     cl_ulong(DebugFlags().opencl.mem_limit - stats.mem_used));
	}

	if(size > max_alloc_size) {
		string error = "Scene too complex to fit in available memory.";
		if(mem.name != NULL) {
			error += string_printf(" (allocating buffer %s failed.)", mem.name);
		}
		set_error(error);

		return;
	}

	cl_mem_flags mem_flag;
	void *mem_ptr = NULL;

	if(mem.type == MEM_READ_ONLY || mem.type == MEM_TEXTURE)
		mem_flag = CL_MEM_READ_ONLY;
	else
		mem_flag = CL_MEM_READ_WRITE;

	/* Zero-size allocation might be invoked by render, but not really
	 * supported by OpenCL. Using NULL as device pointer also doesn't really
	 * work for some reason, so for the time being we'll use special case
	 * will null_mem buffer.
	 */
	if(size != 0) {
		mem.device_pointer = (device_ptr)clCreateBuffer(cxContext,
		                                                mem_flag,
		                                                size,
		                                                mem_ptr,
		                                                &ciErr);
		opencl_assert_err(ciErr, "clCreateBuffer");
	}
	else {
		mem.device_pointer = null_mem;
	}

	stats.mem_alloc(size);
	mem.device_size = size;
}

void OpenCLDeviceBase::mem_copy_to(device_memory& mem)
{
	if(mem.type == MEM_TEXTURE) {
		tex_free(mem);
		tex_alloc(mem);
	}
	else {
		if(!mem.device_pointer) {
			mem_alloc(mem);
		}

		/* this is blocking */
		size_t size = mem.memory_size();
		if(size != 0) {
			opencl_assert(clEnqueueWriteBuffer(cqCommandQueue,
			                                   CL_MEM_PTR(mem.device_pointer),
			                                   CL_TRUE,
			                                   0,
			                                   size,
			                                   mem.host_pointer,
			                                   0,
			                                   NULL, NULL));
		}
	}
}

//{{ robobeg: 2018-03-31
void OpenCLDeviceBase::mem_copy_to(device_memory& mem, int y, int w, int h, int elem)
{
    if (mem.type == MEM_TEXTURE) {
        assert(!"mem_copy_to (partial) not supported for textures.");
    }
    else {
        if (!mem.device_pointer) {
            mem_alloc(mem);
        }
        size_t offset = elem*y*w;
        size_t size = elem*w*h;
        /* this is blocking */
        if (size != 0) {
            opencl_assert(clEnqueueWriteBuffer(cqCommandQueue,
                CL_MEM_PTR(device_ptr((uchar*)mem.device_pointer+offset)),
                CL_TRUE,
                0,
                size,
                (uchar*)mem.host_pointer+offset,
                0,
                NULL, NULL));
        }
    }
}


void OpenCLDeviceBase::mem_transfer(device_memory& from, device_memory& to)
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

void OpenCLDeviceBase::mem_copy_from(device_memory& mem, int y, int w, int h, int elem)
{
	size_t offset = elem*y*w;
	size_t size = elem*w*h;
	assert(size != 0);
	opencl_assert(clEnqueueReadBuffer(cqCommandQueue,
	                                  CL_MEM_PTR(mem.device_pointer),
	                                  CL_TRUE,
	                                  offset,
	                                  size,
	                                  (uchar*)mem.host_pointer + offset,
	                                  0,
	                                  NULL, NULL));
}

void OpenCLDeviceBase::mem_zero_kernel(device_ptr mem, size_t size)
{
	cl_kernel ckZeroBuffer = base_program(ustring("zero_buffer"));

	size_t global_size[] = {1024, 1024};
	size_t num_threads = global_size[0] * global_size[1];

	cl_mem d_buffer = CL_MEM_PTR(mem);
	cl_ulong d_offset = 0;
	cl_ulong d_size = 0;

	while(d_offset < size) {
		d_size = std::min<cl_ulong>(num_threads*sizeof(float4), size - d_offset);

		kernel_set_args(ckZeroBuffer, 0, d_buffer, d_size, d_offset);

		ciErr = clEnqueueNDRangeKernel(cqCommandQueue,
		                               ckZeroBuffer,
		                               2,
		                               NULL,
		                               global_size,
		                               NULL,
		                               0,
		                               NULL,
		                               NULL);
		opencl_assert_err(ciErr, "clEnqueueNDRangeKernel");

		d_offset += d_size;
	}
}



void OpenCLDeviceBase::mem_zero(device_memory& mem, int y, int w, int h, int elem)
{
    mem_zero(mem);
}

//{{ robobeg: 2018-03-31

void OpenCLDeviceBase::mem_zero(device_memory& mem)
{
    if (!mem.device_pointer) {
        mem_alloc(mem);
    }

    if (mem.device_pointer) {
        if (base_program.is_loaded()) {
            mem_zero_kernel(mem.device_pointer, mem.memory_size());
        }

        if (mem.host_pointer) {
            memset(mem.host_pointer, 0, mem.memory_size());
        }

        if (!base_program.is_loaded()) {
            void* zero = mem.host_pointer;

            if (!mem.host_pointer) {
                zero = util_aligned_malloc(mem.memory_size(), 16, "OpenCLDeviceBase::mem_zero");
                memset(zero, 0, mem.memory_size());
            }

            opencl_assert(clEnqueueWriteBuffer(cqCommandQueue,
                CL_MEM_PTR(mem.device_pointer),
                CL_TRUE,
                0,
                mem.memory_size(),
                zero,
                0,
                NULL, NULL));

            if (!mem.host_pointer) {
                util_aligned_free(zero);
            }
        }
    }
}

//}} robobeg: 2018-03-31

void OpenCLDeviceBase::mem_free(device_memory& mem)
{
	if(mem.type == MEM_TEXTURE) {
		tex_free(mem);
	}
	else {
		if(mem.device_pointer) {
			if(mem.device_pointer != null_mem) {
				opencl_assert(clReleaseMemObject(CL_MEM_PTR(mem.device_pointer)));
			}
			mem.device_pointer = 0;

			stats.mem_free(mem.device_size);
			mem.device_size = 0;
		}
	}
}

int OpenCLDeviceBase::mem_sub_ptr_alignment()
{
    return OpenCLInfo::mem_sub_ptr_alignment(cdDevice);
}

device_ptr OpenCLDeviceBase::mem_alloc_sub_ptr(device_memory& mem, int offset, int size)
{
	cl_mem_flags mem_flag;
	if(mem.type == MEM_READ_ONLY || mem.type == MEM_TEXTURE)
		mem_flag = CL_MEM_READ_ONLY;
	else
		mem_flag = CL_MEM_READ_WRITE;

	cl_buffer_region info;
	info.origin = mem.memory_elements_size(offset);
	info.size = mem.memory_elements_size(size);

	device_ptr sub_buf = (device_ptr) clCreateSubBuffer(CL_MEM_PTR(mem.device_pointer),
	                                                    mem_flag,
	                                                    CL_BUFFER_CREATE_TYPE_REGION,
	                                                    &info,
	                                                    &ciErr);
	opencl_assert_err(ciErr, "clCreateSubBuffer");
	return sub_buf;
}

void OpenCLDeviceBase::mem_free_sub_ptr(device_ptr device_pointer)
{
	if(device_pointer && device_pointer != null_mem) {
		opencl_assert(clReleaseMemObject(CL_MEM_PTR(device_pointer)));
	}
}

void OpenCLDeviceBase::const_copy_to(const char *name, void *host, size_t size)
{
//{{ robobeg : 2017-10-20
    if (strcmp(name, "__data") == 0)
    {
        if (host == nullptr || size != sizeof(KernelData))
        {
            assert(0);
        }
        else
        {
            memcpy(&m_data, host, size);
        }
    }
//}} robobeg : 2017-10-20

	ConstMemMap::iterator i = const_mem_map.find(name);
	device_vector<uchar> *data;

	if(i == const_mem_map.end()) {
		data = new device_vector<uchar>(this, name, MEM_READ_ONLY);
		data->alloc(size);
		const_mem_map.insert(ConstMemMap::value_type(name, data));
	}
	else {
		data = i->second;
	}

	memcpy(data->data(), host, size);
	data->copy_to_device();
}

void OpenCLDeviceBase::tex_alloc(device_memory& mem)
{
	VLOG(1) << "Texture allocate: " << mem.name << ", "
	        << string_human_readable_number(mem.memory_size()) << " bytes. ("
	        << string_human_readable_size(mem.memory_size()) << ")";

	memory_manager.alloc(mem.name, mem);
	/* Set the pointer to non-null to keep code that inspects its value from thinking its unallocated. */
	mem.device_pointer = 1;
	textures[mem.name] = &mem;
	textures_need_update = true;
}

void OpenCLDeviceBase::tex_free(device_memory& mem)
{
	if(mem.device_pointer) {
		mem.device_pointer = 0;

		if(memory_manager.free(mem)) {
			textures_need_update = true;
		}

		foreach(TexturesMap::value_type& value, textures) {
			if(value.second == &mem) {
				textures.erase(value.first);
				break;
			}
		}
	}
}

size_t OpenCLDeviceBase::global_size_round_up(int group_size, int global_size)
{
	int r = global_size % group_size;
	return global_size + ((r == 0)? 0: group_size - r);
}

void OpenCLDeviceBase::enqueue_kernel(cl_kernel kernel, size_t w, size_t h, bool x_workgroups, size_t max_workgroup_size)
{
	size_t workgroup_size, max_work_items[3];

	clGetKernelWorkGroupInfo(kernel, cdDevice,
		CL_KERNEL_WORK_GROUP_SIZE, sizeof(size_t), &workgroup_size, NULL);
	clGetDeviceInfo(cdDevice,
		CL_DEVICE_MAX_WORK_ITEM_SIZES, sizeof(size_t)*3, max_work_items, NULL);

	if(max_workgroup_size > 0 && workgroup_size > max_workgroup_size) {
		workgroup_size = max_workgroup_size;
	}

	/* Try to divide evenly over 2 dimensions. */
	size_t local_size[2];
	if(x_workgroups) {
		local_size[0] = workgroup_size;
		local_size[1] = 1;
	}
	else {
		size_t sqrt_workgroup_size = max((size_t)sqrt((double)workgroup_size), 1);
		local_size[0] = local_size[1] = sqrt_workgroup_size;
	}

	/* Some implementations have max size 1 on 2nd dimension. */
	if(local_size[1] > max_work_items[1]) {
		local_size[0] = workgroup_size/max_work_items[1];
		local_size[1] = max_work_items[1];
	}

	size_t global_size[2] = {global_size_round_up(local_size[0], w),
	                         global_size_round_up(local_size[1], h)};

	/* Vertical size of 1 is coming from bake/shade kernels where we should
	 * not round anything up because otherwise we'll either be doing too
	 * much work per pixel (if we don't check global ID on Y axis) or will
	 * be checking for global ID to always have Y of 0.
	 */
	if(h == 1) {
		global_size[h] = 1;
	}

	/* run kernel */
	opencl_assert(clEnqueueNDRangeKernel(cqCommandQueue, kernel, 2, NULL, global_size, NULL, 0, NULL, NULL));
	opencl_assert(clFlush(cqCommandQueue));
}

void OpenCLDeviceBase::set_kernel_arg_mem(cl_kernel kernel, cl_uint *narg, const char *name)
{
	cl_mem ptr;

	MemMap::iterator i = mem_map.find(name);
	if(i != mem_map.end()) {
		ptr = CL_MEM_PTR(i->second);
	}
	else {
		/* work around NULL not working, even though the spec says otherwise */
		ptr = CL_MEM_PTR(null_mem);
	}

	opencl_assert(clSetKernelArg(kernel, (*narg)++, sizeof(ptr), (void*)&ptr));
}

void OpenCLDeviceBase::set_kernel_arg_buffers(cl_kernel kernel, cl_uint *narg)
{
	flush_texture_buffers();

	memory_manager.set_kernel_arg_buffers(kernel, narg);
}

void OpenCLDeviceBase::flush_texture_buffers()
{
	if(!textures_need_update) {
		return;
	}
	textures_need_update = false;

	/* Setup slots for textures. */
	int num_slots = 0;

	vector<texture_slot_t> texture_slots;

#define KERNEL_TEX(type, name) \
	if(textures.find(#name) != textures.end()) { \
		texture_slots.push_back(texture_slot_t(#name, num_slots)); \
	} \
	num_slots++;
#include "kernel/kernel_textures.h"

	int num_data_slots = num_slots;

	foreach(TexturesMap::value_type& tex, textures) {
		string name = tex.first;

		if(string_startswith(name, "__tex_image")) {
			int pos = name.rfind("_");
			int id = atoi(name.data() + pos + 1);
			texture_slots.push_back(texture_slot_t(name,
				                                   num_data_slots + id));
			num_slots = max(num_slots, num_data_slots + id + 1);
		}
	}

	/* Realloc texture descriptors buffer. */
	memory_manager.free(texture_info);
	texture_info.resize(num_slots);
	memory_manager.alloc("texture_info", texture_info);

	/* Fill in descriptors */
	foreach(texture_slot_t& slot, texture_slots) {
		TextureInfo& info = texture_info[slot.slot];

		MemoryManager::BufferDescriptor desc = memory_manager.get_descriptor(slot.name);
		info.data = desc.offset;
		info.cl_buffer = desc.device_buffer;

		if(string_startswith(slot.name, "__tex_image")) {
			device_memory *mem = textures[slot.name];

			info.width = mem->data_width;
			info.height = mem->data_height;
			info.depth = mem->data_depth;

			info.interpolation = mem->interpolation;
			info.extension = mem->extension;
		}
	}

	/* Force write of descriptors. */
	memory_manager.free(texture_info);
	memory_manager.alloc("texture_info", texture_info);
}

void OpenCLDeviceBase::film_convert(DeviceTask& task, device_ptr buffer, device_ptr rgba_byte, device_ptr rgba_half)
{
	/* cast arguments to cl types */
	cl_mem d_data = CL_MEM_PTR(const_mem_map["__data"]->device_pointer);
	cl_mem d_rgba = (rgba_byte)? CL_MEM_PTR(rgba_byte): CL_MEM_PTR(rgba_half);
	cl_mem d_buffer = CL_MEM_PTR(buffer);
	cl_int d_x = task.x;
	cl_int d_y = task.y;
	cl_int d_w = task.w;
	cl_int d_h = task.h;
	cl_float d_sample_scale = 1.0f/(task.sample + 1);
	cl_int d_offset = task.offset;
	cl_int d_stride = task.stride;


	cl_kernel ckFilmConvertKernel = (rgba_byte)? base_program(ustring("convert_to_byte")): base_program(ustring("convert_to_half_float"));

	cl_uint start_arg_index =
		kernel_set_args(ckFilmConvertKernel,
		                0,
		                d_data,
		                d_rgba,
		                d_buffer);

	set_kernel_arg_buffers(ckFilmConvertKernel, &start_arg_index);

	start_arg_index += kernel_set_args(ckFilmConvertKernel,
	                                   start_arg_index,
	                                   d_sample_scale,
	                                   d_x,
	                                   d_y,
	                                   d_w,
	                                   d_h,
	                                   d_offset,
	                                   d_stride);

	enqueue_kernel(ckFilmConvertKernel, d_w, d_h);
}

bool OpenCLDeviceBase::denoising_non_local_means(device_ptr image_ptr,
                                                 device_ptr guide_ptr,
                                                 device_ptr variance_ptr,
                                                 device_ptr out_ptr,
                                                 DenoisingTask *task)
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
//    int   f = task->nlm_state.f;
//#endif __DENOISING_ENHANCE__
    float a = task->nlm_state.a;
	float k_2 = task->nlm_state.k_2;
    float clamp_difference = task->nlm_state.clamp_difference;


	int shift_stride = stride*h;
	int num_shifts = (2*r+1)*(2*r+1);
	//int mem_size = sizeof(float)*shift_stride*num_shifts;
    int data_size = shift_stride*num_shifts;

	
//#ifdef __DENOISING_ENHANCE__
#ifdef __DENOISING_ENHANCE_DOF__
    cl_mem weightAccum = CL_MEM_PTR(task->temporary_0_ptr);
	int filter_offset = 0;
	int f = task->get_gaussian_filter(task->nlm_state.sigma_base, filter_offset);
	device_sub_ptr filter(task->gaussian_filter, filter_offset, 2*f+1);
	cl_mem filter_begin = CL_MEM_PTR(*filter);
#else  __DENOISING_ENHANCE_DOF__
    cl_mem weightAccum = CL_MEM_PTR(task->nlm_state.temporary_0_ptr);
    cl_mem filterOffset = CL_MEM_PTR(task->gaussian_filter.device_pointer + task->btgMap[task->nlm_state.f].offset * sizeof(float));
#endif __DENOISING_ENHANCE_DOF__
//#endif __DENOISING_ENHANCE__

    task->storage.temporary_mem.alloc_to_device(2 * data_size, false);

	//cl_mem difference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
	//opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");
	//cl_mem blurDifference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
	//opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");
    device_sub_ptr difference_sub(task->storage.temporary_mem, 0, data_size);
    device_sub_ptr blurDifference_sub(task->storage.temporary_mem, data_size, data_size);
    cl_mem difference = CL_MEM_PTR(*difference_sub);
    cl_mem blurDifference = CL_MEM_PTR(*blurDifference_sub);

	cl_mem image_mem = CL_MEM_PTR(image_ptr);
	cl_mem guide_mem = CL_MEM_PTR(guide_ptr);
	cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
	cl_mem out_mem = CL_MEM_PTR(out_ptr);
#ifdef __DENOISING_ENHANCE_DOF__
    mem_zero_kernel(task->temporary_0_ptr, sizeof(float)*stride*h);
#else  __DENOISING_ENHANCE_DOF__
    mem_zero_kernel(task->nlm_state.temporary_0_ptr, sizeof(float)*stride*h);
#endif __DENOISING_ENHANCE_DOF__
    mem_zero_kernel(out_ptr, sizeof(float)*stride*h);

	cl_kernel ckNLMCalcDifference = denoising_program(ustring("filter_nlm_calc_difference"));
	cl_kernel ckNLMBlur           = denoising_program(ustring("filter_nlm_blur"));
	//cl_kernel ckNLMCalcWeight     = denoising_program(ustring("filter_nlm_calc_weight"));
	cl_kernel ckNLMUpdateOutput   = denoising_program(ustring("filter_nlm_update_output"));
	cl_kernel ckNLMNormalize      = denoising_program(ustring("filter_nlm_normalize"));

	kernel_set_args(ckNLMCalcDifference, 0,
	                guide_mem,
	                variance_mem,
	                difference,
	                w, h, stride,
	                shift_stride,
//#ifdef __DENOISING_ENHANCE__
                    r, a, k_2, clamp_difference
);
//#else  __DENOISING_ENHANCE__
//	                r, 0, a, k_2);
//#endif  __DENOISING_ENHANCE__
	kernel_set_args(ckNLMBlur, 0,
	                difference,
	                blurDifference,
	                w, h, stride,
	                shift_stride,
	                r, 
					f,
#ifdef __DENOISING_ENHANCE_DOF__
					filter_begin
#else  __DENOISING_ENHANCE_DOF__
					filterOffset
#endif __DENOISING_ENHANCE_DOF__
                    );

//	kernel_set_args(ckNLMCalcWeight, 0,
//	                blurDifference,
//	                difference,
//	                w, h, stride,
//	                shift_stride,
//                    r, f
////#ifdef __DENOISING_ENHANCE__
//                    , filterOffset
////#endif __DENOISING_ENHANCE__
//                    );
	kernel_set_args(ckNLMUpdateOutput, 0,
	                blurDifference,
	                image_mem,
	                out_mem,
	                weightAccum,
	                w, h, stride,
	                shift_stride,
                    r, 
					f,
#ifdef __DENOISING_ENHANCE_DOF__
                    filter_begin
#else  __DENOISING_ENHANCE_DOF__
					filterOffset
#endif __DENOISING_ENHANCE_DOF__
                    );

	enqueue_kernel(ckNLMCalcDifference, w*h, num_shifts, true);
	enqueue_kernel(ckNLMBlur,           w*h, num_shifts, true);
	//enqueue_kernel(ckNLMCalcWeight,     w*h, num_shifts, true);
	//enqueue_kernel(ckNLMBlur,           w*h, num_shifts, true);
	enqueue_kernel(ckNLMUpdateOutput,   w*h, num_shifts, true);

	//opencl_assert(clReleaseMemObject(difference));
	//opencl_assert(clReleaseMemObject(blurDifference));

	kernel_set_args(ckNLMNormalize, 0,
	                out_mem, weightAccum, w, h, stride);
	enqueue_kernel(ckNLMNormalize, w, h);

	return true;
}

//bool OpenCLDeviceBase::denoising_non_local_means_for_color(device_ptr image_ptr,
//    device_ptr guide_ptr,
//    device_ptr variance_ptr,
//    device_ptr out_ptr,
//    DenoisingTask *task)
//{
//
//    int stride = task->buffer.stride;
//    int w = task->buffer.width;
//    int h = task->buffer.h;
//    int r = task->nlm_state.r;
//    //#ifdef __DENOISING_ENHANCE__
//    int   f = task->btgMap[task->nlm_state.f].f;
//    //#else __DENOISING_ENHANCE__
//    //    int   f = task->nlm_state.f;
//    //#endif __DENOISING_ENHANCE__
//    float a = task->nlm_state.a;
//    float k_2 = task->nlm_state.k_2;
//
//    int shift_stride = stride*h;
//    int num_shifts = (2 * r + 1)*(2 * r + 1);
//    //int mem_size = sizeof(float)*shift_stride*num_shifts;
//    int data_size = shift_stride*num_shifts;
//
//    cl_mem weightAccum = CL_MEM_PTR(task->nlm_state.temporary_0_ptr);
//    //#ifdef __DENOISING_ENHANCE__
//    cl_mem filterOffset = CL_MEM_PTR(task->gaussian_filter.device_pointer + task->btgMap[task->nlm_state.f].offset * sizeof(float));
//    //#endif __DENOISING_ENHANCE__
//
//    task->storage.temporary_mem.alloc_to_device(2 * data_size, false);
//
//    //cl_mem difference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
//    //opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");
//    //cl_mem blurDifference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
//    //opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");
//    cl_mem difference = CL_MEM_PTR(task->storage.temporary_mem.device_pointer);
//    cl_mem blurDifference = CL_MEM_PTR(task->storage.temporary_mem.device_pointer + sizeof(float) * data_size);
//
//    cl_mem image_mem = CL_MEM_PTR(image_ptr);
//    cl_mem guide_mem = CL_MEM_PTR(guide_ptr);
//    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
//    cl_mem out_mem = CL_MEM_PTR(out_ptr);
//
//    mem_zero_kernel(task->nlm_state.temporary_0_ptr, sizeof(float)*stride*h);
//    mem_zero_kernel(out_ptr, sizeof(float)*stride*h);
//    mem_zero_kernel(out_ptr + task->buffer.pass_stride*sizeof(float), sizeof(float)*stride*h);
//    mem_zero_kernel(out_ptr + 2*task->buffer.pass_stride*sizeof(float), sizeof(float)*stride*h);
//
//    cl_kernel ckNLMCalcDifference = denoising_program(ustring("filter_nlm_calc_color_difference"));
//    cl_kernel ckNLMBlur = denoising_program(ustring("filter_nlm_blur"));
//    cl_kernel ckNLMCalcWeight = denoising_program(ustring("filter_nlm_calc_weight"));
//    cl_kernel ckNLMUpdateOutput = denoising_program(ustring("filter_nlm_color_update_output"));
//    cl_kernel ckNLMNormalize = denoising_program(ustring("filter_nlm_color_normalize"));
//
//    kernel_set_args(ckNLMCalcDifference, 0,
//        guide_mem,
//        variance_mem,
//        difference,
//        w, h, stride,
//        shift_stride,
//        //#ifdef __DENOISING_ENHANCE__
//        r, task->buffer.pass_stride, a, k_2);
//    //#else  __DENOISING_ENHANCE__
//    //	                r, 0, a, k_2);
//    //#endif  __DENOISING_ENHANCE__
//    kernel_set_args(ckNLMBlur, 0,
//        difference,
//        blurDifference,
//        w, h, stride,
//        shift_stride,
//        r, f
//        //#ifdef __DENOISING_ENHANCE__
//        , filterOffset
//        //#endif __DENOISING_ENHANCE__
//        );
//    kernel_set_args(ckNLMCalcWeight, 0,
//        blurDifference,
//        difference,
//        w, h, stride,
//        shift_stride,
//        r, f
//        //#ifdef __DENOISING_ENHANCE__
//        , filterOffset
//        //#endif __DENOISING_ENHANCE__
//        );
//    kernel_set_args(ckNLMUpdateOutput, 0,
//        blurDifference,
//        image_mem,
//        out_mem,
//        weightAccum,
//        w, h, stride,
//        shift_stride,
//        r, f
//        //#ifdef __DENOISING_ENHANCE__
//        , filterOffset
//        , task->buffer.pass_stride
//        //#endif __DENOISING_ENHANCE__
//        );
//
//    enqueue_kernel(ckNLMCalcDifference, w*h, num_shifts, true);
//    enqueue_kernel(ckNLMBlur, w*h, num_shifts, true);
//    enqueue_kernel(ckNLMCalcWeight, w*h, num_shifts, true);
//    enqueue_kernel(ckNLMBlur, w*h, num_shifts, true);
//    enqueue_kernel(ckNLMUpdateOutput, w*h, num_shifts, true);
//
//    //opencl_assert(clReleaseMemObject(difference));
//    //opencl_assert(clReleaseMemObject(blurDifference));
//
//    kernel_set_args(ckNLMNormalize, 0,
//        image_mem, out_mem, weightAccum, w, h, stride, task->buffer.pass_stride);
//    enqueue_kernel(ckNLMNormalize, w, h);
//
//    return true;
//}

bool OpenCLDeviceBase::denoising_construct_transform(DenoisingTask *task)
{
	cl_mem buffer_mem = CL_MEM_PTR(task->buffer.mem.device_pointer);
	cl_mem transform_mem = CL_MEM_PTR(task->storage.transform.device_pointer);
	cl_mem rank_mem = CL_MEM_PTR(task->storage.rank.device_pointer);

	cl_kernel ckFilterConstructTransform = denoising_program(ustring("filter_construct_transform"));

	kernel_set_args(ckFilterConstructTransform, 0,
	                buffer_mem,
	                transform_mem,
	                rank_mem,
                    task->reconstruction_state.filter_window,
	                task->rect_local,
                    task->buffer.stride,
	                task->buffer.pass_stride,
                    task->radius,
//{{ robobeg: 2018-05-30
                    task->temporal_radius,
                    task->buffer.frame_passes * task->buffer.pass_stride,
//}} robobeg: 2018-05-30
	                task->pca_threshold);

	enqueue_kernel(ckFilterConstructTransform,
                    task->reconstruction_state.filter_window.z - task->reconstruction_state.filter_window.x,
                    task->reconstruction_state.filter_window.w - task->reconstruction_state.filter_window.y,
	               256);

	return true;
}

bool OpenCLDeviceBase::denoising_collaborative_regression(
    device_ptr image_ptr,
    device_ptr guide_ptr,
    device_ptr variance_ptr,
    device_ptr out_ptr,
    DenoisingTask *task)
{
    mem_zero(task->storage.XtWX);
    mem_zero(task->storage.XtWY);

    int4 rect = task->rect;
    int stride = task->buffer.stride;
    int w = task->buffer.width;
    int h = task->buffer.h;
    int r = task->radius;
    int final_r = task->final_radius;
//{{ robobeg: 2018-05-30
    int   s = 2 * r + 1;
    int   temporal_radius = task->temporal_radius;
    int   final_temporal_radius = task->final_temporal_radius;
    float temporal_factor = task->temporal_factor;
    int   num_frames = temporal_radius * 2 + 1;
    int   num_final_frames = final_temporal_radius * 2 + 1;
    int   frame_stride = task->buffer.frame_passes * task->buffer.pass_stride;
//}} robobeg: 2018-05-30

#ifndef __DENOISING_ENHANCE_DOF__
    int   f = task->btgMap[task->nlm_state.f].f;
#endif __DENOISING_ENHANCE_DOF__

    float a = task->nlm_state.a;
    float k_2 = task->nlm_state.k_2;
    float clamp_difference = task->nlm_state.clamp_difference;


    int shift_stride = stride*h;
    int num_shifts = s * s * num_frames;
    int data_size = shift_stride*num_shifts;
    device_ptr null_ptr = (device_ptr)0;

    //#ifdef __DENOISING_ENHANCE__
    cl_mem buffer_mem = CL_MEM_PTR(task->buffer.mem.device_pointer);
    cl_mem transform_mem = CL_MEM_PTR(task->storage.transform.device_pointer);
    cl_mem rank_mem = CL_MEM_PTR(task->storage.rank.device_pointer);
    cl_mem XtWX_mem = CL_MEM_PTR(task->storage.XtWX.device_pointer);
    cl_mem XtWY_mem = CL_MEM_PTR(task->storage.XtWY.device_pointer);
    //cl_mem weightAccum = CL_MEM_PTR(task->nlm_state.temporary_0_ptr);
#ifdef __DENOISING_ENHANCE_DOF__
	int filter_offset = 0;
	int f = task->get_gaussian_filter(task->nlm_state.sigma_base, filter_offset);
	device_sub_ptr filter(task->gaussian_filter, filter_offset, 2*f+1);
	cl_mem filter_begin = CL_MEM_PTR(*filter);
#else  __DENOISING_ENHANCE_DOF__
    cl_mem filterOffset = CL_MEM_PTR(task->gaussian_filter.device_pointer + task->btgMap[task->nlm_state.f].offset * sizeof(float));
#endif __DENOISING_ENHANCE_DOF__
    cl_mem null_mem = CL_MEM_PTR(null_ptr);
    //cl_mem difference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
    //opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");
    //cl_mem blurDifference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
    //opencl_assert_err(ciErr, "clCreateBuffer denoising_non_local_means");

    task->storage.temporary_mem.alloc_to_device(2 * data_size, false);
    device_sub_ptr difference_sub(task->storage.temporary_mem, 0, data_size);
    device_sub_ptr blurDifference_sub(task->storage.temporary_mem, data_size, data_size);
    cl_mem difference = CL_MEM_PTR(*difference_sub);
    cl_mem blurDifference = CL_MEM_PTR(*blurDifference_sub);

    cl_mem image_mem = CL_MEM_PTR(image_ptr);
    cl_mem guide_mem = CL_MEM_PTR(guide_ptr);
    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
    cl_mem out_mem = CL_MEM_PTR(out_ptr);
    cl_mem ref_image_mem = CL_MEM_PTR(image_ptr + sizeof(float) * temporal_radius * frame_stride );

    cl_mem radius_coord_mem = CL_MEM_PTR(task->radius_coords.device_pointer);
    cl_mem final_radius_coord_mem = CL_MEM_PTR(task->final_radius_coords.device_pointer);

    int radius_coords_size = (int)task->radius_coords.size();
    int final_radius_coords_size = (int)task->final_radius_coords.size();

    //mem_zero_kernel(task->nlm_state.temporary_0_ptr, sizeof(float)*shift_stride);
    //mem_zero_kernel(out_ptr, sizeof(float)*shift_stride);
    //mem_zero_kernel(out_ptr + task->buffer.pass_stride*sizeof(float), sizeof(float)*shift_stride);
    //mem_zero_kernel(out_ptr + 2 * task->buffer.pass_stride*sizeof(float), sizeof(float)*shift_stride);

    cl_kernel ckNLMCalcDifference = denoising_program(ustring("filter_temporal_nlm_calc_color_difference"));
    cl_kernel ckNLMBlur = denoising_program(ustring("filter_temporal_nlm_blur"));
    //cl_kernel ckNLMCalcWeight = denoising_program(ustring("filter_nlm_calc_weight"));
    cl_kernel ckNLMConstructGramian = denoising_program(ustring("filter_temporal_nlm_construct_gramian"));
    cl_kernel ckInvertGramian = denoising_program(ustring("filter_invert_gramian"));
    cl_kernel ckNLMAccumInvertedGramian = denoising_program(ustring("filter_temporal_nlm_accum_inverted_gramian"));
    //cl_kernel ckNLMColorNormalize = denoising_program(ustring("filter_nlm_color_normalize"));




    kernel_set_args(ckNLMCalcDifference, 0,
        guide_mem,
        variance_mem,
        difference,
        w, h, stride,
        shift_stride,
        //#ifdef __DENOISING_ENHANCE__
        r, 
        temporal_radius,
        temporal_factor,
        frame_stride,
        task->buffer.pass_stride, a, k_2, clamp_difference, task->color_weighting
        );
    //#else  __DENOISING_ENHANCE__
    //	                r, 0, a, k_2);
    //#endif  __DENOISING_ENHANCE__
    kernel_set_args(ckNLMBlur, 0,
        difference,
        blurDifference,
        w, h, stride,
        shift_stride,
        r,
		f,
#ifdef __DENOISING_ENHANCE_DOF__
		filter_begin
#else __DENOISING_ENHANCE_DOF__
        filterOffset
#endif __DENOISING_ENHANCE_DOF__
        );
    //kernel_set_args(ckNLMCalcWeight, 0,
    //    blurDifference,
    //    difference,
    //    w, h, stride,
    //    shift_stride,
    //    r, f
    //    //#ifdef __DENOISING_ENHANCE__
    //    , filterOffset
    //    //#endif __DENOISING_ENHANCE__
    //    );
    kernel_set_args(ckNLMConstructGramian, 0,
        image_mem,
//{{ robobeg: 2018-05-31
        //variance_mem,
//}} robobeg: 2018-05-31
        blurDifference,
        difference,
        buffer_mem,
        transform_mem,
        rank_mem,
        XtWX_mem,
        XtWY_mem,
        task->reconstruction_state.filter_window,
        w, h, stride,
        shift_stride,
        r, 
//{{ robobeg: 2018-05-31
        temporal_radius,
        frame_stride,
//}} robobeg: 2018-05-31
		f,
#ifdef __DENOISING_ENHANCE_DOF__
		filter_begin
#else __DENOISING_ENHANCE_DOF__
		filterOffset
#endif __DENOISING_ENHANCE_DOF__
        task->buffer.pass_stride,
        radius_coord_mem,
        radius_coords_size
        );
    enqueue_kernel(ckNLMCalcDifference, w*h, num_shifts, true);
    enqueue_kernel(ckNLMBlur, w*h, num_shifts, true);
    //enqueue_kernel(ckNLMCalcWeight, w*h, num_shifts, true);
    //enqueue_kernel(ckNLMBlur, w*h, num_shifts, true);
    enqueue_kernel(ckNLMConstructGramian, w*h, radius_coords_size * num_frames, true, 256);

    //opencl_assert(clReleaseMemObject(difference));
    //opencl_assert(clReleaseMemObject(blurDifference));

    //kernel_set_args(ckInvertGramian, 0,
    //    task->buffer.stride,
    //    task->buffer.pass_stride,
    //    image2_mem,
    //    rank_mem,
    //    XtWX_mem,
    //    XtWY_mem,
    //    out_mem,
    //    task->reconstruction_state.filter_window);
    //enqueue_kernel(ckInvertGramian
    //    , task->reconstruction_state.filter_window.z - task->reconstruction_state.filter_window.x
    //    , task->reconstruction_state.filter_window.w - task->reconstruction_state.filter_window.y);

    kernel_set_args(ckInvertGramian, 0,
        task->buffer.stride,
        task->buffer.pass_stride,
        null_mem,
        rank_mem,
        XtWX_mem,
        XtWY_mem,
        null_mem,
        task->reconstruction_state.filter_window);
    enqueue_kernel(ckInvertGramian
        , task->reconstruction_state.filter_window.z - task->reconstruction_state.filter_window.x
        , task->reconstruction_state.filter_window.w - task->reconstruction_state.filter_window.y);


    kernel_set_args(ckNLMAccumInvertedGramian, 0,
        difference,
        buffer_mem,
        transform_mem,
        rank_mem,
        XtWY_mem,
        out_mem,
        task->reconstruction_state.filter_window,
        w, h, stride,
        shift_stride,
        r,
        final_r,
//{{ robobeg: 2018-05-31
        temporal_radius,
        final_temporal_radius,
        frame_stride,
//}} robobeg: 2018-05-31
        task->buffer.pass_stride,
        final_radius_coord_mem,
        final_radius_coords_size
        );
    enqueue_kernel(ckNLMAccumInvertedGramian, w*h, final_radius_coords_size * num_final_frames, true);

    //kernel_set_args(ckNLMColorNormalize, 0,
    //    ref_image_mem, out_mem, weightAccum, rect, task->filter_local, stride, task->buffer.pass_stride);
    //enqueue_kernel(ckNLMColorNormalize
    //    , task->filter_area.z
    //    , task->filter_area.w);

    return true;
}

//bool OpenCLDeviceBase::denoising_reconstruct(
////{{ robobeg: 2018-01-14               
//    //    device_ptr color_ptr,
//    //device_ptr color_variance_ptr,
//    int color_var_offset,
////}} robobeg: 2018-01-14    
//                                             device_ptr output_ptr,
////{{ robobeg: 2018-01-14
//                                             int denoising_data_offset,
//                                             float k_2,
////}} robobeg: 2018-01-14
//                                             DenoisingTask *task)
//{
//	mem_zero(task->storage.XtWX);
//	mem_zero(task->storage.XtWY);
//
// //{{ robobeg: 2018-01-14 
//    device_sub_ptr color_ptr_(task->buffer.mem, color_var_offset * task->buffer.pass_stride, 3 * task->buffer.pass_stride);
//    device_sub_ptr color_var_ptr_(task->buffer.mem, (color_var_offset + 3) * task->buffer.pass_stride, 3 * task->buffer.pass_stride);
////#ifdef __DENOISING_ENHANCE__
////    device_sub_ptr min_ptr_(task->buffer.mem, (color_var_offset + 6) * task->buffer.pass_stride, 3 * task->buffer.pass_stride);
////    device_sub_ptr max_ptr_(task->buffer.mem, (color_var_offset + 9) * task->buffer.pass_stride, 3 * task->buffer.pass_stride);
////    device_ptr min_ptr((device_ptr)((float*)(*min_ptr_) + (task->filter_area.y - task->rect.y)*task->buffer.stride + (task->filter_area.x - task->rect.x)));
////    device_ptr max_ptr((device_ptr)((float*)(*max_ptr_) + (task->filter_area.y - task->rect.y)*task->buffer.stride + (task->filter_area.x - task->rect.x)));
////    if (task->minmax_radius <= 0)
////    {
////        min_ptr = max_ptr = 0;
////    }
////#endif __DENOISING_ENHANCE__
//    device_ptr color_ptr(*color_ptr_);
//    device_ptr color_variance_ptr(*color_var_ptr_);
////}} robobeg: 2018-01-14 
//
//	cl_mem color_mem = CL_MEM_PTR(color_ptr);
//	cl_mem color_variance_mem = CL_MEM_PTR(color_variance_ptr);
////#ifdef __DENOISING_ENHANCE__
////    cl_mem min_mem = CL_MEM_PTR(min_ptr);
////    cl_mem max_mem = CL_MEM_PTR(max_ptr);
////#endif __DENOISING_ENHANCE__
//	cl_mem output_mem = CL_MEM_PTR(output_ptr);
//
//	cl_mem buffer_mem = CL_MEM_PTR(task->buffer.mem.device_pointer);
//	cl_mem transform_mem = CL_MEM_PTR(task->storage.transform.device_pointer);
//	cl_mem rank_mem = CL_MEM_PTR(task->storage.rank.device_pointer);
//	cl_mem XtWX_mem = CL_MEM_PTR(task->storage.XtWX.device_pointer);
//	cl_mem XtWY_mem = CL_MEM_PTR(task->storage.XtWY.device_pointer);
////#ifdef __DENOISING_ENHANCE__
//    cl_mem filterOffset = CL_MEM_PTR(task->gaussian_filter.device_pointer + task->btgMap[4].offset * sizeof(float));
////#endif __DENOISING_ENHANCE__
//
//
////#ifdef __DENOISING_ENHANCE__
//    cl_kernel ckNLMCalcDifference = denoising_program(ustring("filter_nlm_calc_color_difference"));
////#else  __DENOISING_ENHANCE__
////	cl_kernel ckNLMCalcDifference   = denoising_program(ustring("filter_nlm_calc_difference"));
////#endif  __DENOISING_ENHANCE__
//	cl_kernel ckNLMBlur             = denoising_program(ustring("filter_nlm_blur"));
//	cl_kernel ckNLMCalcWeight       = denoising_program(ustring("filter_nlm_calc_weight"));
//	cl_kernel ckNLMConstructGramian = denoising_program(ustring("filter_nlm_construct_gramian"));
//	cl_kernel ckFinalize            = denoising_program(ustring("filter_finalize"));
//
////#ifdef __DENOISING_ENHANCE__
//    int   f = task->btgMap[4].f;
////#endif __DENOISING_ENHANCE__
//	int w = task->reconstruction_state.source_w;
//	int h = task->reconstruction_state.source_h;
//	int stride = task->buffer.stride;
//
//	int shift_stride = stride*h;
//	int num_shifts = (2*task->radius + 1)*(2*task->radius + 1);
//	int mem_size = sizeof(float)*shift_stride*num_shifts;
//
//	cl_mem difference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
//	opencl_assert_err(ciErr, "clCreateBuffer denoising_reconstruct");
//	cl_mem blurDifference = clCreateBuffer(cxContext, CL_MEM_READ_WRITE, mem_size, NULL, &ciErr);
//	opencl_assert_err(ciErr, "clCreateBuffer denoising_reconstruct");
//
//	kernel_set_args(ckNLMCalcDifference, 0,
//	                color_mem,
//	                color_variance_mem,
//	                difference,
//	                w, h, stride,
//	                shift_stride,
//	                task->radius,
//	                task->buffer.pass_stride,
//
//		                1.0f, //a, 
////{{ robobeg: 2018-01-18
//                        //task->nlm_k_2
//                        k_2
////}} robobeg: 2018-01-18
//                        );
//        kernel_set_args(ckNLMBlur, 0,
//            difference,
//            blurDifference,
//            w, h, stride,
//            shift_stride,
////#ifdef __DENOISING_ENHANCE__
//            task->radius, f, filterOffset);
////#else  __DENOISING_ENHANCE__
////            task->radius, 4);
////#endif __DENOISING_ENHANCE__
//        kernel_set_args(ckNLMCalcWeight, 0,
//            blurDifference,
//            difference,
//            w, h, stride,
//            shift_stride,
////#ifdef __DENOISING_ENHANCE__
//            task->radius, f, filterOffset);
////#else  __DENOISING_ENHANCE__
////            task->radius, 4);
////#endif __DENOISING_ENHANCE__
//		kernel_set_args(ckNLMConstructGramian, 0,
//		                blurDifference,
//		                buffer_mem,
//		                transform_mem,
//		                rank_mem,
//		                XtWX_mem,
//		                XtWY_mem,
//                        task->reconstruction_state.filter_window,
//                        w, h, stride,
//                        shift_stride,
////#ifdef __DENOISING_ENHANCE__
//                        task->radius, f, filterOffset,
////#else  __DENOISING_ENHANCE__
////                        task->radius, 4,
////#endif __DENOISING_ENHANCE__
//	                    task->buffer.pass_stride
////{{ robobeg: 2018-01-15              
//                        , color_var_offset
////}} robobeg: 2018-01-15                
//                        );
//
//	enqueue_kernel(ckNLMCalcDifference,   w*h, num_shifts, true);
//	enqueue_kernel(ckNLMBlur,             w*h, num_shifts, true);
//	enqueue_kernel(ckNLMCalcWeight,       w*h, num_shifts, true);
//	enqueue_kernel(ckNLMBlur,             w*h, num_shifts, true);
//	enqueue_kernel(ckNLMConstructGramian, w*h, num_shifts, true, 256);
//
//	opencl_assert(clReleaseMemObject(difference));
//	opencl_assert(clReleaseMemObject(blurDifference));
//
//	kernel_set_args(ckFinalize, 0,
//	                output_mem,
//	                rank_mem,
//	                XtWX_mem,
//	                XtWY_mem,
//	                task->filter_area,
//	                task->reconstruction_state.buffer_params,
////{{ robobeg: 2018-01-15
//                    denoising_data_offset,
////#ifdef __DENOISING_ENHANCE__
////                    min_mem,
////                    max_mem,
////                    task->buffer.stride,
////                    task->buffer.pass_stride,
////#endif  __DENOISING_ENHANCE__
////}} robobeg: 2018-01-15
//	                task->render_buffer.samples);
//	enqueue_kernel(ckFinalize, w, h);
//
//	return true;
//}

//bool OpenCLDeviceBase::denoising_combine_halves(device_ptr a_ptr,
//                                                device_ptr b_ptr,
//                                                device_ptr mean_ptr,
//                                                device_ptr variance_ptr,
//                                                int r, int4 rect,
//                                                DenoisingTask *task)
//{
//	cl_mem a_mem = CL_MEM_PTR(a_ptr);
//	cl_mem b_mem = CL_MEM_PTR(b_ptr);
//	cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
//	cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
//
//	cl_kernel ckFilterCombineHalves = denoising_program(ustring("filter_combine_halves"));
//
//	kernel_set_args(ckFilterCombineHalves, 0,
//	                mean_mem,
//	                variance_mem,
//	                a_mem,
//	                b_mem,
//	                rect,
//	                r);
//	enqueue_kernel(ckFilterCombineHalves,
//	               task->rect.z-task->rect.x,
//	               task->rect.w-task->rect.y);
//
//	return true;
//}

//{{ robobeg: 2018-03-21
//bool OpenCLDeviceBase::denoising_divide_a_b(
//    int a_offset, int a_var_offset,
//    int b_offset, int b_var_offset,
//    device_ptr a_ptr,
//                                               device_ptr b_ptr,
//                                               device_ptr mean_ptr,
//                                               device_ptr sample_variance_ptr,
//                                               device_ptr sv_variance_ptr,
//                                               device_ptr buffer_variance_ptr,
//                                               DenoisingTask *task)
//{
//	cl_mem a_mem = CL_MEM_PTR(a_ptr);
//	cl_mem b_mem = CL_MEM_PTR(b_ptr);
//    cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
//	cl_mem sample_variance_mem = CL_MEM_PTR(sample_variance_ptr);
//	cl_mem sv_variance_mem = CL_MEM_PTR(sv_variance_ptr);
//	cl_mem buffer_variance_mem = CL_MEM_PTR(buffer_variance_ptr);
//
//    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer);
//	cl_mem tiles_mem = CL_MEM_PTR(task->tiles_mem.device_pointer);
//
//	cl_kernel ckFilterDivideShadow = denoising_program(ustring("filter_divide_a_b"));
//
//	kernel_set_args(ckFilterDivideShadow, 0,
//                    render_buffer_mem,
//	                tiles_mem,
//                    a_offset,
//                    a_var_offset,
//                    b_offset,
//                    b_var_offset,
//	                a_mem,
//	                b_mem,
//                    mean_mem,
//	                sample_variance_mem,
//	                sv_variance_mem,
//	                buffer_variance_mem,
//	                task->rect);
//	enqueue_kernel(ckFilterDivideShadow,
//	               task->rect.z-task->rect.x,
//	               task->rect.w-task->rect.y);
//
//	return true;
//}
//}} robobeg: 2018-03-21

//#ifdef __DENOISING_ENHANCE__
//bool OpenCLDeviceBase::denoising_calc_min_max(device_ptr img_ptr,
//    device_ptr min_ptr,
//    device_ptr max_ptr,
//    int r,
//    DenoisingTask *task)
//{
//    cl_mem img_mem = CL_MEM_PTR(img_ptr);
//    cl_mem min_mem = CL_MEM_PTR(min_ptr);
//    cl_mem max_mem = CL_MEM_PTR(max_ptr);
//
//    {
//        cl_kernel ckFilterCopy = denoising_program(ustring("filter_copy"));
//
//        kernel_set_args(ckFilterCopy, 0,
//            task->render_buffer.samples,
//            img_mem,
//            min_mem,
//            task->rect);
//        enqueue_kernel(ckFilterCopy,
//            task->rect.z - task->rect.x,
//            task->rect.w - task->rect.y);
//    }
//    {
//        cl_kernel ckFilterCalcMinMax = denoising_program(ustring("filter_calc_min_max"));
//        int4 rect = task->rect;
//        int w = rect.z - rect.x;
//        int h = rect.w - rect.y;
//        int num_shifts = (2 * r + 1)*(2 * r + 1);
//        int stride = task->buffer.stride;
//
//        kernel_set_args(ckFilterCalcMinMax, 0,
//            img_mem,
//            min_mem,
//            max_mem,
//            w, h, stride,
//            r);
//        enqueue_kernel(ckFilterCalcMinMax, w*h*num_shifts, 1, true);
//    }
//
//    return true;
//
//
//}
//#endif __DENOISING_ENHANCE__


//bool OpenCLDeviceBase::denoising_set_feature(int to_pass_offset,
//    device_ptr from_ptr,
//    DenoisingTask *task)
//{
//    cl_mem from_mem = CL_MEM_PTR(from_ptr);
//    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer);
//
//    cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_set_feature"));
//
//    kernel_set_args(ckFilterGetFeature, 0,
//        render_buffer_mem,
//        to_pass_offset,
//        from_mem,
//        task->rect,
//        task->filter_area);
//    enqueue_kernel(ckFilterGetFeature,
//        task->filter_area.z,
//        task->filter_area.w);
//
//    return true;
//}

bool OpenCLDeviceBase::denoising_set_color_feature(int frame,
    int to_pass_offset,
    device_ptr from1_ptr,
    device_ptr from1_image_ptr,
    device_ptr from2_ptr,
    device_ptr from2_image_ptr,
    DenoisingTask *task)
{
    cl_mem from1_mem = CL_MEM_PTR(from1_ptr);
    cl_mem from1_image_mem = CL_MEM_PTR(from1_image_ptr);
    cl_mem from2_mem = CL_MEM_PTR(from2_ptr);
    cl_mem from2_image_mem = CL_MEM_PTR(from2_image_ptr);

    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*frame);

    cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_set_color_feature"));

    kernel_set_args(ckFilterGetFeature, 0,
        render_buffer_mem,
        to_pass_offset,
        from1_mem,
        from1_image_mem,
        from2_mem,
        from2_image_mem,
        task->rect,
        task->filter_area,
        task->buffer.pass_stride,
        task->render_buffer_pass_stride
        );
    enqueue_kernel(ckFilterGetFeature,
        task->filter_area.z,
        task->filter_area.w,
        task->buffer.pass_stride);

    return true;
}

bool OpenCLDeviceBase::denoising_get_rgbw_from_pass(
    int frame,
    int rgbw_offset,
    device_ptr rgbw_ptr,
    DenoisingTask *task)
{
    cl_mem rgbw_mem = CL_MEM_PTR(rgbw_ptr);
    int iTemporalRadius = task->temporal_radius;
    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*(frame - iTemporalRadius + iFinalTemporalRadius));

    cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_get_rgbw_from_pass"));

    kernel_set_args(ckFilterGetFeature, 0,
        render_buffer_mem,
        rgbw_offset,
        rgbw_mem,
        task->rect,
        task->filter_area,
        task->buffer.pass_stride,
        task->render_buffer_pass_stride
        );
    enqueue_kernel(ckFilterGetFeature,
        task->filter_area.z,
        task->filter_area.w,
        task->buffer.pass_stride);

    return true;
}


bool OpenCLDeviceBase::denoising_set_rgbw_to_pass(
    int frame,
    int rgbw_offset,
    device_ptr rgbw_ptr,
    DenoisingTask *task)
{
    cl_mem rgbw_mem = CL_MEM_PTR(rgbw_ptr);
    int iTemporalRadius = task->temporal_radius;
    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*(frame - iTemporalRadius + iFinalTemporalRadius));

    cl_kernel ckFilterSetFeature = denoising_program(ustring("filter_set_rgbw_to_pass"));

    kernel_set_args(ckFilterSetFeature, 0,
        render_buffer_mem,
        rgbw_offset,
        rgbw_mem,
        task->rect,
        task->filter_area,
        task->buffer.pass_stride,
        task->render_buffer_pass_stride
        );
    enqueue_kernel(ckFilterSetFeature,
        task->filter_area.z,
        task->filter_area.w,
        task->buffer.pass_stride);

    return true;
}



bool OpenCLDeviceBase::denoising_get_feature_var_from_pass(
//{{ robobeg: 2018-05-30
                                            int frame,
//}} robobeg: 2018-05-30
                                            int mean_offset,
                                             int variance_offset,
                                             device_ptr mean_ptr,
                                             device_ptr variance_ptr,
                                             DenoisingTask *task)
{
	cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
	cl_mem variance_mem = CL_MEM_PTR(variance_ptr);

    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem tiles_mem = CL_MEM_PTR(task->tiles_mem.device_pointer+sizeof(TilesInfo)*frame);
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*iFinalTemporalRadius);

	cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_get_feature_var_from_pass"));

	kernel_set_args(ckFilterGetFeature, 0,
                    render_buffer_mem,
	                tiles_mem,
	                mean_offset,
	                variance_offset,
	                mean_mem,
	                variance_mem,
	                task->rect,
                    task->render_buffer_pass_stride);
	enqueue_kernel(ckFilterGetFeature,
	               task->rect.z-task->rect.x,
	               task->rect.w-task->rect.y);

	return true;
}


bool OpenCLDeviceBase::denoising_get_var_from_pass(
    //{{ robobeg: 2018-05-30
    int frame,
    //}} robobeg: 2018-05-30
    int variance_offset,
    device_ptr variance_ptr,
    DenoisingTask *task)
{
    cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);

    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem tiles_mem = CL_MEM_PTR(task->tiles_mem.device_pointer+sizeof(TilesInfo)*frame);
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*iFinalTemporalRadius);

    cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_get_var_from_pass"));

    kernel_set_args(ckFilterGetFeature, 0,
        render_buffer_mem,
        tiles_mem,
        variance_offset,
        variance_mem,
        task->rect,
        task->render_buffer_pass_stride);
    enqueue_kernel(ckFilterGetFeature,
        task->rect.z-task->rect.x,
        task->rect.w-task->rect.y);

    return true;
}


bool OpenCLDeviceBase::denoising_get_color_feature_var_from_pass(
    //{{ robobeg: 2018-05-30
    int frame,
    //}} robobeg: 2018-05-30
    int mean_offset,
    int variance_offset,
    device_ptr mean_ptr,
    device_ptr variance_ptr,
    DenoisingTask *task)
{
    cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);

    int iFinalTemporalRadius = task->final_temporal_radius;
    cl_mem tiles_mem = CL_MEM_PTR(task->tiles_mem.device_pointer+sizeof(TilesInfo)*frame);
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer + sizeof(RenderBufferInfo)*iFinalTemporalRadius);

    cl_kernel ckFilterGetFeature = denoising_program(ustring("filter_get_color_feature_var_from_pass"));

    kernel_set_args(ckFilterGetFeature, 0,
        render_buffer_mem,
        tiles_mem,
        mean_offset,
        variance_offset,
        mean_mem,
        variance_mem,
        task->rect,
        task->buffer.pass_stride,
        task->render_buffer_pass_stride);
    enqueue_kernel(ckFilterGetFeature,
        task->rect.z-task->rect.x,
        task->rect.w-task->rect.y);

    return true;
}

#ifdef __DENOISING_ENHANCE_DOF__
bool OpenCLDeviceBase::denoising_blur_feature_var(
    device_ptr mean_ptr,
    device_ptr variance_ptr,
    device_ptr dof_ptr,
    device_ptr mean_blur_ptr,
    device_ptr variance_blur_ptr,
    float dof,
    DenoisingTask *task )
{
    cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
    cl_mem dof_mem = CL_MEM_PTR(dof_ptr);
    cl_mem mean_blur_mem = CL_MEM_PTR(mean_blur_ptr);
    cl_mem variance_blur_mem = CL_MEM_PTR(mean_blur_ptr);
    cl_mem filter_mem = CL_MEM_PTR(task->gaussian_filter.device_pointer);
    cl_mem mean_tmp_mem = CL_MEM_PTR(task->temporary_0_ptr);
    cl_mem variance_tmp_mem = CL_MEM_PTR(task->temporary_1_ptr);

    cl_kernel ckFilterBlurFeatureVarVertical = denoising_program(ustring("kernel_cuda_filter_blur_feature_var_vertical"));
    cl_kernel ckFilterBlurFeatureVarHorizontal = denoising_program(ustring("kernel_cuda_filter_blur_feature_var_horizontal"));

    kernel_set_args(ckFilterBlurFeatureVarVertical, 0,
        mean_mem,
        variance_mem,
        dof_mem,
        mean_tmp_mem,
        variance_tmp_mem,
        task->rect_local,
        task->buffer.stride,
        sigma_base,
        dof,
        filter_mem);
    kernel_set_args(ckFilterBlurFeatureVarHorizontal, 0,
        mean_tmp_mem,
        variance_tmp_mem,
        dof_mem,
        mean_blur_mem,
        variance_blur_mem,
        task->rect_local,
        task->buffer.stride,
        sigma_base,
        dof,
        filter_mem);
    enqueue_kernel(ckFilterBlurFeatureVarVertical,
        task->rect_local.z,
        task->rect_local.w);
    enqueue_kernel(ckFilterBlurFeatureVarHorizontal,
        task->rect_local.z,
        task->rect_local.w);

    return true;
}

bool OpenCLDeviceBase::denoising_blur_color_feature_var(
    device_ptr mean_ptr,
    device_ptr variance_ptr,
    device_ptr dof_ptr,
    device_ptr mean_blur_ptr,
    device_ptr variance_blur_ptr,
    float sigma_base,
    float dof,
    DenoisingTask *task )
{
    cl_mem mean_mem = CL_MEM_PTR(mean_ptr);
    cl_mem variance_mem = CL_MEM_PTR(variance_ptr);
    cl_mem dof_mem = CL_MEM_PTR(dof_ptr);
    cl_mem mean_blur_mem = CL_MEM_PTR(mean_blur_ptr);
    cl_mem variance_blur_mem = CL_MEM_PTR(mean_blur_ptr);
    cl_mem filter_mem = CL_MEM_PTR(task->gaussian_filter.device_pointer);
    cl_mem mean_tmp_mem = CL_MEM_PTR(task->temporary_0_ptr);
    cl_mem variance_tmp_mem = CL_MEM_PTR(task->temporary_3_ptr);

    cl_kernel ckFilterBlurColorFeatureVarVertical = denoising_program(ustring("kernel_cuda_filter_blur_color_feature_var_vertical"));
    cl_kernel ckFilterBlurColorFeatureVarHorizontal = denoising_program(ustring("kernel_cuda_filter_blur_color_feature_var_horizontal"));

    kernel_set_args(ckFilterBlurColorFeatureVarVertical, 0,
        mean_mem,
        variance_mem,
        dof_mem,
        mean_tmp_mem,
        variance_tmp_mem,
        task->rect_local,
        task->buffer.stride,
        task->buffer.pass_stride,
        sigma_base,
        dof,
        filter_mem);
    kernel_set_args(ckFilterBlurColorFeatureVarHorizontal, 0,
        mean_tmp_mem,
        variance_tmp_mem,
        dof_mem,
        mean_blur_mem,
        variance_blur_mem,
        task->rect_local,
        task->buffer.pass_stride,
        task->buffer.stride,
        sigma_base,
        dof,
        filter_mem);
    enqueue_kernel(ckFilterBlurColorFeatureVarVertical,
        task->rect_local.z,
        task->rect_local.w);
    enqueue_kernel(ckFilterBlurColorFeatureVarHorizontal,
        task->rect_local.z,
        task->rect_local.w);

    return true;
}
#endif __DENOISING_ENHANCE_DOF__


bool OpenCLDeviceBase::denoising_set_tiles(device_ptr *buffers,
                                           DenoisingTask *task)
{
	task->tiles_mem.copy_to_device();
//{{ robobeg: 2018-03-21
    task->render_buffer_mem.copy_to_device();
//}} robobeg: 2018-03-21

	cl_mem tiles_mem = CL_MEM_PTR(task->tiles_mem.device_pointer);
//{{ robobeg: 2018-03-21
    cl_mem render_buffer_mem = CL_MEM_PTR(task->render_buffer_mem.device_pointer);
//}} robobeg: 2018-03-21

	cl_kernel ckFilterSetTiles = denoising_program(ustring("filter_set_tiles"));

//{{ robobeg: 2018-03-21
	//kernel_set_args(ckFilterSetTiles, 0, tiles_mem);
    kernel_set_args(ckFilterSetTiles, 0, tiles_mem, render_buffer_mem);
//}} robobeg: 2018-03-21
	for(int i = 0; i < 9; i++) {
		cl_mem buffer_mem = CL_MEM_PTR(buffers[i]);
//{{ robobeg: 2018-03-21
		//kernel_set_args(ckFilterSetTiles, i+1, buffer_mem);
        kernel_set_args(ckFilterSetTiles, i + 2, buffer_mem);
//}} robobeg: 2018-03-21
	}

	enqueue_kernel(ckFilterSetTiles, 1, 1);

	return true;
}

bool OpenCLDeviceBase::denoising_finalize(DenoisingTask *task)
{
    return true;
}

//{{ robobeg: 2018-05-25
//void OpenCLDeviceBase::denoise(RenderTile &rtile, DenoisingTask& denoising, const DeviceTask &task)
void OpenCLDeviceBase::denoise(const DeviceTask& task, DenoisingTask& denoising, vector<RenderTile>& vecrtiles, RenderTile& rtile)
{
//	denoising.functions.set_tiles = function_bind(&OpenCLDeviceBase::denoising_set_tiles, this, _1, &denoising);
//	denoising.functions.construct_transform = function_bind(&OpenCLDeviceBase::denoising_construct_transform, this, &denoising);
////{{ robobeg: 2018-01-14
//	//denoising.functions.reconstruct = function_bind(&OpenCLDeviceBase::denoising_reconstruct, this, _1, _2, _3, &denoising);
//    denoising.functions.collaborative_regression = function_bind(&OpenCLDeviceBase::denoising_collaborative_regression, this, _1, _2, _3, _4, _5, &denoising);
//    //denoising.functions.reconstruct = function_bind(&OpenCLDeviceBase::denoising_reconstruct, this, _1, _2, _3, _4, &denoising);
////}} robobeg: 2018-01-14
////{{ robobeg: 2018-03-21  
//	denoising.functions.divide_a_b = function_bind(&OpenCLDeviceBase::denoising_divide_a_b, this, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, &denoising);
////}} robobeg: 2018-03-21    
//	denoising.functions.non_local_means = function_bind(&OpenCLDeviceBase::denoising_non_local_means, this, _1, _2, _3, _4, &denoising);
//    //denoising.functions.non_local_means_for_color = function_bind(&OpenCLDeviceBase::denoising_non_local_means_for_color, this, _1, _2, _3, _4, &denoising);
//	denoising.functions.combine_halves = function_bind(&OpenCLDeviceBase::denoising_combine_halves, this, _1, _2, _3, _4, _5, _6, &denoising);
//    denoising.functions.set_feature = function_bind(&OpenCLDeviceBase::denoising_set_feature, this, _1, _2, &denoising);
//    denoising.functions.set_color_feature = function_bind(&OpenCLDeviceBase::denoising_set_color_feature, this, _1, _2, _3, &denoising);
//    denoising.functions.get_feature_var_from_pass = function_bind(&OpenCLDeviceBase::denoising_get_feature_var_from_pass, this, _1, _2, _3, _4, &denoising);
//    denoising.functions.copy_feature = function_bind(&OpenCLDeviceBase::denoising_copy_feature, this, _1, _2, &denoising);
//    denoising.functions.average_feature = function_bind(&OpenCLDeviceBase::denoising_average_feature, this, _1, _2, _3, _4, &denoising);
//    denoising.functions.average_color_feature = function_bind(&OpenCLDeviceBase::denoising_average_color_feature, this, _1, _2, _3, _4, &denoising);
//    //#ifdef __DENOISING_ENHANCE__
//    //    denoising.functions.calc_min_max = function_bind(&OpenCLDeviceBase::denoising_calc_min_max, this, _1, _2, _3, _4, &denoising);
//    //#endif  __DENOISING_ENHANCE__
//    //{{ robobeg: 2018-01-015
//    //denoising.functions.detect_outliers = function_bind(&OpenCLDeviceBase::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
//    //denoising.functions.detect_outliers = function_bind(&OpenCLDeviceBase::denoising_detect_outliers, this, _1, _2, _3, _4, &denoising);
//    //}} robobeg: 2018-01-015
//
//    denoising.functions.finalize = function_bind(&OpenCLDeviceBase::denoising_finalize, this, &denoising);

    rtile.sample = rtile.start_sample + rtile.num_samples;

    denoising.filter_area = make_int4(rtile.x, rtile.y, rtile.w, rtile.h);
    //{{ robobeg: 2018-03-21
    //denoising.render_buffer.samples = rtile.sample;
    //}} robobeg: 2018-03-21
#ifdef __DENOISING_ENHANCE_DOF__
	denoising.m_bProcessDOF = kernel_utils_is_use_denoising_dof(&m_data.cam);
#endif __DENOISING_ENHANCE_DOF__

    //RenderTile rtiles[9];
    //rtiles[4] = rtile;
    //{{ robobeg: 2018-03-21
    task.map_neighbor_tiles(vecrtiles, &rtile, this);

    //denoising.tiles_from_rendertiles(rtiles);
    //denoising.init_from_devicetask(task);
    denoising.init_from_devicetask(vecrtiles);
    denoising.run_denoising();
    //task.unmap_neighbor_tiles(rtiles, this);

    int icframe = task.denoising_temporal_radius;
    int icfinal_temporal = task.denoising_final_temporal_radius;
    for (int i = icframe - icfinal_temporal; i <= icframe + icfinal_temporal; i++)
    {
        int icindex = i * 9 + 4;
        if (icindex >= 0 && icindex < vecrtiles.size() && vecrtiles[icindex].buffers != nullptr)
        {
            device_memory tmp(vecrtiles[icindex].buffers->buffer);
            tmp.device = this;
            tmp.device_pointer = vecrtiles[icindex].buffer;
            vecrtiles[icindex].buffers->mark_device_data_modified();
            tmp.device_copy_from(0, vecrtiles[icindex].buffers->get_width() * vecrtiles[icindex].buffers->get_passes_stride(), vecrtiles[icindex].buffers->get_height(), sizeof(float));
            tmp.device = nullptr;
            tmp.device_pointer = 0;
            /* Copy denoised tile to the host. */
            vecrtiles[icindex].buffers->set_host_data_updated();
        }
    }

//}} robobeg: 2018-03-21
}
//}} robobeg: 2018-05-25

void OpenCLDeviceBase::shader(DeviceTask& task)
{
	/* cast arguments to cl types */
	cl_mem d_data = CL_MEM_PTR(const_mem_map["__data"]->device_pointer);
	cl_mem d_input = CL_MEM_PTR(task.shader_input);
	cl_mem d_output = CL_MEM_PTR(task.shader_output);
	cl_int d_shader_eval_type = task.shader_eval_type;
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//cl_int d_shader_filter = task.shader_filter;
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	cl_int d_shader_x = task.shader_x;
	cl_int d_shader_w = task.shader_w;
	cl_int d_offset = task.offset;

	cl_kernel kernel;

//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//if(task.shader_eval_type >= SHADER_EVAL_BAKE)
	//	kernel = base_program(ustring("bake"));
	//else
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	if(task.shader_eval_type == SHADER_EVAL_DISPLACE) {
		kernel = base_program(ustring("displace"));
	}
	else {
		kernel = base_program(ustring("background"));
	}

	cl_uint start_arg_index =
		kernel_set_args(kernel,
		                0,
		                d_data,
		                d_input,
		                d_output);

	set_kernel_arg_buffers(kernel, &start_arg_index);

	start_arg_index += kernel_set_args(kernel,
	                                   start_arg_index,
	                                   d_shader_eval_type);
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//if(task.shader_eval_type >= SHADER_EVAL_BAKE) 
 //   {
	//	start_arg_index += kernel_set_args(kernel,
	//	                                   start_arg_index,
	//	                                   d_shader_filter);
	//}
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	start_arg_index += kernel_set_args(kernel,
	                                   start_arg_index,
	                                   d_shader_x,
	                                   d_shader_w,
	                                   d_offset);

	for(int sample = 0; sample < task.num_samples; sample++) {

		if(task.get_cancel())
			break;

		kernel_set_args(kernel, start_arg_index, sample);

		enqueue_kernel(kernel, task.shader_w, 1);

		clFinish(cqCommandQueue);

		task.update_progress(NULL);
	}
}

string OpenCLDeviceBase::kernel_build_options(const string *debug_src)
{
	string build_options = "-cl-no-signed-zeros -cl-mad-enable ";

	if(platform_name == "NVIDIA CUDA") {
		build_options += "-D__KERNEL_OPENCL_NVIDIA__ "
		                 "-cl-nv-maxrregcount=32 "
		                 "-cl-nv-verbose ";

		uint compute_capability_major, compute_capability_minor;
		clGetDeviceInfo(cdDevice, CL_DEVICE_COMPUTE_CAPABILITY_MAJOR_NV,
		                sizeof(cl_uint), &compute_capability_major, NULL);
		clGetDeviceInfo(cdDevice, CL_DEVICE_COMPUTE_CAPABILITY_MINOR_NV,
		                sizeof(cl_uint), &compute_capability_minor, NULL);

		build_options += string_printf("-D__COMPUTE_CAPABILITY__=%u ",
		                               compute_capability_major * 100 +
		                               compute_capability_minor * 10);
	}

	else if(platform_name == "Apple")
		build_options += "-D__KERNEL_OPENCL_APPLE__ ";

	else if(platform_name == "AMD Accelerated Parallel Processing")
		build_options += "-D__KERNEL_OPENCL_AMD__ ";

	else if(platform_name == "Intel(R) OpenCL") {
		build_options += "-D__KERNEL_OPENCL_INTEL_CPU__ ";

		/* Options for gdb source level kernel debugging.
		 * this segfaults on linux currently.
		 */
		if(OpenCLInfo::use_debug() && debug_src)
			build_options += "-g -s \"" + *debug_src + "\" ";
	}

	if(OpenCLInfo::use_debug())
		build_options += "-D__KERNEL_OPENCL_DEBUG__ ";

#ifdef WITH_CYCLES_DEBUG
	build_options += "-D__KERNEL_DEBUG__ ";
#endif

	return build_options;
}

/* TODO(sergey): In the future we can use variadic templates, once
 * C++0x is allowed. Should allow to clean this up a bit.
 */
int OpenCLDeviceBase::kernel_set_args(cl_kernel kernel,
                    int start_argument_index,
                    const ArgumentWrapper& arg1,
                    const ArgumentWrapper& arg2,
                    const ArgumentWrapper& arg3,
                    const ArgumentWrapper& arg4,
                    const ArgumentWrapper& arg5,
                    const ArgumentWrapper& arg6,
                    const ArgumentWrapper& arg7,
                    const ArgumentWrapper& arg8,
                    const ArgumentWrapper& arg9,
                    const ArgumentWrapper& arg10,
                    const ArgumentWrapper& arg11,
                    const ArgumentWrapper& arg12,
                    const ArgumentWrapper& arg13,
                    const ArgumentWrapper& arg14,
                    const ArgumentWrapper& arg15,
                    const ArgumentWrapper& arg16,
                    const ArgumentWrapper& arg17,
                    const ArgumentWrapper& arg18,
                    const ArgumentWrapper& arg19,
                    const ArgumentWrapper& arg20,
                    const ArgumentWrapper& arg21,
                    const ArgumentWrapper& arg22,
                    const ArgumentWrapper& arg23,
                    const ArgumentWrapper& arg24,
                    const ArgumentWrapper& arg25,
                    const ArgumentWrapper& arg26,
                    const ArgumentWrapper& arg27,
                    const ArgumentWrapper& arg28,
                    const ArgumentWrapper& arg29,
                    const ArgumentWrapper& arg30,
                    const ArgumentWrapper& arg31,
                    const ArgumentWrapper& arg32,
                    const ArgumentWrapper& arg33)
{
	int current_arg_index = 0;
#define FAKE_VARARG_HANDLE_ARG(arg) \
	do { \
		if(arg.pointer != NULL) { \
			opencl_assert(clSetKernelArg( \
				kernel, \
				start_argument_index + current_arg_index, \
				arg.size, arg.pointer)); \
			++current_arg_index; \
		} \
		else { \
			return current_arg_index; \
		} \
	} while(false)
	FAKE_VARARG_HANDLE_ARG(arg1);
	FAKE_VARARG_HANDLE_ARG(arg2);
	FAKE_VARARG_HANDLE_ARG(arg3);
	FAKE_VARARG_HANDLE_ARG(arg4);
	FAKE_VARARG_HANDLE_ARG(arg5);
	FAKE_VARARG_HANDLE_ARG(arg6);
	FAKE_VARARG_HANDLE_ARG(arg7);
	FAKE_VARARG_HANDLE_ARG(arg8);
	FAKE_VARARG_HANDLE_ARG(arg9);
	FAKE_VARARG_HANDLE_ARG(arg10);
	FAKE_VARARG_HANDLE_ARG(arg11);
	FAKE_VARARG_HANDLE_ARG(arg12);
	FAKE_VARARG_HANDLE_ARG(arg13);
	FAKE_VARARG_HANDLE_ARG(arg14);
	FAKE_VARARG_HANDLE_ARG(arg15);
	FAKE_VARARG_HANDLE_ARG(arg16);
	FAKE_VARARG_HANDLE_ARG(arg17);
	FAKE_VARARG_HANDLE_ARG(arg18);
	FAKE_VARARG_HANDLE_ARG(arg19);
	FAKE_VARARG_HANDLE_ARG(arg20);
	FAKE_VARARG_HANDLE_ARG(arg21);
	FAKE_VARARG_HANDLE_ARG(arg22);
	FAKE_VARARG_HANDLE_ARG(arg23);
	FAKE_VARARG_HANDLE_ARG(arg24);
	FAKE_VARARG_HANDLE_ARG(arg25);
	FAKE_VARARG_HANDLE_ARG(arg26);
	FAKE_VARARG_HANDLE_ARG(arg27);
	FAKE_VARARG_HANDLE_ARG(arg28);
	FAKE_VARARG_HANDLE_ARG(arg29);
	FAKE_VARARG_HANDLE_ARG(arg30);
	FAKE_VARARG_HANDLE_ARG(arg31);
	FAKE_VARARG_HANDLE_ARG(arg32);
	FAKE_VARARG_HANDLE_ARG(arg33);
#undef FAKE_VARARG_HANDLE_ARG
	return current_arg_index;
}

void OpenCLDeviceBase::release_kernel_safe(cl_kernel kernel)
{
	if(kernel) {
		clReleaseKernel(kernel);
	}
}

void OpenCLDeviceBase::release_mem_object_safe(cl_mem mem)
{
	if(mem != NULL) {
		clReleaseMemObject(mem);
	}
}

void OpenCLDeviceBase::release_program_safe(cl_program program)
{
	if(program) {
		clReleaseProgram(program);
	}
}

/* ** Those guys are for workign around some compiler-specific bugs ** */

cl_program OpenCLDeviceBase::load_cached_kernel(
        ustring key,
        thread_scoped_lock& cache_locker)
{
	return OpenCLCache::get_program(cpPlatform,
	                                cdDevice,
	                                key,
	                                cache_locker);
}

void OpenCLDeviceBase::store_cached_kernel(
        cl_program program,
        ustring key,
        thread_scoped_lock& cache_locker)
{
	OpenCLCache::store_program(cpPlatform,
	                           cdDevice,
	                           program,
	                           key,
	                           cache_locker);
}

string OpenCLDeviceBase::build_options_for_base_program(
        const DeviceRequestedFeatures& requested_features)
{
	/* TODO(sergey): By default we compile all features, meaning
	 * mega kernel is not getting feature-based optimizations.
	 *
	 * Ideally we need always compile kernel with as less features
	 * enabled as possible to keep performance at it's max.
	 */

	/* For now disable baking when not in use as this has major
	 * impact on kernel build times.
	 */
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//if(!requested_features.use_baking) {
	//	return "-D__NO_BAKING__";
	//}
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION

	return "";
}

CCL_NAMESPACE_END

#endif
