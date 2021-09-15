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

#ifndef __LIGHT_H__
#define __LIGHT_H__

#include "kernel/kernel_types.h"

#include "graph/node.h"

#include "util/util_types.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class Device;
class DeviceScene;
class Object;
class Progress;
class Scene;
class Shader;

class Light : public Node {
public:
	NODE_DECLARE;

	Light();

	LightType type;

//{{ robobeg : 2017-11-15
	//float3 co;
	//float3 dir;
 //   float3 axisu;
 //   float3 axisv;
//}} robobeg : 2017-11-15

	float size;
//{{ robobeg: 2018-08-05
	//float sizeu;
    //float sizev;
    bool  use_size_y;
	float size_y;
//}} robobeg: 2018-08-05
//{{ robobeg: 2018-08-12
    bool  use_visual_size;
    float visual_size;
    Object* dummy;
//}} robobeg: 2018-08-12

	Transform tfm;

	int map_resolution;

	float spot_angle;
	float spot_smooth;

	bool cast_shadow;
	bool use_mis;
//{{ robobeg: 2018-05-10
	//bool use_diffuse;
	//bool use_glossy;
	//bool use_transmission;
	//bool use_scatter;
    uint visibility;
    bool visible;
//}} robobeg: 2018-05-10
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    float material_scale;
    bool overlap_tolerant;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

	bool is_portal;
	bool is_enabled;

	Shader *shader;
	int samples;
	int max_bounces;
	uint random_id;

//{{ robobeg: 2018-05-09
    static const ustring    s_color;
    static const ustring    s_falloff_angle;
    static const ustring    s_falloff_exponent;
    static const ustring    s_size;
    static const ustring    s_visual_size;
    static const ustring    s_intensity;
    static const ustring    s_init_from;
    static const ustring    s_projection;
    static const ustring    s_lighting_effect;

    static const ustring    s_cast_shadow;
    static const ustring    s_use_mis;
    static const ustring    s_max_bounces;
    static const ustring    s_samples;

    static const ustring    s_subtype;
    static const ustring    s_size_y;
//}} robobeg: 2018-05-09


	void tag_update(Scene *scene);

	/* Check whether the light has contribution the the scene. */
	bool has_contribution(Scene *scene);

//{{ robobeg: 2018-05-09
    virtual void evaluate(float, const AniEntity*, Scene*);
    uint        get_visibility() const { return (visible) ? visibility : 0; }
    void        update_shader_after_tfm(Scene*);
//}} robobeg: 2018-05-09
};

class LightManager {
public:
	bool use_light_visibility;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    int  mesh_light_sampling_weight;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
	bool need_update;

	LightManager();
	~LightManager();

//{{ robobeg: 2018-05-15
    void update_background_light(Scene *scene);
//}} robobeg: 2018-05-15

	void device_update(Device *device,
	                   DeviceScene *dscene,
	                   Scene *scene,
	                   Progress& progress);
	void device_free(Device *device, DeviceScene *dscene);

	void tag_update(Scene *scene);

	/* Check whether there is a background light. */
//{{ robobeg: 2018-05-15
	//bool has_background_light(Scene *scene);
//}} robobeg: 2018-05-15

//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    bool modified(const LightManager&);
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

protected:
	/* Optimization: disable light which is either unsupported or
	 * which doesn't contribute to the scene or which is only used for MIS
	 * and scene doesn't need MIS.
	 */
	void disable_ineffective_light(Device *device, Scene *scene);

	void device_update_points(Device *device,
	                          DeviceScene *dscene,
	                          Scene *scene);
	void device_update_distribution(Device *device,
	                                DeviceScene *dscene,
	                                Scene *scene,
	                                Progress& progress);
	void device_update_background(Device *device,
	                              DeviceScene *dscene,
	                              Scene *scene,
	                              Progress& progress);

	/* Check whether light manager can use the object as a light-emissive. */
	bool object_usable_as_light(Object *object);
};

CCL_NAMESPACE_END

#endif /* __LIGHT_H__ */

