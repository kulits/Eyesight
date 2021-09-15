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

//{{ robobeg: 2018-05-09
#include "render/animation.h"
#include "render/anientity.h"
//}} robobeg: 2018-05-09
#include "render/background.h"
#include "device/device.h"
#include "render/integrator.h"
#include "render/film.h"
//{{ robobeg: 2018-05-10
#include "render/graph.h"
#include "render/nodes.h"
//}} robobeg: 2018-05-10
#include "render/light.h"
#include "render/mesh.h"
#include "render/object.h"
#include "render/scene.h"
#include "render/shader.h"

#include "util/util_foreach.h"
#include "util/util_progress.h"
#include "util/util_logging.h"
//{{ robobeg: 2018-05-16
#include "util/util_hash.h"
//}} robobeg: 2018-05-16

CCL_NAMESPACE_BEGIN


//{{ robobeg: 2018-05-09
/*static*/ const ustring    Light::s_color("color");
/*static*/ const ustring    Light::s_falloff_angle("falloff_angle");
/*static*/ const ustring    Light::s_falloff_exponent("falloff_exponent");
/*static*/ const ustring    Light::s_size("size");
/*static*/ const ustring    Light::s_visual_size("visual_size");
/*static*/ const ustring    Light::s_intensity("intensity");
/*static*/ const ustring    Light::s_init_from("init_from");
/*static*/ const ustring    Light::s_projection("projection");
/*static*/ const ustring    Light::s_lighting_effect("lighting_effect");

/*static*/ const ustring    Light::s_cast_shadow("cast_shadow");
/*static*/ const ustring    Light::s_use_mis("use_mis");
/*static*/ const ustring    Light::s_max_bounces("max_bounces");
/*static*/ const ustring    Light::s_samples("samples");

/*static*/ const ustring    Light::s_subtype("subtype");
/*static*/ const ustring    Light::s_size_y("size_y");
//}} robobeg: 2018-05-09


static void shade_background_pixels(Device *device, DeviceScene *dscene, int res, vector<float3>& pixels, Progress& progress)
{
	/* create input */
	int width = res;
	int height = res;

	device_vector<uint4> d_input(device, "background_input", MEM_READ_ONLY);
	device_vector<float4> d_output(device, "background_output", MEM_READ_WRITE);

	uint4 *d_input_data = d_input.alloc(width*height);

	for(int y = 0; y < height; y++) {
		for(int x = 0; x < width; x++) {
			float u = (x + 0.5f)/width;
			float v = (y + 0.5f)/height;

			uint4 in = make_uint4(__float_as_int(u), __float_as_int(v), 0, 0);
			d_input_data[x + y*width] = in;
		}
	}

	/* compute on device */
	d_output.alloc(width*height);
	d_output.zero_to_device();
	d_input.copy_to_device();

	device->const_copy_to("__data", &dscene->data, sizeof(dscene->data));

	DeviceTask main_task(DeviceTask::SHADER);
	main_task.shader_input = d_input.device_pointer;
	main_task.shader_output = d_output.device_pointer;
	main_task.shader_eval_type = SHADER_EVAL_BACKGROUND;
	main_task.shader_x = 0;
	main_task.shader_w = width*height;
	main_task.num_samples = 1;
	main_task.get_cancel = function_bind(&Progress::get_cancel, &progress);

	/* disabled splitting for now, there's an issue with multi-GPU mem_copy_from */
	list<DeviceTask> split_tasks;
	main_task.split(split_tasks, 1, 128*128);

	foreach(DeviceTask& task, split_tasks) {
		device->task_add(task);
//{{ robobeg : 2017-10-23
        //device->task_wait();
        device->task_wait(false);
//}} robobeg : 2017-10-23
		d_output.copy_from_device(task.shader_x, 1, task.shader_w);
	}

	d_input.free();

	float4 *d_output_data = d_output.data();

	pixels.resize(width*height);

	for(int y = 0; y < height; y++) {
		for(int x = 0; x < width; x++) {
			pixels[y*width + x].x = d_output_data[y*width + x].x;
			pixels[y*width + x].y = d_output_data[y*width + x].y;
			pixels[y*width + x].z = d_output_data[y*width + x].z;
		}
	}

	d_output.free();
}

/* Light */

NODE_DEFINE(Light)
{
	NodeType* type = NodeType::add("light", create);

	static NodeEnum type_enum;
	type_enum.insert("point", LIGHT_POINT);
	type_enum.insert("distant", LIGHT_DISTANT);
//{{ robobeg: 2018-05-15
	//type_enum.insert("background", LIGHT_BACKGROUND);
    type_enum.insert("ambient", LIGHT_AMBIENT);
//}} robobeg: 2018-05-15
	type_enum.insert("area", LIGHT_AREA);
	type_enum.insert("spot", LIGHT_SPOT);
	SOCKET_ENUM(type, "Type", type_enum, LIGHT_POINT);

//{{ robobeg : 2017-11-15
	//SOCKET_POINT(co, "Co", make_float3(0.0f, 0.0f, 0.0f));
	//SOCKET_VECTOR(dir, "Dir", make_float3(0.0f, 0.0f, 0.0f));
	//SOCKET_VECTOR(axisu, "AxisU", make_float3(0.0f, 0.0f, 0.0f));
	//SOCKET_VECTOR(axisv, "AxisV", make_float3(0.0f, 0.0f, 0.0f));
//}} robobeg : 2017-11-15

    SOCKET_FLOAT(size, "Size", 0.0f);
//{{ robobeg: 2018-08-05
    //SOCKET_FLOAT(sizeu, "SizeU", 1.0f);
    //SOCKET_FLOAT(sizev, "SizeV", 1.0f);
    SOCKET_BOOLEAN(use_size_y, "UseSizeY", false);
	SOCKET_FLOAT(size_y, "SizeY", 1.0f);
//}} robobeg: 2018-08-05
//{{ robobeg: 2018-08-12
    SOCKET_BOOLEAN(use_visual_size, "UseVisualSize", false);
    SOCKET_FLOAT(visual_size, "VisualSize", 0.0f);
//}} robobeg: 2018-08-12

	SOCKET_INT(map_resolution, "MapResolution", 512);

	SOCKET_FLOAT(spot_angle, "SpotAngle", M_PI_4_F);
	SOCKET_FLOAT(spot_smooth, "SpotSmooth", 0.0f);

	SOCKET_TRANSFORM(tfm, "Tfm", transform_identity());

	SOCKET_BOOLEAN(cast_shadow, "CastShadow", true);
//{{ robobeg : 2017-11-16
	//SOCKET_BOOLEAN(use_mis, "UseMIS", false);
    SOCKET_BOOLEAN(use_mis, "UseMIS", true);
//}} robobeg : 2017-11-16

//{{ robobeg: 2018-05-10
	//SOCKET_BOOLEAN(use_diffuse, "UseDiffuse", true);
	//SOCKET_BOOLEAN(use_glossy, "UseGlossy", true);
	//SOCKET_BOOLEAN(use_transmission, "UseTransmission", true);
	//SOCKET_BOOLEAN(use_scatter, "UseScatter", true);
    SOCKET_UINT(visibility, "Visibility", PATH_RAY_LIGHT_VISIBILITY);
    SOCKET_BOOLEAN(visible, "Visible", true);
//}} robobeg: 2018-05-10

	SOCKET_INT(samples, "Samples", 1);
	SOCKET_INT(max_bounces, "MaxBounces", 1024);
	SOCKET_UINT(random_id, "RandomID", 0);

	SOCKET_BOOLEAN(is_portal, "IsPortal", false);
//{{ robobeg : 2017-12-06
	//SOCKET_BOOLEAN(is_enabled, "IsEnabled", true);
	//SOCKET_NODE(shader, "Shader", &Shader::node_type);
//}} robobeg : 2017-12-06
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    SOCKET_FLOAT(material_scale, "MaterialScale", 1.0f);
    SOCKET_BOOLEAN(overlap_tolerant, "OverlapTolerant", false);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

	return type;
}

Light::Light()
: Node(node_type)
{
//{{ robobeg: 2017-12-06
    is_enabled = true;
	shader = nullptr;
//}} robobeg: 2017-12-06
//{{ robobeg: 2018-08-12
    dummy = nullptr;
//}} robobeg: 2018-08-12
}

void Light::tag_update(Scene *scene)
{
	scene->light_manager->need_update = true;
}

bool Light::has_contribution(Scene *scene)
{
    if (is_portal) {
        return false;
    }
//{{ robobeg: 2017-12-06
    if (type == LIGHT_AMBIENT)
    {
        return false;
    }
//}} robobeg: 2017-12-06
	if(type == LIGHT_BACKGROUND) {
		return true;
	}
	return (shader) ? shader->has_surface_emission : scene->default_light->has_surface_emission;
}

//{{ robobeg: 2018-05-09
/*virtual*/
void Light::evaluate(float t, const AniEntity* pAniEntity, Scene* pScene)
{
    if (pAniEntity == nullptr || pScene == nullptr)
        return;
    if (pAniEntity->m_pNode != this || pAniEntity->m_vecAniProperties.empty() == true)
        return;

    bool bModified = false;
    bool bShaderModified = false;
    float fEval = 0.f;
    float3 f3Eval = make_float3(0, 0, 0);
    ShaderNode* pShaderNode = nullptr;
    ShaderInput* pInputColor = nullptr;
    ShaderInput* pInputStrength = nullptr;
    ShaderInput* pInputLightingEffect = nullptr;
    if (shader && shader->graph)
    {
        if (ShaderInput* pInput = shader->graph->output()->input("Surface"))
        {
            if ( this->type != LIGHT_AMBIENT )
            {
                if ( pShaderNode = static_cast<EmissionNode*>(pInput->find_prev_node(EmissionNode::node_type)) )
                {
                    pInputColor = pShaderNode->input("Color");
                    pInputStrength = pShaderNode->input("Strength");
                }
            }
            else
            {
                if ( pShaderNode = static_cast<BackgroundNode*>(pInput->find_prev_node(BackgroundNode::node_type)) )
                {
                    pInputLightingEffect = pShaderNode->input("Strength");
                    ShaderInput* pInputMix = pShaderNode->input("Color");
                    if (pInputMix != nullptr && pInputMix->link != nullptr
                        && pInputMix->link->parent != nullptr && pInputMix->link->parent->type == MixNode::node_type)
                    {
                        MixNode* pMixNode = static_cast<MixNode*>(pInputMix->link->parent);
                        ShaderInput* pInput2 = pMixNode->input("Color2");
                        if (ShaderInput* pInput1 = pMixNode->input("Color1"))
                        {
                            if (pInput1->link == nullptr)
                            {
                                pInputColor = pInput1;
                                pInputStrength = pInput2;
                            }
                            else if (pInput1->link->parent != nullptr && pInput1->link->parent->type == MixNode::node_type)
                            {
                                MixNode* pMixNode2 = static_cast<MixNode*>(pInput1->link->parent);
                                pInputColor = pMixNode2->input("Color1");
                                pInputStrength = pMixNode2->input("Color2");
                            }
                        }
                    }
                }
            }
        }
    }

    foreach(const AniProperty& aniprop, pAniEntity->m_vecAniProperties)
    {
        if (aniprop.m_pAnimation == nullptr)
            continue;
        if (aniprop.m_ustrProperty == Light::s_color)
        {
            if (pInputColor == nullptr || pInputColor->link != nullptr)
                continue;
            if (aniprop.m_pAnimation->get_dimension() == 1 && aniprop.m_iIndex >= 0 && aniprop.m_iIndex < 3 )
            {
                aniprop.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniprop.m_fFactor;
                f3Eval = pInputColor->get_float3();
                f3Eval[aniprop.m_iIndex] = fEval;
            }
            else if (aniprop.m_pAnimation->get_dimension() == 1 && aniprop.m_iIndex == 3)
            {
                continue;
            }
            else if (aniprop.m_pAnimation->get_dimension() >= 3 && aniprop.m_iIndex == 0 )
            {
                aniprop.m_pAnimation->evaluate(t, &f3Eval.x, 3);
                f3Eval *= aniprop.m_fFactor;
            }
            else
            {
                assert(0);
                continue;
            }
            if (pInputColor->get_float3() != f3Eval)
            {
                pInputColor->set(f3Eval);
                bShaderModified = true;
            }
        }
        else
        {
            aniprop.m_pAnimation->evaluate(t, &fEval, 1);
            fEval *= aniprop.m_fFactor;

            if (aniprop.m_ustrProperty == Light::s_intensity)
            {
                if (pInputStrength == nullptr || pInputStrength->link != nullptr)
                    continue;
                if (this->type != LIGHT_AMBIENT)
                {
                    if (pInputStrength->get_float() != fEval)
                    {
                        pInputStrength->set(fEval);
                        bShaderModified = true;
                    }
                }
                else
                {
                    float3 vEval3 = make_float3(fEval, fEval, fEval);
                    if (pInputStrength->get_float3() != vEval3)
                    {
                        pInputStrength->set(vEval3);
                        bShaderModified = true;
                    }
                }
            }
            else if (aniprop.m_ustrProperty == Light::s_lighting_effect)
            {
                if (pInputLightingEffect == nullptr || pInputLightingEffect->link != nullptr)
                    continue;
                if (pInputLightingEffect->get_float() != fEval)
                {
                    pInputLightingEffect->set(fEval);
                    bShaderModified = true;
                }
            }
            else if (aniprop.m_ustrProperty == Light::s_size)
            {
                if (type == LIGHT_AMBIENT)
                    continue;
                fEval = max(0.f, fEval);
                if (this->size != fEval)
                {
                    this->size = fEval;
                    bModified = true;
                }
            }
//{{ robobeg: 2018-08-05
            else if (aniprop.m_ustrProperty == Light::s_size_y)
            {
                if ( ( type == LIGHT_AREA && use_size_y == true ) == false )
                    continue;
                fEval = max(0.f, fEval);
                if (this->size_y != fEval)
                {
                    this->size_y = fEval;
                    bModified = true;
                }
            }
//}} robobeg: 2018-08-05
//{{ robobeg: 2018-08-13
            else if (aniprop.m_ustrProperty == Light::s_visual_size)
            {
                if ((type == LIGHT_POINT || type == LIGHT_SPOT || type == LIGHT_AREA) == false)
                    continue;
                fEval = max(0.f, fEval);
                if (this->use_visual_size == false)
                {
                    this->use_visual_size = true;
                    bModified = true;
                }
                if (this->visual_size != fEval)
                {
                    this->visual_size = fEval;
                    bModified = true;
                }
            }
//}} robobeg: 2018-08-13
            else if (aniprop.m_ustrProperty == Light::s_falloff_angle)
            {
                if (type != LIGHT_SPOT)
                    continue;
                if (this->spot_angle != fEval)
                {
                    this->spot_angle = fEval;
                    bModified = true;
                }
            }
            else if (aniprop.m_ustrProperty == Light::s_falloff_exponent)
            {
                if (type != LIGHT_SPOT)
                    continue;
                if (this->spot_smooth != fEval)
                {
                    this->spot_smooth = fEval;
                    bModified = true;
                }
            }
        }
    }

    if (bModified == true)
    {
        tag_update(pScene);
    }
    if (shader != nullptr && bShaderModified == true)
    {
        shader->tag_update(pScene);
    }
}

void Light::update_shader_after_tfm(Scene* pScene)
{
    if (type != LIGHT_AMBIENT)
        return;
    if (shader != nullptr && shader->graph != nullptr)
    {
        ShaderGraph* pGraph = shader->graph;
        if (ShaderInput* pSurfaceInput = pGraph->output()->input("Surface"))
        {
            if (BackgroundNode* pBackground = static_cast<BackgroundNode*>(pSurfaceInput->find_prev_node(BackgroundNode::node_type)))
            {
                if (ShaderInput* pColorInput = pBackground->input("Color"))
                {
                    if (EnvironmentTextureNode* pEnvNode = static_cast<EnvironmentTextureNode*>(pColorInput->find_prev_node(EnvironmentTextureNode::node_type)))
                    {
                        float4 quat = transform_to_quat(tfm);  quat.x = -quat.x; quat.y = -quat.y; quat.z = -quat.z;
                        pEnvNode->tex_mapping.tfm = transform_from_quat(quat);
                        shader->tag_update(pScene);
                    }
                }
            }
        }
    }
}


//}} robobeg: 2018-05-09

/* Light Manager */

LightManager::LightManager()
{
	need_update = true;
	use_light_visibility = false;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    mesh_light_sampling_weight = 1;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
}

LightManager::~LightManager()
{
}

//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
bool LightManager::modified(const LightManager& light_manager)
{
    return mesh_light_sampling_weight != light_manager.mesh_light_sampling_weight;
}
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

//{{ robobeg: 2018-05-15
//bool LightManager::has_background_light(Scene *scene)
//{
//	foreach(Light *light, scene->lights) {
//		if(light->type == LIGHT_BACKGROUND) {
//			return true;
//		}
//	}
//	return false;
//}
//}} robobeg: 2018-05-15

void LightManager::disable_ineffective_light(Device *device, Scene *scene)
{
	/* Make all lights enabled by default, and perform some preliminary checks
	 * needed for finer-tuning of settings (for example, check whether we've
	 * got portals or not).
	 */
	bool has_portal = false, has_background = false;
	foreach(Light *light, scene->lights) {
//{{ robobeg: 2018-05-10
		//light->is_enabled = light->has_contribution(scene);
        light->is_enabled = ( light->get_visibility() != 0 ) && light->has_contribution(scene);
//}} robobeg: 2018-05-10
		has_portal |= light->is_portal;
//{{ robobeg: 2018-06-21
		//has_background |= light->type == LIGHT_BACKGROUND;
//}} robobeg: 2018-06-21
	}
//{{ robobeg: 2018-06-21
    if (scene->background_light != nullptr )
    {
        scene->background_light->is_enabled = (scene->background_light->get_visibility() != 0) && scene->background_light->has_contribution(scene);
        has_background = true;
    }
//}} robobeg: 2018-06-21


	if(has_background) {
		/* Ignore background light if:
		 * - If unsupported on a device
		 * - If we don't need it (no HDRs etc.)
		 */
//{{ robobeg: 20-18-05-15
		//Shader *shader = (scene->background->shader) ? scene->background->shader : scene->default_background;
        Shader *shader = scene->default_background;
//}} robobeg: 20-18-05-15
		bool disable_mis = !(has_portal || shader->has_surface_spatial_varying) ||
		                   !(device->info.advanced_shading);
		if(disable_mis) {
			VLOG(1) << "Background MIS has been disabled.\n";
//{{ robobeg: 2018-06-21
			//foreach(Light *light, scene->lights) {
			//	if(light->type == LIGHT_BACKGROUND) {
			//		light->is_enabled = false;
			//	}
			//}
            if (scene->background_light)
                scene->background_light->is_enabled = false;
//}} robobeg: 2018-06-21
		}
	}
}

bool LightManager::object_usable_as_light(Object *object) {
	Mesh *mesh = object->mesh;
	/* Skip objects with NaNs */
	if(!object->bounds.valid()) {
		return false;
	}
	/* Skip if we are not visible for BSDFs. */
	if(!(object->visibility & (PATH_RAY_DIFFUSE|PATH_RAY_GLOSSY|PATH_RAY_TRANSMIT))) {
		return false;
	}
	/* Skip if we have no emission shaders. */
	/* TODO(sergey): Ideally we want to avoid such duplicated loop, since it'll
	 * iterate all mesh shaders twice (when counting and when calculating
	 * triangle area.
	 */
	foreach(const Shader *shader, mesh->used_shaders) {
		if(shader->use_mis && shader->has_surface_emission) {
			return true;
		}
	}
	return false;
}

void LightManager::device_update_distribution(Device *, DeviceScene *dscene, Scene *scene, Progress& progress)
{
	progress.set_status("Updating Lights", "Computing distribution");

	/* count */
	size_t num_lights = 0;
	size_t num_portals = 0;
	size_t num_background_lights = 0;
	size_t num_triangles = 0;

	bool background_mis = false;

	foreach(Light *light, scene->lights) {
		if(light->is_enabled) {
			num_lights++;
		}
		if(light->is_portal) {
			num_portals++;
		}
	}
//{{ robobeg: 2018-06-21
    if (scene->background_light)
    {
        if(scene->background_light->is_enabled)
            num_lights++;
    }
//}} robobeg: 2018-06-21

	foreach(Object *object, scene->objects) {
		if(progress.get_cancel()) return;

		if(!object_usable_as_light(object)) {
			continue;
		}
		/* Count triangles. */
		Mesh *mesh = object->mesh;
		size_t mesh_num_triangles = mesh->num_triangles();
		for(size_t i = 0; i < mesh_num_triangles; i++) {
			int shader_index = mesh->shader[i];
			Shader *shader = (shader_index < mesh->used_shaders.size())
			                         ? mesh->used_shaders[shader_index]
			                         : scene->default_surface;

			if(shader->use_mis && shader->has_surface_emission) {
				num_triangles++;
			}
		}
	}

	size_t num_distribution = num_triangles + num_lights;
	VLOG(1) << "Total " << num_distribution << " of light distribution primitives.";

	/* emission area */
	KernelLightDistribution *distribution = dscene->light_distribution.alloc(num_distribution + 1);
	float totarea = 0.0f;

	/* triangles */
	size_t offset = 0;
	int j = 0;

	foreach(Object *object, scene->objects) {
		if(progress.get_cancel()) return;

		if(!object_usable_as_light(object)) {
			j++;
			continue;
		}
		/* Sum area. */
		Mesh *mesh = object->mesh;
		bool transform_applied = mesh->transform_applied;
		Transform tfm = object->tfm;
		int object_id = j;
		int shader_flag = 0;

		if(!(object->visibility & PATH_RAY_DIFFUSE)) {
			shader_flag |= SHADER_EXCLUDE_DIFFUSE;
			use_light_visibility = true;
		}
		if(!(object->visibility & PATH_RAY_GLOSSY)) {
			shader_flag |= SHADER_EXCLUDE_GLOSSY;
			use_light_visibility = true;
		}
		if(!(object->visibility & PATH_RAY_TRANSMIT)) {
			shader_flag |= SHADER_EXCLUDE_TRANSMIT;
			use_light_visibility = true;
		}
		if(!(object->visibility & PATH_RAY_VOLUME_SCATTER)) {
			shader_flag |= SHADER_EXCLUDE_SCATTER;
			use_light_visibility = true;
		}

		size_t mesh_num_triangles = mesh->num_triangles();
		for(size_t i = 0; i < mesh_num_triangles; i++) {
			int shader_index = mesh->shader[i];
			Shader *shader = (shader_index < mesh->used_shaders.size())
			                         ? mesh->used_shaders[shader_index]
			                         : scene->default_surface;

			if(shader->use_mis && shader->has_surface_emission) {
				distribution[offset].totarea = totarea;
				distribution[offset].prim = i + mesh->tri_offset;
				distribution[offset].mesh_light.shader_flag = shader_flag;
				distribution[offset].mesh_light.object_id = object_id;
				offset++;

				Mesh::Triangle t = mesh->get_triangle(i);
				if(!t.valid(&mesh->verts[0])) {
					continue;
				}
				float3 p1 = mesh->verts[t.v[0]];
				float3 p2 = mesh->verts[t.v[1]];
				float3 p3 = mesh->verts[t.v[2]];

				if(!transform_applied) {
					p1 = transform_point(&tfm, p1);
					p2 = transform_point(&tfm, p2);
					p3 = transform_point(&tfm, p3);
				}

				totarea += triangle_area(p1, p2, p3);
			}
		}

		j++;
	}

	float trianglearea = totarea;

	/* point lights */
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
	//float lightarea = (totarea > 0.0f) ? totarea / num_lights : 1.0f;
    float lightarea = 1.f;
    int effective_mesh_lights = 0;
    if (totarea > 0.f)
    {
        if (num_lights > 0 )
        {
            if (mesh_light_sampling_weight > 0)
                effective_mesh_lights = mesh_light_sampling_weight;
            else
                effective_mesh_lights = num_lights;
            lightarea = totarea / effective_mesh_lights;
        }
        else
        {
            lightarea = 0.f;
            effective_mesh_lights = 1;
        }
    }
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
	bool use_lamp_mis = false;

	int light_index = 0;
//{{ robobeg: 2018-06-21
	//foreach(Light *light, scene->lights) 
    for (size_t szIndex = 0; szIndex <= scene->lights.size(); szIndex++ )
//}} robobeg: 2018-06-21
    {
//{{ robobeg: 2018-06-21
        Light* light = (szIndex < scene->lights.size()) ? scene->lights[szIndex] : scene->background_light;
		//if(!light->is_enabled)
		//	continue;
        if (light == nullptr || !light->is_enabled)
            continue;
//}} robobeg: 2018-06-21

		distribution[offset].totarea = totarea;
		distribution[offset].prim = ~light_index;
		distribution[offset].lamp.pad = 1.0f;
//{{ robobeg: 2018-08-13
		//distribution[offset].lamp.size = light->size;
        distribution[offset].lamp.size = (light->type == LIGHT_AREA ) ? 1.f : light->size;
//}} robobeg: 2018-08-13
		totarea += lightarea;

//{{ robobeg: 2018-08-13
		//if(light->size > 0.0f && light->use_mis)
        if ((light->type == LIGHT_AREA || light->size > 0.0f) && light->use_mis)
//}} robobeg: 2018-08-13
			use_lamp_mis = true;
		if(light->type == LIGHT_BACKGROUND) {
			num_background_lights++;
			background_mis = light->use_mis;
		}

		light_index++;
		offset++;
	}

	/* normalize cumulative distribution functions */
	distribution[num_distribution].totarea = totarea;
	distribution[num_distribution].prim = 0.0f;
	distribution[num_distribution].lamp.pad = 0.0f;
	distribution[num_distribution].lamp.size = 0.0f;

	if(totarea > 0.0f) {
		for(size_t i = 0; i < num_distribution; i++)
			distribution[i].totarea /= totarea;
		distribution[num_distribution].totarea = 1.0f;
	}

	if(progress.get_cancel()) return;

	/* update device */
	KernelIntegrator *kintegrator = &dscene->data.integrator;
	KernelFilm *kfilm = &dscene->data.film;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
	//kintegrator->use_direct_light = (totarea > 0.0f);
	//if(kintegrator->use_direct_light) 
    if (num_lights + effective_mesh_lights > 0 )
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    {
		/* number of emissives */
		kintegrator->num_distribution = num_distribution;

		/* precompute pdfs */
		kintegrator->pdf_triangles = 0.0f;
		kintegrator->pdf_lights = 0.0f;

		/* sample one, with 0.5 probability of light or triangle */
		kintegrator->num_all_lights = num_lights;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
        kintegrator->num_effective_mesh_lights = effective_mesh_lights;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

		if(trianglearea > 0.0f) {
			kintegrator->pdf_triangles = 1.0f/trianglearea;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
			//if(num_lights)
			//	kintegrator->pdf_triangles *= 0.5f;
            kintegrator->pdf_triangles *= float(effective_mesh_lights) / float(effective_mesh_lights + num_lights);
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
		}

		if(num_lights) {
			kintegrator->pdf_lights = 1.0f/num_lights;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
			//if(trianglearea > 0.0f)
			//	kintegrator->pdf_lights *= 0.5f;
            kintegrator->pdf_lights *= float(num_lights) / float(effective_mesh_lights + num_lights);
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
		}

		kintegrator->use_lamp_mis = use_lamp_mis;

		/* bit of an ugly hack to compensate for emitting triangles influencing
		 * amount of samples we get for this pass */
		kfilm->pass_shadow_scale = 1.0f;

		if(kintegrator->pdf_triangles != 0.0f)
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
			//kfilm->pass_shadow_scale *= 0.5f;
            kfilm->pass_shadow_scale *= float(effective_mesh_lights) / float(effective_mesh_lights + num_lights);
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

		if(num_background_lights < num_lights)
			kfilm->pass_shadow_scale *= (float)(num_lights - num_background_lights)/(float)num_lights;

		/* CDF */
		dscene->light_distribution.copy_to_device();

		/* Portals */
		if(num_portals > 0) {
			kintegrator->portal_offset = light_index;
			kintegrator->num_portals = num_portals;
			kintegrator->portal_pdf = background_mis? 0.5f: 1.0f;
		}
		else {
			kintegrator->num_portals = 0;
			kintegrator->portal_offset = 0;
			kintegrator->portal_pdf = 0.0f;
		}
	}
	else {
		dscene->light_distribution.free();

		kintegrator->num_distribution = 0;
		kintegrator->num_all_lights = 0;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
        kintegrator->num_effective_mesh_lights = 0;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
		kintegrator->pdf_triangles = 0.0f;
		kintegrator->pdf_lights = 0.0f;
		kintegrator->use_lamp_mis = false;
		kintegrator->num_portals = 0;
		kintegrator->portal_offset = 0;
		kintegrator->portal_pdf = 0.0f;

		kfilm->pass_shadow_scale = 1.0f;
	}
}

static void background_cdf(int start,
                           int end,
                           int res,
                           int cdf_count,
                           const vector<float3> *pixels,
                           float2 *cond_cdf
//{{ robobeg: 2018-05-06
                            , int color_weighting
//}} robobeg: 2018-05-06
                           )
{
	/* Conditional CDFs (rows, U direction). */
	for(int i = start; i < end; i++) {
		float sin_theta = sinf(M_PI_F * (i + 0.5f) / res);
		float3 env_color = (*pixels)[i * res];
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
		//float ave_luminance = average(env_color);
        float ave_luminance = linear_rgb_to_float(env_color, color_weighting);
//}} robobeg: 2018-03-07: SHADOW ENHANCE

		cond_cdf[i * cdf_count].x = ave_luminance * sin_theta;
		cond_cdf[i * cdf_count].y = 0.0f;

		for(int j = 1; j < res; j++) {
			env_color = (*pixels)[i * res + j];
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
			//ave_luminance = average(env_color);
            ave_luminance = linear_rgb_to_float(env_color, color_weighting);
//}} robobeg: 2018-03-07: SHADOW ENHANCE

			cond_cdf[i * cdf_count + j].x = ave_luminance * sin_theta;
			cond_cdf[i * cdf_count + j].y = cond_cdf[i * cdf_count + j - 1].y + cond_cdf[i * cdf_count + j - 1].x / res;
		}

		float cdf_total = cond_cdf[i * cdf_count + res - 1].y + cond_cdf[i * cdf_count + res - 1].x / res;
		float cdf_total_inv = 1.0f / cdf_total;

		/* stuff the total into the brightness value for the last entry, because
		 * we are going to normalize the CDFs to 0.0 to 1.0 afterwards */
		cond_cdf[i * cdf_count + res].x = cdf_total;

		if(cdf_total > 0.0f)
			for(int j = 1; j < res; j++)
				cond_cdf[i * cdf_count + j].y *= cdf_total_inv;

		cond_cdf[i * cdf_count + res].y = 1.0f;
	}
}

void LightManager::device_update_background(Device *device,
                                            DeviceScene *dscene,
                                            Scene *scene,
                                            Progress& progress)
{
	KernelIntegrator *kintegrator = &dscene->data.integrator;

//{{ robobeg: 2018-06-21
 //   Light *background_light = nullptr;

	///* find background light */
	//foreach(Light *light, scene->lights) {
	//	if(light->type == LIGHT_BACKGROUND) {
	//		background_light = light;
	//		break;
	//	}
	//}

    Light *background_light = scene->background_light;
//}} robobeg: 2018-06-21

	/* no background light found, signal renderer to skip sampling */
	if(!background_light || !background_light->is_enabled) {
		kintegrator->pdf_background_res = 0;
		return;
	}

	progress.set_status("Updating Lights", "Importance map");

//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    //assert(kintegrator->use_direct_light);
    assert(kintegrator->num_all_lights > 0);
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT


	/* get the resolution from the light's size (we stuff it in there) */
	int res = background_light->map_resolution;
	kintegrator->pdf_background_res = res;

	assert(res > 0);

	vector<float3> pixels;
	shade_background_pixels(device, dscene, res, pixels, progress);

	if(progress.get_cancel())
		return;

	/* build row distributions and column distribution for the infinite area environment light */
	int cdf_count = res + 1;
	float2 *marg_cdf = dscene->light_background_marginal_cdf.alloc(cdf_count);
	float2 *cond_cdf = dscene->light_background_conditional_cdf.alloc(cdf_count * cdf_count);

	double time_start = time_dt();
	if(res < 512) {
		/* Small enough resolution, faster to do single-threaded. */
//{{ robobeg: 2018-05-06
		//background_cdf(0, res, res, cdf_count, &pixels, cond_cdf);
        background_cdf(0, res, res, cdf_count, &pixels, cond_cdf, kintegrator->color_weighting);
//}} robobeg: 2018-05-06
	}
	else {
		/* Threaded evaluation for large resolution. */
		const int num_blocks = TaskScheduler::num_threads();
		const int chunk_size = res / num_blocks;
		int start_row = 0;
		TaskPool pool;
		for(int i = 0; i < num_blocks; ++i) {
			const int current_chunk_size =
			    (i != num_blocks - 1) ? chunk_size
			                          : (res - i * chunk_size);
			pool.push(function_bind(&background_cdf,
			                        start_row, start_row + current_chunk_size,
			                        res,
			                        cdf_count,
			                        &pixels,
			                        cond_cdf
//{{ robobeg: 2018-05-06                                 
                                    , kintegrator->color_weighting
//}} robobeg: 2018-05-06                                 
                                    ));
			start_row += current_chunk_size;
		}
//{{ robobeg : 2017-10-24
		//pool.wait_work();
        pool.wait(false, true);
//}} robobeg : 2017-10-24
	}

	/* marginal CDFs (column, V direction, sum of rows) */
	marg_cdf[0].x = cond_cdf[res].x;
	marg_cdf[0].y = 0.0f;

	for(int i = 1; i < res; i++) {
		marg_cdf[i].x = cond_cdf[i * cdf_count + res].x;
		marg_cdf[i].y = marg_cdf[i - 1].y + marg_cdf[i - 1].x / res;
	}

	float cdf_total = marg_cdf[res - 1].y + marg_cdf[res - 1].x / res;
	marg_cdf[res].x = cdf_total;

	if(cdf_total > 0.0f)
		for(int i = 1; i < res; i++)
			marg_cdf[i].y /= cdf_total;

	marg_cdf[res].y = 1.0f;

	VLOG(2) << "Background MIS build time " << time_dt() - time_start << "\n";

	/* update device */
	dscene->light_background_marginal_cdf.copy_to_device();
	dscene->light_background_conditional_cdf.copy_to_device();
}

void LightManager::device_update_points(Device *,
                                        DeviceScene *dscene,
                                        Scene *scene)
{
	int num_scene_lights = scene->lights.size();
//{{ robobeg: 2018-06-21
    if (scene->background_light != nullptr)
        num_scene_lights++;
//}} robobeg: 2018-06-21

	int num_lights = 0;
	foreach(Light *light, scene->lights) {
		if(light->is_enabled || light->is_portal) {
			num_lights++;
		}
	}
//{{ robobeg: 2018-06-21
    if (scene->background_light != nullptr && scene->background_light->is_enabled )
        num_lights++;
//}} robobeg: 2018-06-21

	KernelLight *klights = dscene->lights.alloc(num_lights);

	if(num_lights == 0) {
		VLOG(1) << "No effective light, ignoring points update.";
		return;
	}

	int light_index = 0;

//{{ robobeg: 2018-06-21
	//foreach(Light *light, scene->lights) 
    for (size_t szIndex = 0; szIndex <= scene->lights.size(); szIndex++)
//}} robobeg: 2018-06-21
    {
//{{ robobeg: 2018-06-21
		//if(!light->is_enabled) {
		//	continue;
		//}
        Light* light = (szIndex < scene->lights.size()) ? scene->lights[szIndex] : scene->background_light;
        if (light == nullptr || !light->is_enabled)
            continue;
//}} robobeg: 2018-06-21

//{{ robobeg: 2017 - 11 - 15
		//float3 co = light->co;
        float3 co = transform_get_column(&light->tfm, 3);
//}} robobeg: 2017 - 11 - 15
		Shader *shader = (light->shader) ? light->shader : scene->default_light;
		int shader_id = scene->shader_manager->get_shader_id(shader);
		int samples = light->samples;
		int max_bounces = light->max_bounces;
		float random = (float)light->random_id * (1.0f/(float)0xFFFFFFFF);
        int light_flag = 0;

        if (light->overlap_tolerant)
            light_flag |= LIGHT_FLAG_OVERLAP_TOLERANT;

		if(!light->cast_shadow)
			shader_id &= ~SHADER_CAST_SHADOW;

//{{ robobeg: 2018-05-10
        //if (!light->use_diffuse) {
        //    shader_id |= SHADER_EXCLUDE_DIFFUSE;
        //    use_light_visibility = true;
        //}
        //if (!light->use_glossy) {
        //    shader_id |= SHADER_EXCLUDE_GLOSSY;
        //    use_light_visibility = true;
        //}
        //if (!light->use_transmission) {
        //    shader_id |= SHADER_EXCLUDE_TRANSMIT;
        //    use_light_visibility = true;
        //}
        //if (!light->use_scatter) {
        //    shader_id |= SHADER_EXCLUDE_SCATTER;
        //    use_light_visibility = true;
        //}

        uint visibility = light->get_visibility();

        if (!(visibility & PATH_RAY_DIFFUSE)) {
            shader_id |= SHADER_EXCLUDE_DIFFUSE;
            use_light_visibility = true;
        }
        if (!(visibility & PATH_RAY_GLOSSY)) {
            shader_id |= SHADER_EXCLUDE_GLOSSY;
            use_light_visibility = true;
        }
        if (!(visibility & PATH_RAY_TRANSMIT)) {
            shader_id |= SHADER_EXCLUDE_TRANSMIT;
            use_light_visibility = true;
        }
        if (!(visibility & PATH_RAY_VOLUME_SCATTER)) {
            shader_id |= SHADER_EXCLUDE_SCATTER;
            use_light_visibility = true;
        }
//}} robobeg: 2018-05-10

		klights[light_index].type = light->type;
		klights[light_index].samples = samples;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        klights[light_index].material_scale = light->material_scale;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

		if(light->type == LIGHT_POINT) {
			shader_id &= ~SHADER_AREA_LIGHT;
			float radius = light->size;
			float invarea = (radius > 0.0f)? 1.0f/(M_PI_F*radius*radius): 1.0f;

			if(light->use_mis && radius > 0.0f)
				shader_id |= SHADER_USE_MIS;

			klights[light_index].co[0] = co.x;
			klights[light_index].co[1] = co.y;
			klights[light_index].co[2] = co.z;

			klights[light_index].spot.radius = radius;
			klights[light_index].spot.invarea = invarea;
		}
		else if(light->type == LIGHT_DISTANT) {
			shader_id &= ~SHADER_AREA_LIGHT;
			float radius = light->size;
			float angle = atanf(radius);
			float cosangle = cosf(angle);
			float area = M_PI_F*radius*radius;
			float invarea = (area > 0.0f)? 1.0f/area: 1.0f;
//{{ robobeg: 2017 - 11 - 15
			//float3 dir = light->dir;
            float3 dir = -transform_get_column(&light->tfm, 2);
//}} robobeg: 2017 - 11 - 15

			dir = safe_normalize(dir);

			if(light->use_mis && area > 0.0f)
				shader_id |= SHADER_USE_MIS;

			klights[light_index].co[0] = dir.x;
			klights[light_index].co[1] = dir.y;
			klights[light_index].co[2] = dir.z;

			klights[light_index].distant.invarea = invarea;
			klights[light_index].distant.radius = radius;
			klights[light_index].distant.cosangle = cosangle;
		}
		else if(light->type == LIGHT_BACKGROUND) 
        {
//{{ robobeg: 2018-05-15
			//uint visibility = scene->background->visibility;
//}} robobeg: 2018-05-15

			shader_id &= ~SHADER_AREA_LIGHT;
			shader_id |= SHADER_USE_MIS;

//{{ robobeg: 2018-05-15
			//if(!(visibility & PATH_RAY_DIFFUSE)) {
			//	shader_id |= SHADER_EXCLUDE_DIFFUSE;
			//	use_light_visibility = true;
			//}
			//if(!(visibility & PATH_RAY_GLOSSY)) {
			//	shader_id |= SHADER_EXCLUDE_GLOSSY;
			//	use_light_visibility = true;
			//}
			//if(!(visibility & PATH_RAY_TRANSMIT)) {
			//	shader_id |= SHADER_EXCLUDE_TRANSMIT;
			//	use_light_visibility = true;
			//}
			//if(!(visibility & PATH_RAY_VOLUME_SCATTER)) {
			//	shader_id |= SHADER_EXCLUDE_SCATTER;
			//	use_light_visibility = true;
			//}
//}} robobeg: 2018-05-15
		}
		else if(light->type == LIGHT_AREA) 
        {
//{{ robobeg: 2018-08-05
			//float3 axisu = light->axisu*(light->sizeu*light->size);
			//float3 axisv = light->axisv*(light->sizev*light->size);
            float3 axisu = transform_get_column(&light->tfm, 0)*(light->size);
            float3 axisv = transform_get_column(&light->tfm, 1)*((light->use_size_y) ? light->size_y : light->size);
//}} robobeg: 2018-08-05
			float area = len(axisu)*len(axisv);
			float invarea = (area > 0.0f)? 1.0f/area: 1.0f;
//{{ robobeg: 2017 - 11 - 15
            //float3 dir = light->dir;
            float3 dir = -transform_get_column(&light->tfm, 2);
//}} robobeg: 2017 - 11 - 15
			
			dir = safe_normalize(dir);

			if(light->use_mis && area > 0.0f)
				shader_id |= SHADER_USE_MIS;

			klights[light_index].co[0] = co.x;
			klights[light_index].co[1] = co.y;
			klights[light_index].co[2] = co.z;

			klights[light_index].area.axisu[0] = axisu.x;
			klights[light_index].area.axisu[1] = axisu.y;
			klights[light_index].area.axisu[2] = axisu.z;
			klights[light_index].area.axisv[0] = axisv.x;
			klights[light_index].area.axisv[1] = axisv.y;
			klights[light_index].area.axisv[2] = axisv.z;
			klights[light_index].area.invarea = invarea;
			klights[light_index].area.dir[0] = dir.x;
			klights[light_index].area.dir[1] = dir.y;
			klights[light_index].area.dir[2] = dir.z;
		}
		else if(light->type == LIGHT_SPOT) {
			shader_id &= ~SHADER_AREA_LIGHT;

			float radius = light->size;

			float invarea = (radius > 0.0f)? 1.0f/(M_PI_F*radius*radius): 1.0f;
			float spot_cos_angle = cosf(light->spot_angle*0.5f);
            float spot_sin_angle = sinf(light->spot_angle*0.5f);
			float spot_smooth = (1.0f - spot_cos_angle)*light->spot_smooth;
//{{ robobeg: 2017 - 11 - 15
            //float3 dir = light->dir;
            float3 dir = -normalize(transform_get_column(&light->tfm, 2));
//}} robobeg: 2017 - 11 - 15
			
			dir = safe_normalize(dir);

			if(light->use_mis && radius > 0.0f)
				shader_id |= SHADER_USE_MIS;

			klights[light_index].co[0] = co.x;
			klights[light_index].co[1] = co.y;
			klights[light_index].co[2] = co.z;

			klights[light_index].spot.radius = radius;
			klights[light_index].spot.invarea = invarea;
			klights[light_index].spot.spot_cos_angle = spot_cos_angle;
            klights[light_index].spot.spot_apex_offset = 
                (spot_sin_angle > 0.f) ? (radius / spot_sin_angle) : 0.f;
			klights[light_index].spot.spot_smooth = spot_smooth;
			klights[light_index].spot.dir[0] = dir.x;
			klights[light_index].spot.dir[1] = dir.y;
			klights[light_index].spot.dir[2] = dir.z;
		}

		klights[light_index].shader_id = shader_id;

		klights[light_index].max_bounces = max_bounces;
		klights[light_index].random = random;

		klights[light_index].tfm = light->tfm;
		klights[light_index].itfm = transform_inverse(light->tfm);
        klights[light_index].light_flag = light_flag;

		light_index++;
	}

	/* TODO(sergey): Consider moving portals update to their own function
	 * keeping this one more manageable.
	 */
	foreach(Light *light, scene->lights) {
		if(!light->is_portal)
			continue;
		assert(light->type == LIGHT_AREA);

//{{ robobeg: 2018-08-05
        //float3 co = light->co;
        //float3 dir = light->dir;
        //float3 axisu = light->axisu*(light->sizeu*light->size);
        //float3 axisv = light->axisv*(light->sizev*light->size);
        float3 co = transform_get_column(&light->tfm, 3);
        float3 dir = -transform_get_column(&light->tfm, 2);
        float3 axisu = transform_get_column(&light->tfm, 0)*(light->size);
        float3 axisv = transform_get_column(&light->tfm, 1)*((light->use_size_y) ? light->size_y : light->size);
//}} robobeg: 2018-08-05
		float area = len(axisu)*len(axisv);
		float invarea = (area > 0.0f) ? 1.0f / area : 1.0f;


		dir = safe_normalize(dir);

		klights[light_index].co[0] = co.x;
		klights[light_index].co[1] = co.y;
		klights[light_index].co[2] = co.z;

		klights[light_index].area.axisu[0] = axisu.x;
		klights[light_index].area.axisu[1] = axisu.y;
		klights[light_index].area.axisu[2] = axisu.z;
		klights[light_index].area.axisv[0] = axisv.x;
		klights[light_index].area.axisv[1] = axisv.y;
		klights[light_index].area.axisv[2] = axisv.z;
		klights[light_index].area.invarea = invarea;
		klights[light_index].area.dir[0] = dir.x;
		klights[light_index].area.dir[1] = dir.y;
		klights[light_index].area.dir[2] = dir.z;
		klights[light_index].tfm = light->tfm;
		klights[light_index].itfm = transform_inverse(light->tfm);

		light_index++;
	}

	VLOG(1) << "Number of lights sent to the device: " << light_index;

	VLOG(1) << "Number of lights without contribution: "
	        << num_scene_lights - light_index;

	dscene->lights.copy_to_device();
}

void LightManager::device_update(Device *device, DeviceScene *dscene, Scene *scene, Progress& progress)
{
	if(!need_update)
		return;

	VLOG(1) << "Total " << scene->lights.size() << " lights.";

	device_free(device, dscene);

	use_light_visibility = false;

	disable_ineffective_light(device, scene);

	device_update_points(device, dscene, scene);
	if(progress.get_cancel()) return;

	device_update_distribution(device, dscene, scene, progress);
	if(progress.get_cancel()) return;

	device_update_background(device, dscene, scene, progress);
	if(progress.get_cancel()) return;

	if(use_light_visibility != scene->film->use_light_visibility) {
		scene->film->use_light_visibility = use_light_visibility;
		scene->film->tag_update(scene);
	}

	need_update = false;
}

void LightManager::device_free(Device *, DeviceScene *dscene)
{
	dscene->light_distribution.free();
	dscene->lights.free();
	dscene->light_background_marginal_cdf.free();
	dscene->light_background_conditional_cdf.free();
}

void LightManager::tag_update(Scene * /*scene*/)
{
	need_update = true;
}

//{{ robobeg: 2018-05-15
void LightManager::update_background_light(Scene *scene)
{
    if (!need_update)
        return;

    int  iAmbient = 0;
    bool bMis = false;
    int iMaxBounces = 0;
    int iMapResolution = 0;
    int iSamples = 0;
    unsigned uTotalVisibility = 0;

    foreach(Light* light, scene->lights)
    {
        if (light->type != LIGHT_AMBIENT)
            continue;
        unsigned uVisibility = light->get_visibility();
        if (uVisibility != 0)
        {
            iAmbient++;
            bMis = bMis || light->use_mis;
            iMaxBounces = max(iMaxBounces, light->max_bounces);
            iMapResolution = max(iMapResolution, light->map_resolution);
            iSamples = max(iSamples, light->samples);
            uTotalVisibility |= uVisibility;
        }
    }
    
    if ( iAmbient == 0 )
    {
        if ( scene->background_light != nullptr )
        {
            Light* background = scene->background_light;
            scene->background_light = nullptr;
            delete background;
            tag_update(scene);
        }
        ShaderGraph* graph = new ShaderGraph;
        scene->default_background->set_graph(graph);
        scene->default_background->tag_update(scene);
        scene->background->tag_update(scene);
    }
    else
    {
        Shader* shader = scene->default_background;
        ShaderGraph* graph = new ShaderGraph;
        ShaderInput* input = nullptr;
        if ((input = graph->output()->input("Surface")) != nullptr)
        {
            ShaderOutput* pPrevOutput = nullptr;
            ShaderOutput* pCurOutput = nullptr;
            foreach(Light* light, scene->lights)
            {
                if (false == (light->type == LIGHT_AMBIENT && light->get_visibility() != 0))
                    continue;

                if (false == (light->shader != nullptr && light->shader->graph != nullptr))
                    continue;

                pCurOutput = light->shader->graph->append(graph, "Surface");
                if (pCurOutput == nullptr)
                    continue;
                if (pPrevOutput == nullptr)
                    pPrevOutput = pCurOutput;
                else
                {
                    AddClosureNode* pAdd = new AddClosureNode;
                    graph->add(pAdd);
                    graph->connect(pPrevOutput, pAdd->input("Shader1"));
                    graph->connect(pCurOutput, pAdd->input("Shader2"));
                    pPrevOutput = pAdd->output("Shader");
                }
            }
            if (pPrevOutput != nullptr)
            {
                ShaderOutput* pOutput = input->link;
                if (pOutput == nullptr)
                {
                    graph->connect(pPrevOutput, input);
                }
                else
                {
                    ShaderNode* pNode = pOutput->parent;
                    assert(pNode != nullptr);
                    pOutput->remove_link(input);
                    input->link = nullptr;
                    AddClosureNode* pAdd = new AddClosureNode;
                    graph->add(pAdd);
                    graph->connect(pOutput, pAdd->input("Shader1"));
                    graph->connect(pPrevOutput, pAdd->input("Shader2"));
                    graph->connect(pAdd->output("Shader"), input);
                }
            }
        }
        //}} robobeg : 2017-12-06
        shader->set_graph(graph);
        shader->tag_update(scene);

        if (bMis == true)
        {
            Light* background = scene->background_light;
            if (background == nullptr )
            {
                background = new Light;
                background->type = LIGHT_BACKGROUND;
                scene->background_light = background;
            }
            background->use_mis = true;
            background->max_bounces = iMaxBounces;
            background->map_resolution = iMapResolution;
            background->samples = iSamples;
            background->visible = true;
            background->visibility = uTotalVisibility;
            background->random_id = hash_int_2d(hash_string("$$BACKGROUND_LIGHT$$"), 0);
            background->shader = shader;
            background->tag_update(scene);
        }
        else
        {
            if (scene->background_light != nullptr)
            {
                Light* background_light = scene->background_light;
                scene->background_light = nullptr;
                delete background_light;
                tag_update(scene);
            }
        }
    }
}
//}} robobeg: 2018-05-15


CCL_NAMESPACE_END

