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

#include "device/device.h"
#include "render/background.h"
#include "render/integrator.h"
#include "render/film.h"
#include "render/light.h"
#include "render/scene.h"
#include "render/shader.h"
#include "render/sobol.h"

#include "util/util_foreach.h"
#include "util/util_hash.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(Integrator)
{
	NodeType *type = NodeType::add("integrator", create);

	SOCKET_INT(max_bounce, "MaxBounce", 7);
//{{ robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
    SOCKET_INT(normal_bounce, "NormalBounce", 7);
    SOCKET_INT(extra_bounce_overhead, "ExtraBounceOverhead", 0);
//}} robboeg: 2018-04-18: GLASS GLOSSY BOUNCE

	SOCKET_INT(max_diffuse_bounce, "MaxDiffuseBounce", 7);
	SOCKET_INT(max_glossy_bounce, "MaxGlossyBounce", 7);
//{{ robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
    SOCKET_INT(max_glassy_bounce, "MaxGlassyBounce", 7);
//}} robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
	SOCKET_INT(max_transmission_bounce, "MaxTransmissionBounce", 7);
	SOCKET_INT(max_volume_bounce, "MaxVolumeBounce", 7);

	SOCKET_INT(transparent_max_bounce, "TransparentMaxBounce", 7);

	SOCKET_INT(ao_bounces, "AOBounces", 0);

	SOCKET_INT(volume_max_steps, "VolumeMaxSteps", 1024);
	SOCKET_FLOAT(volume_step_size, "VolumeStepSize", 0.1f);

	SOCKET_BOOLEAN(caustics_reflective, "CausticsReflective", true);
	SOCKET_BOOLEAN(caustics_refractive, "CausticsRefractive", true);
	SOCKET_FLOAT(filter_glossy, "FilterGlossy", 0.0f);
	SOCKET_INT(seed, "Seed", 0);
	SOCKET_FLOAT(sample_clamp_direct, "SampleClampDirect", 0.0f);
	SOCKET_FLOAT(sample_clamp_indirect, "SampleClampIndirect", 0.0f);
	SOCKET_BOOLEAN(motion_blur, "MotionBlur", false);

	SOCKET_INT(aa_samples, "AASamples", 0);
	SOCKET_INT(diffuse_samples, "DiffuseSamples", 1);
	SOCKET_INT(glossy_samples, "GlossySamples", 1);
	SOCKET_INT(transmission_samples, "TransmissionSamples", 1);
	SOCKET_INT(ao_samples, "AOSamples", 1);
	SOCKET_INT(mesh_light_samples, "MeshLightSamples", 1);
	SOCKET_INT(subsurface_samples, "SubsurfaceSamples", 1);
	SOCKET_INT(volume_samples, "VolumeSamples", 1);
	SOCKET_INT(start_sample, "StartSample", 0);

	SOCKET_BOOLEAN(sample_all_lights_direct, "SampleAllLightsDirect", true);
	SOCKET_BOOLEAN(sample_all_lights_indirect, "SampleAllLightsIndirect", true);
    SOCKET_FLOAT(light_sampling_threshold, "LightSamplingThreshold", 0.05f);
//{{ robobeg: 2018-04-08
    SOCKET_FLOAT(mis_cutoff, "MISCutoff", 0.f);
//}} robobeg: 2018-04-08
//{{ robobeg: 2018-03-14, CAMERA_RAY_DENOISE
    //SOCKET_BOOLEAN(camera_ray_denoise, "CameraRayDenoise", true);
//}} robobeg: 2018-03-14, CAMERA_RAY_DENOISE
//{{ robobeg: 2018-04-14, MULTIPLE SUBSCATTERING
    SOCKET_INT(subsurface_hits, "SubsurfaceHits", BSSRDF_MAX_HITS);
    SOCKET_FLOAT(subsurface_cutoff, "SubsurfaceCutoff", 0.001f);
    SOCKET_FLOAT(subsurface_factor, "SubsurfaceFactor", 1.f);
    //SOCKET_BOOLEAN(subsurface_transmit, "SubsurfaceTransmit", true);
//}} robobeg: 2018-04-14, MULTIPLE SUBSCATTERING
	static NodeEnum method_enum;
	method_enum.insert("path", PATH);
	method_enum.insert("branched_path", BRANCHED_PATH);
	SOCKET_ENUM(method, "Method", method_enum, PATH);

//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
    SOCKET_FLOAT(diffuse_ao_factor, "DiffuseAOFactor", 1.f);
    SOCKET_FLOAT(glossy_ao_factor, "GlossyAOFactor", 1.f);
    SOCKET_FLOAT(transmission_ao_factor, "TransmissionAOFactor", 0.f);
    SOCKET_FLOAT(subsurface_ao_factor, "SubsurfaceAOFactor", 0.f);
//}} robobeg: 2018-04-19, REFLECT AO FACTOR

	static NodeEnum sampling_pattern_enum;
	sampling_pattern_enum.insert("sobol", SAMPLING_PATTERN_SOBOL);
//{{ robobeg: 2018-01-21
	//sampling_pattern_enum.insert("cmj", SAMPLING_PATTERN_CMJ);
    sampling_pattern_enum.insert("correlated_muti_jitter", SAMPLING_PATTERN_CMJ);
//}} robobeg: 2018-01-21
	SOCKET_ENUM(sampling_pattern, "SamplingPattern", sampling_pattern_enum, SAMPLING_PATTERN_SOBOL);


//{{ robobeg: 2018-04-19
    static NodeEnum color_weighting_enum;
    color_weighting_enum.insert("luminance", COLOR_WEIGHTING_LUMINANCE);
    color_weighting_enum.insert("max_channel", COLOR_WEIGHTING_MAX_CHANNEL);
    color_weighting_enum.insert("average", COLOR_WEIGHTING_AVERAGE);
    SOCKET_ENUM(color_weighting, "ColorWeighting", color_weighting_enum, COLOR_WEIGHTING_LUMINANCE);
//}} robobeg: 2018-04-19

#ifdef __NOISE_REDUCE_SAMPLING__
	SOCKET_FLOAT(noise_reduce_fraction, "NoiseReduceFraction", 0.05f);
#endif  __NOISE_REDUCE_SAMPLING__


////{{ robobeg: 2018-02-20
//    static NodeEnum mis_heuristic_type_enum;
//    mis_heuristic_type_enum.insert("power", MIS_HEURISTIC_POWER);
//    mis_heuristic_type_enum.insert("balance", MIS_HEURISTIC_BALANCE);
//    mis_heuristic_type_enum.insert("maximum", MIS_HEURISTIC_MAXIMUM);
//    SOCKET_ENUM(mis_heuristic_type, "MISHeuristicType", mis_heuristic_type_enum, MIS_HEURISTIC_POWER);
////}} robobeg: 2018-02-20

	return type;
}

Integrator::Integrator()
: Node(node_type)
{
//{{ robobeg: 2018-04-23
    clamp_ray_length = 0.f;
//}} robobeg: 2018-04-23
//{{ robobeg: 2018-04-19
    has_surface_random_walk_bssrdf = false;
    has_surface_non_random_walk_bssrdf = false;
    has_only_volume = false;
//}} robobeg: 2018-04-19
	need_update = true;
}

Integrator::~Integrator()
{
}

void Integrator::device_update(Device *device, DeviceScene *dscene, Scene *scene)
{
	if(!need_update)
		return;

	device_free(device, dscene);

	KernelIntegrator *kintegrator = &dscene->data.integrator;

	/* integrator parameters */
	kintegrator->max_bounce = max_bounce + 1;

	kintegrator->max_diffuse_bounce = max_diffuse_bounce + 1;
	kintegrator->max_glossy_bounce = max_glossy_bounce + 1;
//{{ robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
    kintegrator->max_glassy_bounce = (max_glassy_bounce > 0) ? max_glassy_bounce + 1 : 0;
//}} robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
	kintegrator->max_transmission_bounce = max_transmission_bounce + 1;
	kintegrator->max_volume_bounce = max_volume_bounce + 1;

//{{ robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
    kintegrator->normal_bounce = normal_bounce + 1;
    if ( extra_bounce_overhead <= 0 )
        kintegrator->extra_bounce_probability = 1.f;
    else
        kintegrator->extra_bounce_probability = (float)extra_bounce_overhead / (float)(extra_bounce_overhead + 1);
//}} robboeg: 2018-04-18: GLASS GLOSSY BOUNCE

	kintegrator->transparent_max_bounce = transparent_max_bounce + 1;

	if(ao_bounces == 0) {
		kintegrator->ao_bounces = INT_MAX;
	}
	else {
		kintegrator->ao_bounces = ao_bounces - 1;
	}

	/* Transparent Shadows
	 * We only need to enable transparent shadows, if we actually have 
	 * transparent shaders in the scene. Otherwise we can disable it
	 * to improve performance a bit. */
	kintegrator->transparent_shadows = false;
	foreach(Shader *shader, scene->shaders) {
		/* keep this in sync with SD_HAS_TRANSPARENT_SHADOW in shader.cpp */
		if((shader->has_surface_transparent && shader->use_transparent_shadow) || shader->has_volume) {
			kintegrator->transparent_shadows = true;
			break;
		}
	}

	kintegrator->volume_max_steps = volume_max_steps;
	kintegrator->volume_step_size = volume_step_size;

	kintegrator->caustics_reflective = caustics_reflective;
	kintegrator->caustics_refractive = caustics_refractive;
	kintegrator->filter_glossy = (filter_glossy == 0.0f)? FLT_MAX: 1.0f/filter_glossy;

	kintegrator->seed = hash_int(seed);

	kintegrator->use_ambient_occlusion =
		((Pass::contains(scene->film->passes, PASS_AO)) || dscene->data.background.ao_factor != 0.0f);
	
	kintegrator->sample_clamp_direct = (sample_clamp_direct == 0.0f)? FLT_MAX: sample_clamp_direct*3.0f;
	kintegrator->sample_clamp_indirect = (sample_clamp_indirect == 0.0f)? FLT_MAX: sample_clamp_indirect*3.0f;

	kintegrator->branched = (method == BRANCHED_PATH);
	kintegrator->volume_decoupled = device->info.has_volume_decoupled;
	kintegrator->diffuse_samples = diffuse_samples;
	kintegrator->glossy_samples = glossy_samples;
	kintegrator->transmission_samples = transmission_samples;
	kintegrator->ao_samples = ao_samples;
	kintegrator->mesh_light_samples = mesh_light_samples;
	kintegrator->subsurface_samples = subsurface_samples;
	kintegrator->volume_samples = volume_samples;
	kintegrator->start_sample = start_sample;

	if(method == BRANCHED_PATH) {
		kintegrator->sample_all_lights_direct = sample_all_lights_direct;
		kintegrator->sample_all_lights_indirect = sample_all_lights_indirect;
	}
	else {
		kintegrator->sample_all_lights_direct = false;
		kintegrator->sample_all_lights_indirect = false;
	}

	kintegrator->sampling_pattern = sampling_pattern;
	kintegrator->aa_samples = aa_samples;

	if(light_sampling_threshold > 0.0f) {
		kintegrator->light_inv_rr_threshold = 1.0f / light_sampling_threshold;
	}
	else {
		kintegrator->light_inv_rr_threshold = 0.0f;
	}
//{{ robobeg: 2018-03-14, CAMERA_RAY_DENOISE
    //kintegrator->camera_ray_denoise = camera_ray_denoise;
//}} robobeg: 2018-03-14, CAMERA_RAY_DENOISE

//{{ robobeg: 2018-04-08
    kintegrator->mis_cutoff = mis_cutoff;
//}} robobeg: 2018-04-08
//{{ robobeg: 2018-04-14, MULTIPLE SUBSCATTERING
    kintegrator->subsurface_hits = clamp(subsurface_hits, 1, BSSRDF_MAX_HITS);
    kintegrator->subsurface_cutoff = subsurface_cutoff;
    kintegrator->subsurface_factor = subsurface_factor;
    //kintegrator->subsurface_transmit = (subsurface_transmit) ? 1 : 0;
//}} robobeg: 2018-04-14, MULTIPLE SUBSCATTERING

//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
    kintegrator->diffuse_ao_factor = clamp(diffuse_ao_factor, 0.f, 1.f);
    kintegrator->glossy_ao_factor = clamp(glossy_ao_factor, 0.f, 1.f);
    kintegrator->transmission_ao_factor = clamp(transmission_ao_factor, 0.f, 1.f);
    kintegrator->subsurface_ao_factor = clamp(subsurface_ao_factor, 0.f, 1.f);
//}} robobeg: 2018-04-19, REFLECT AO FACTOR

//{{ robobeg: 2018-04-19
    kintegrator->color_weighting = color_weighting;
//}} robobeg: 2018-04-19
//{{ robobeg: 2018-04-23
    kintegrator->clamp_ray_length = clamp_ray_length;
//}} robobeg: 2018-04-23

#ifdef __NOISE_REDUCE_SAMPLING__
	kintegrator->noise_reduce_fraction = noise_reduce_fraction;
#endif __NOISE_REDUCE_SAMPLING__

	/* sobol directions table */
	int max_samples = 1;

	if(method == BRANCHED_PATH) 
    {
		foreach(Light *light, scene->lights)
			max_samples = max(max_samples, light->samples);
//{{ robobeg: 2018-06-21
        if ( scene->background_light )
            max_samples = max(max_samples, scene->background_light->samples);
//}} robobeg: 2018-06-21

		max_samples = max(max_samples, max(diffuse_samples, max(glossy_samples, transmission_samples)));
		max_samples = max(max_samples, max(ao_samples, max(mesh_light_samples, subsurface_samples)));
		max_samples = max(max_samples, volume_samples);
	}
//{{ robobeg: 2018-04-14, MULTIPLE SUBSCATTERING	
    uint total_bounces = max_bounce + transparent_max_bounce + 3;
    
    if (scene->shader_manager)
    {
        if (scene->shader_manager->has_only_volume)
        {
            total_bounces += VOLUME_BOUNDS_MAX;
            has_only_volume = true;
        }
        else
        {
            has_only_volume = false;
        }

        if (scene->shader_manager->has_surface_random_walk_bssrdf)
        {
            total_bounces += BSSRDF_MAX_HITS;
            has_surface_random_walk_bssrdf = true;
        }
        else
        {
            has_surface_random_walk_bssrdf = false;
        }
        if (scene->shader_manager->has_surface_non_random_walk_bssrdf)
        {
            total_bounces *= kintegrator->subsurface_hits;
            has_surface_non_random_walk_bssrdf = true;
        }
        else
        {
            has_surface_non_random_walk_bssrdf = false;
        }
    }
    else
    {
        has_surface_random_walk_bssrdf = false;
        has_surface_non_random_walk_bssrdf = false;
        has_only_volume = false;
    }

	max_samples *= total_bounces;
//}} robobeg: 2018-04-14, MULTIPLE SUBSCATTERING	

	int dimensions = PRNG_BASE_NUM + max_samples*PRNG_BOUNCE_NUM;
	dimensions = min(dimensions, SOBOL_MAX_DIMENSIONS);

	uint *directions = dscene->sobol_directions.alloc(SOBOL_BITS*dimensions);

	sobol_generate_direction_vectors((uint(*)[SOBOL_BITS])directions, dimensions);

	dscene->sobol_directions.copy_to_device();

	/* Clamping. */
	bool use_sample_clamp = (sample_clamp_direct != 0.0f ||
	                         sample_clamp_indirect != 0.0f);
	if(use_sample_clamp != scene->film->use_sample_clamp) {
		scene->film->use_sample_clamp = use_sample_clamp;
		scene->film->tag_update(scene);
	}

	need_update = false;
}

void Integrator::device_free(Device *, DeviceScene *dscene)
{
	dscene->sobol_directions.free();
}

bool Integrator::modified(const Integrator& integrator)
{
	return !Node::equals(integrator);
}

void Integrator::tag_update(Scene *scene)
{
	foreach(Shader *shader, scene->shaders) {
		if(shader->has_integrator_dependency) {
			scene->shader_manager->need_update = true;
			break;
		}
	}
	need_update = true;
}

CCL_NAMESPACE_END

