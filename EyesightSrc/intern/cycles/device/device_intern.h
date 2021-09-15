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

#ifndef __DEVICE_INTERN_H__
#define __DEVICE_INTERN_H__

CCL_NAMESPACE_BEGIN

class Device;

bool device_opencl_init(void);
bool device_cuda_init(void);
//{{ robobeg : 2017-10-17
//Device *device_cpu_create(DeviceInfo& info, Stats &stats, bool background);
//Device *device_opencl_create(DeviceInfo& info, Stats &stats, bool background);
//Device *device_cuda_create(DeviceInfo& info, Stats &stats, bool background);
//Device *device_network_create(DeviceInfo& info, Stats &stats, const char *address);
//Device *device_multi_create(DeviceInfo& info, Stats &stats, bool background);
Device *device_cpu_create(DeviceInfo& info, bool background);
Device *device_opencl_create(DeviceInfo& info, bool background);
//{{ robobeg: 2018-03-06
Device *device_cuda_create(DeviceInfo& info, bool background);
//}} robobeg: 2018-03-06
Device *device_network_create(DeviceInfo& info, const char *address);
Device *device_multi_create(DeviceInfo& info, bool background);
//}} robobeg : 2017-10-17

void device_cpu_info(vector<DeviceInfo>& devices);
void device_opencl_info(vector<DeviceInfo>& devices);
void device_cuda_info(vector<DeviceInfo>& devices);
void device_network_info(vector<DeviceInfo>& devices);

string device_cpu_capabilities(void);
string device_opencl_capabilities(void);
string device_cuda_capabilities(void);

CCL_NAMESPACE_END

#endif /* __DEVICE_INTERN_H__ */

