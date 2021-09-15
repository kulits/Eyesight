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

CCL_NAMESPACE_BEGIN

#if defined(__SPLIT_KERNEL__) || defined(__KERNEL_CUDA__)
#define __ATOMIC_PASS_WRITE__
#endif

ccl_device_inline void kernel_write_pass_float(ccl_global float *buffer, float value)
{
	ccl_global float *buf = buffer;
#ifdef __ATOMIC_PASS_WRITE__
	atomic_add_and_fetch_float(buf, value);
#else
	*buf += value;
#endif
}

ccl_device_inline void kernel_write_pass_float3(ccl_global float *buffer, float3 value)
{
#ifdef __ATOMIC_PASS_WRITE__
	ccl_global float *buf_x = buffer + 0;
	ccl_global float *buf_y = buffer + 1;
	ccl_global float *buf_z = buffer + 2;

	atomic_add_and_fetch_float(buf_x, value.x);
	atomic_add_and_fetch_float(buf_y, value.y);
	atomic_add_and_fetch_float(buf_z, value.z);
#else
	ccl_global float3 *buf = (ccl_global float3*)buffer;
	*buf += value;
#endif
}

ccl_device_inline void kernel_write_pass_float4(ccl_global float *buffer, float4 value)
{
#ifdef __ATOMIC_PASS_WRITE__
	ccl_global float *buf_x = buffer + 0;
	ccl_global float *buf_y = buffer + 1;
	ccl_global float *buf_z = buffer + 2;
	ccl_global float *buf_w = buffer + 3;

	atomic_add_and_fetch_float(buf_x, value.x);
	atomic_add_and_fetch_float(buf_y, value.y);
	atomic_add_and_fetch_float(buf_z, value.z);
	atomic_add_and_fetch_float(buf_w, value.w);
#else
	ccl_global float4 *buf = (ccl_global float4*)buffer;
	*buf += value;
#endif
}

#ifdef __DENOISING_FEATURES__
ccl_device_inline void kernel_write_pass_float_variance(ccl_global float *buffer, ccl_global float* var, float value)
{
	kernel_write_pass_float(buffer, value);

	/* The online one-pass variance update that's used for the megakernel can't easily be implemented
	 * with atomics, so for the split kernel the E[x^2] - 1/N * (E[x])^2 fallback is used. */
    kernel_write_pass_float(var, value*value);
}

ccl_device_inline void kernel_flush_pass_float_variance(ccl_global float *buffer,
    ccl_global float* var,
    ccl_global float *buffer_temp,
    int num_sampls
    )
{
    float fSum = *(buffer_temp);  *(buffer_temp) = 0.f;
    *(buffer) += fSum;
    *(var) -= sqr(fSum) / float(num_sampls);
}

ccl_device_inline void kernel_write_pass_float_a_b_variance(ccl_global float *buffera, ccl_global float* vara, ccl_global float *bufferb, ccl_global float* varb,
    bool b, float value)
{
    ccl_global float *buffer = (b) ? bufferb : buffera;
    kernel_write_pass_float(buffer, value);

    /* The online one-pass variance update that's used for the megakernel can't easily be implemented
    * with atomics, so for the split kernel the E[x^2] - 1/N * (E[x])^2 fallback is used. */
    ccl_global float *var = (b) ? varb : vara;
    kernel_write_pass_float(var, value*value);
}


ccl_device_inline void kernel_flush_pass_float_a_b_variance(ccl_global float *buffer_a, ccl_global float *var_a,
    ccl_global float *buffer_b, ccl_global float *var_b,
    ccl_global float *buffer_temp_a,
    int num_samplsa,
    ccl_global float *buffer_temp_b,
    int num_samplesb
    )
{
    float fSumA = *(buffer_temp_a);  *(buffer_temp_a) = 0.f;
    float fSumB = *(buffer_temp_b);  *(buffer_temp_b) = 0.f;
    *(buffer_a) += fSumA;
    *(buffer_b) += fSumB;
    *(var_a) -= sqr(fSumA) / float(num_samplsa);
    *(var_b) -= sqr(fSumB) / float(num_samplesb);
}


#  ifdef __ATOMIC_PASS_WRITE__
#    define kernel_write_pass_float3_unaligned kernel_write_pass_float3
#  else
ccl_device_inline void kernel_write_pass_float3_unaligned(ccl_global float *buffer, float3 value)
{
	buffer[0] += value.x;
	buffer[1] += value.y;
	buffer[2] += value.z;
}
#  endif

ccl_device_inline void kernel_write_pass_float3_variance(ccl_global float *buffer, ccl_global float *var, float3 value)
{
	kernel_write_pass_float3_unaligned(buffer, value);
	kernel_write_pass_float3_unaligned(var, value*value);
}

ccl_device_inline void kernel_flush_pass_float3_variance(ccl_global float *buffer,
    ccl_global float *buffer_var,
    ccl_global float *buffer_temp,
    int num_sampls
    )
{
    kernel_flush_pass_float_variance(buffer, buffer_var + 0, buffer_temp + 0, num_sampls);
    kernel_flush_pass_float_variance(buffer + 1, buffer_var + 1, buffer_temp + 1, num_sampls);
    kernel_flush_pass_float_variance(buffer + 2, buffer_var + 2, buffer_temp + 2, num_sampls);
}

ccl_device_inline void kernel_write_pass_float3_a_b_variance(ccl_global float *buffera, ccl_global float *vara, 
    ccl_global float *bufferb, ccl_global float *varb,
    bool b, float3 value)
{
    ccl_global float *buffer = (b) ? bufferb : buffera;
    kernel_write_pass_float3_unaligned(buffer, value);

    /* The online one-pass variance update that's used for the megakernel can't easily be implemented
    * with atomics, so for the split kernel the E[x^2] - 1/N * (E[x])^2 fallback is used. */
    ccl_global float *var = (b) ? varb : vara;
    kernel_write_pass_float3_unaligned(var, value*value);
}

ccl_device_inline void kernel_flush_pass_float3_a_b_variance(ccl_global float *buffer_a, ccl_global float *var_a,
    ccl_global float *buffer_b, ccl_global float *var_b,
    ccl_global float *buffer_temp_a,
    int num_samplsa,
    ccl_global float *buffer_temp_b,
    int num_samplesb
)
{
    kernel_flush_pass_float_a_b_variance(buffer_a + 0, var_a + 0, buffer_b + 0, var_b + 0, buffer_temp_a + 0, num_samplsa, buffer_temp_b + 0, num_samplesb);
    kernel_flush_pass_float_a_b_variance(buffer_a + 1, var_a + 1, buffer_b + 1, var_b + 1, buffer_temp_a + 1, num_samplsa, buffer_temp_b + 1, num_samplesb);
    kernel_flush_pass_float_a_b_variance(buffer_a + 2, var_a + 2, buffer_b + 2, var_b + 2, buffer_temp_a + 2, num_samplsa, buffer_temp_b + 2, num_samplesb);
}


//ccl_device_inline void kernel_write_denoising_shadow(KernelGlobals *kg, ccl_global float *buffer,
//	int sample, float path_total, float path_total_shaded)
//{
//	if(kernel_data.film.pass_denoising_data == 0)
//		return;
//
//	buffer += (sample & 1)? DENOISING_PASS_SHADOW_B : DENOISING_PASS_SHADOW_A;
//
////#ifdef __DENOISING_ENHANCE__
//
//    path_total = ensure_finite(path_total);
//    path_total_shaded = ensure_finite(path_total_shaded);
//    float value = path_total_shaded / max(path_total, 1e-7f);
//
//    kernel_write_pass_float(buffer, value);
//    kernel_write_pass_float(buffer+1, value*value);
//
////#else  __DENOISING_ENHANCE__
////
////	path_total = ensure_finite(path_total);
////	path_total_shaded = ensure_finite(path_total_shaded);
////
////	kernel_write_pass_float(buffer, path_total);
////	kernel_write_pass_float(buffer+1, path_total_shaded);
////
////	float value = path_total_shaded / max(path_total, 1e-7f);
////	kernel_write_pass_float(buffer+2, value*value);
////
////#endif __DENOISING_ENHANCE__
//}
//#endif /* __DENOISING_FEATURES__ */

ccl_device_inline void kernel_update_denoising_features(KernelGlobals *kg,
    ShaderData *sd,
    ccl_addr_space PathState *state,
    PathRadiance *L)
{
    //#ifdef __DENOISING_FEATURES__
    if (state->denoising_feature_weight <= 0.0f) {
        return;
    }

    //{{ robobeg: 2018-03-09
    //L->denoising_depth += ensure_finite(state->denoising_feature_weight * sd->ray_length);
    //#ifdef __DENOISING_ENHANCE__

    int path_flag = state->flag;

    if ((path_flag & (PATH_RAY_DENOISING_COLLECTING_ALBEDO | PATH_RAY_DENOISING_COLLECTING_NORMAL | PATH_RAY_DENOISING_COLLECTING_DEPTH | PATH_RAY_DENOISING_COLLECTING_DOF)) == 0)
        return;


    float denoising_interim_lum = linear_rgb_to_float(state->denoising_interim_weight, kernel_data.integrator.color_weighting);
    if (path_flag & PATH_RAY_DENOISING_COLLECTING_DEPTH)
    {
        L->denoising_depth += ensure_finite(state->denoising_feature_weight
            * ((kernel_data.integrator.clamp_ray_length > 0.f) ? min(kernel_data.integrator.clamp_ray_length, sd->ray_length) : sd->ray_length))
            * denoising_interim_lum;
    }

    /* Skip implicitly transparent surfaces. */
    if (sd->flag & SD_HAS_ONLY_VOLUME) {
        return;
    }

    bool bFurtherTransmittable = false;
    if (path_flag & PATH_RAY_DENOISING_COLLECTING_ALBEDO)
    {
        if (path_flag & PATH_RAY_REFLECT)
        {
            if ((path_flag & (PATH_RAY_GLOSSY | PATH_RAY_SINGULAR)) != 0)
                bFurtherTransmittable = true;
        }
        if ((path_flag & PATH_RAY_TRANSMIT))
        {
            if ((path_flag & (PATH_RAY_GLOSSY | PATH_RAY_SINGULAR | PATH_RAY_TRANSPARENT)) != 0)
                bFurtherTransmittable = true;
        }
        if (path_flag & PATH_RAY_TRANSPARENT_BACKGROUND)
        {
            bFurtherTransmittable = true;
        }
    }

    //if ((sd->flag & SD_TRANSPARENT) &&
    //    kernel_data.film.pass_alpha_threshold > 0.f &&
    //    //{{ robobeg: 2018-03-07: SHADOW ENHANCE
    //    //average(shader_bsdf_alpha(kg, sd)) >= kernel_data.film.pass_alpha_threshold
    //    linear_rgb_to_gray(shader_bsdf_alpha(kg, sd)) < kernel_data.film.pass_alpha_threshold)
    //    //}} robobeg: 2018-03-07: SHADOW ENHANCE 
    //{
    //    return;
    //}

    float3 normal = make_float3(0.0f, 0.0f, 0.0f);
    float3 albedo = make_float3(0.0f, 0.0f, 0.0f);
    float3 trans = make_float3(0.0f, 0.0f, 0.0f);
    float sum_trans_weight = 0.f;
    float sum_normal_weight = 0.f;
    float sum_weight = 0.0f;
    float sum_nontrans_weight = 0.f;
    float trans_roughness_weight_sum = 0.f;


    for (int i = 0; i < sd->num_closure; i++) 
    {
        ShaderClosure *sc = &sd->closure[i];

        if (!CLOSURE_IS_BSDF_OR_BSSRDF(sc->type))
            continue;

        /* All closures contribute to the normal feature, but only diffuse-like ones to the albedo. */
        float fsample_weight = linear_rgb_to_float(sc->weight, kernel_data.integrator.color_weighting);
        if (!CLOSURE_IS_BSDF_TRANSPARENT(sc->type))
        {
            normal += sc->N * fsample_weight;
            sum_normal_weight += fsample_weight;
        }
        if ( CLOSURE_IS_BSDF_TRANSMISSION(sc->type) || CLOSURE_IS_BSDF_TRANSPARENT(sc->type) )
        {
            if (bFurtherTransmittable == true && (sd->flag & SD_DENOISE_ENHANCE_TRANSMISSION) != 0 )
            {
                trans += sc->weight;
                sum_trans_weight += fsample_weight;
                trans_roughness_weight_sum += fsample_weight * bsdf_get_specular_roughness_squared(sc);
            }
            else if (CLOSURE_IS_BSDF_TRANSMISSION(sc->type) && (path_flag & PATH_RAY_DENOISING_COLLECTING_ALBEDO) != 0)
            {
                albedo += sc->weight;
                sum_nontrans_weight += fsample_weight;
            }
        }
        else if (CLOSURE_IS_BSDF_GLOSSY(sc->type))
        {
            if (bFurtherTransmittable == true && (sd->flag & SD_DENOISE_ENHANCE_REFLECTION) != 0 )
            {
                trans += sc->weight;
                sum_trans_weight += fsample_weight;
                trans_roughness_weight_sum += fsample_weight * bsdf_get_specular_roughness_squared(sc);
            }
            else if ( (path_flag & PATH_RAY_DENOISING_COLLECTING_ALBEDO) != 0)
            {
                albedo += sc->weight;
                sum_nontrans_weight += fsample_weight;
            }
        }
        else if (path_flag & PATH_RAY_DENOISING_COLLECTING_ALBEDO)
        {
            albedo += sc->weight;
            sum_nontrans_weight += fsample_weight;
        }
        sum_weight += fsample_weight;
    }

    //float denoising_interim_lum = linear_rgb_to_float(state->denoising_interim_weight, kernel_data.integrator.color_weighting);

    if (sum_weight > 0.f)
    {
//        if (sum_nonspecular_weight*4.0f > sum_weight)
        if (sum_normal_weight > 0.f)
        {
            if (path_flag & PATH_RAY_DENOISING_COLLECTING_DOF)
            {
#ifdef __DENOISING_ENHANCE_DOF__
                float3 P = state->P_org + state->D_org * sd->ray_length;

                /* camera motion, for perspective/orthographic motion.pre/post will be a
                * world-to-raster matrix, for panorama it's world-to-camera */
                float3 P2;
                float3 P_2;
                if (kernel_data.cam.type != CAMERA_PANORAMA)
                {
                    ProjectionTransform projection = kernel_data.cam.worldtoraster;
                    P2 = transform_perspective(&projection, P);
                    P_2 = transform_perspective(&projection, sd->P);
                }
                else
                {
                    Transform tfm = kernel_data.cam.worldtocamera;
                    P2 = normalize(transform_point(&tfm, P));
                    P2 = float2_to_float3(direction_to_panorama(&kernel_data.cam, P2));
                    P2.x *= kernel_data.cam.width;
                    P2.y *= kernel_data.cam.height;

                    P_2 = normalize(transform_point(&tfm, sd->P));
                    P_2 = float2_to_float3(direction_to_panorama(&kernel_data.cam, P_2));
                    P_2.x *= kernel_data.cam.width;
                    P_2.y *= kernel_data.cam.height;
                }
                L->denoising_dof = (P2.x - P_2.x)*(P2.x - P_2.x) + (P2.y - P_2.y)*(P2.y - P_2.y);
#endif __DENOISING_ENHANCE_DOF__

                path_flag &= ~PATH_RAY_DENOISING_COLLECTING_DOF;

            }
            if (path_flag & PATH_RAY_DENOISING_COLLECTING_NORMAL)
            {
                //L->denoising_normal += ensure_finite3(denoising_interim_lum * (state->denoising_feature_weight / sum_normal_weight) * normal);
                L->denoising_normal += ensure_finite3((state->denoising_feature_weight / sum_normal_weight) * normal)
                    * denoising_interim_lum;
            }
        }
        if (sum_nontrans_weight > 0.f)
        {
            //L->denoising_albedo += ensure_finite3(state->denoising_feature_weight * albedo);
            L->denoising_albedo += ensure_finite3(state->denoising_feature_weight * (sum_nontrans_weight / sum_weight) * ( albedo * state->denoising_interim_weight ) );
        }
        if (bFurtherTransmittable == true )
        {
            if (sum_trans_weight > 0.f)
            {
                state->denoising_interim_weight *= (sum_trans_weight / sum_weight) * trans;
                trans_roughness_weight_sum *= (1.f / sum_trans_weight);
                state->denoising_interim_roughness = 1.f - (1.f - state->denoising_interim_roughness) * (1.f - trans_roughness_weight_sum);
                if (state->denoising_interim_roughness > kernel_data.film.denoising_roughness_threshold_squared )
                {
                    bFurtherTransmittable = false;
                }
                else if (state->denoising_interim_roughness < 0.f)
                    state->denoising_interim_roughness = 0.f;
                if (is_zero(state->denoising_interim_weight))
                {
                    bFurtherTransmittable = false;
                }
            }
            else
            {
                bFurtherTransmittable = false;
            }
        }
    }
    else
    {
        bFurtherTransmittable = false;
    }

    if (bFurtherTransmittable == false )
    {
        path_flag &= ~(PATH_RAY_DENOISING_COLLECTING_ALBEDO | PATH_RAY_DENOISING_COLLECTING_NORMAL | PATH_RAY_DENOISING_COLLECTING_DEPTH | PATH_RAY_DENOISING_COLLECTING_DOF);
        state->denoising_interim_roughness = 1.f;
        state->denoising_interim_weight = make_float3(0.f, 0.f, 0.f);
    }
    state->flag = path_flag;

//#else  __DENOISING_ENHANCE__
//    L->denoising_depth += ensure_finite(state->denoising_feature_weight * sd->ray_length);
//
//    /* Skip implicitly transparent surfaces. */
//    if (sd->flag & SD_HAS_ONLY_VOLUME) {
//        return;
//    }
//
//    float3 normal = make_float3(0.0f, 0.0f, 0.0f);
//    float3 albedo = make_float3(0.0f, 0.0f, 0.0f);
//    float sum_weight = 0.0f, sum_nonspecular_weight = 0.0f;
//
//    for (int i = 0; i < sd->num_closure; i++) {
//        ShaderClosure *sc = &sd->closure[i];
//
//        if (!CLOSURE_IS_BSDF_OR_BSSRDF(sc->type))
//            continue;
//
//        /* All closures contribute to the normal feature, but only diffuse-like ones to the albedo. */
//        normal += sc->N * sc->sample_weight;
//        sum_weight += sc->sample_weight;
//        if (bsdf_get_roughness_squared(sc) > sqr(0.075f)) {
//            albedo += sc->weight;
//            sum_nonspecular_weight += sc->sample_weight;
//        }
//    }
//
//    /* Wait for next bounce if 75% or more sample weight belongs to specular-like closures. */
//    if ((sum_weight == 0.0f) || (sum_nonspecular_weight*4.0f > sum_weight)) {
//        if (sum_weight != 0.0f) {
//            normal /= sum_weight;
//        }
//        L->denoising_normal += ensure_finite3(state->denoising_feature_weight * normal);
//        L->denoising_albedo += ensure_finite3(state->denoising_feature_weight * albedo);
//        state->denoising_feature_weight = 0.0f;
//    }
//
//#endif __DENOISING_ENHANCE__
//}} robobeg: 2018-03-09

//#else
//	(void) kg;
//	(void) sd;
//	(void) state;
//	(void) L;
//#endif  /* __DENOISING_FEATURES__ */
}
#endif  /* __DENOISING_FEATURES__ */

#ifdef __KERNEL_DEBUG__
ccl_device_inline void kernel_write_debug_passes(KernelGlobals *kg,
                                                 ccl_global float *buffer,
                                                 PathRadiance *L)
{
	int flag = kernel_data.film.pass_flag;
	if(flag & PASSMASK(BVH_TRAVERSED_NODES)) {
		kernel_write_pass_float(buffer + kernel_data.film.pass_bvh_traversed_nodes,
		                        L->debug_data.num_bvh_traversed_nodes);
	}
	if(flag & PASSMASK(BVH_TRAVERSED_INSTANCES)) {
		kernel_write_pass_float(buffer + kernel_data.film.pass_bvh_traversed_instances,
		                        L->debug_data.num_bvh_traversed_instances);
	}
	if(flag & PASSMASK(BVH_INTERSECTIONS)) {
		kernel_write_pass_float(buffer + kernel_data.film.pass_bvh_intersections,
		                        L->debug_data.num_bvh_intersections);
	}
	if(flag & PASSMASK(RAY_BOUNCES)) {
		kernel_write_pass_float(buffer + kernel_data.film.pass_ray_bounces,
		                        L->debug_data.num_ray_bounces);
	}
}
#endif /* __KERNEL_DEBUG__ */

ccl_device_inline void kernel_write_data_passes(KernelGlobals *kg, ccl_global float *buffer, PathRadiance *L,
	ShaderData *sd, ccl_addr_space PathState *state, float3 throughput)
{
//#ifdef __PASSES__
	int path_flag = state->flag;

	if(!(path_flag & PATH_RAY_CAMERA))
		return;

	int flag = kernel_data.film.pass_flag;
	int light_flag = kernel_data.film.light_pass_flag;

	if(!((flag | light_flag) & PASS_ANY))
		return;
	
	if(!(path_flag & PATH_RAY_SINGLE_PASS_DONE)) {
		if(!(sd->flag & SD_TRANSPARENT) ||
		   kernel_data.film.pass_alpha_threshold == 0.0f ||
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
                //average(shader_bsdf_alpha(kg, sd)) >= kernel_data.film.pass_alpha_threshold
                linear_rgb_to_gray(shader_bsdf_alpha(kg, sd)) >= kernel_data.film.pass_alpha_threshold
//}} robobeg: 2018-03-07: SHADOW ENHANCE 
           )
		{
			if(state->sample == 0) {
				if(flag & PASSMASK(DEPTH)) {
					float depth = camera_distance(kg, sd->P);
					kernel_write_pass_float(buffer + kernel_data.film.pass_depth, depth);
				}
				if(flag & PASSMASK(OBJECT_ID)) {
					float id = object_pass_id(kg, sd->object);
					kernel_write_pass_float(buffer + kernel_data.film.pass_object_id, id);
				}
				if(flag & PASSMASK(MATERIAL_ID)) {
					float id = shader_pass_id(kg, sd);
					kernel_write_pass_float(buffer + kernel_data.film.pass_material_id, id);
				}
			}

			if(flag & PASSMASK(NORMAL)) {
				float3 normal = shader_bsdf_average_normal(kg, sd);
				kernel_write_pass_float3(buffer + kernel_data.film.pass_normal, normal);
			}
			if(flag & PASSMASK(UV)) {
				float3 uv = primitive_uv(kg, sd);
				kernel_write_pass_float3(buffer + kernel_data.film.pass_uv, uv);
			}
			if(flag & PASSMASK(MOTION)) {
				float4 speed = primitive_motion_vector(kg, sd);
				kernel_write_pass_float4(buffer + kernel_data.film.pass_motion, speed);
				kernel_write_pass_float(buffer + kernel_data.film.pass_motion_weight, 1.0f);
			}

			state->flag |= PATH_RAY_SINGLE_PASS_DONE;
		}
	}

	if(light_flag & PASSMASK_COMPONENT(DIFFUSE))
		L->color_diffuse += shader_bsdf_diffuse(kg, sd)*throughput;
	if(light_flag & PASSMASK_COMPONENT(GLOSSY))
		L->color_glossy += shader_bsdf_glossy(kg, sd)*throughput;
	if(light_flag & PASSMASK_COMPONENT(TRANSMISSION))
		L->color_transmission += shader_bsdf_transmission(kg, sd)*throughput;
	if(light_flag & PASSMASK_COMPONENT(SUBSURFACE))
		L->color_subsurface += shader_bsdf_subsurface(kg, sd)*throughput;

	if(light_flag & PASSMASK(MIST)) {
		/* bring depth into 0..1 range */
		float mist_start = kernel_data.film.mist_start;
		float mist_inv_depth = kernel_data.film.mist_inv_depth;

		float depth = camera_distance(kg, sd->P);
		float mist = saturate((depth - mist_start)*mist_inv_depth);

		/* falloff */
		float mist_falloff = kernel_data.film.mist_falloff;

		if(mist_falloff == 1.0f)
			;
		else if(mist_falloff == 2.0f)
			mist = mist*mist;
		else if(mist_falloff == 0.5f)
			mist = sqrtf(mist);
		else
			mist = powf(mist, mist_falloff);

		/* modulate by transparency */
		float3 alpha = shader_bsdf_alpha(kg, sd);
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
		//L->mist += (1.0f - mist)*average(throughput*alpha);
        L->mist += (1.0f - mist)*linear_rgb_to_gray(throughput*alpha);
//}} robobeg: 2018-03-07: SHADOW ENHANCE
	}
//#endif
}

ccl_device_inline void kernel_write_light_passes(KernelGlobals *kg, ccl_global float *buffer, PathRadiance *L)
{
//#ifdef __PASSES__
	int light_flag = kernel_data.film.light_pass_flag;

	if(!kernel_data.film.use_light_pass)
		return;
	
	if(light_flag & PASSMASK(DIFFUSE_INDIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_diffuse_indirect, L->indirect_diffuse);
	if(light_flag & PASSMASK(GLOSSY_INDIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_glossy_indirect, L->indirect_glossy);
	if(light_flag & PASSMASK(TRANSMISSION_INDIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_transmission_indirect, L->indirect_transmission);
	if(light_flag & PASSMASK(SUBSURFACE_INDIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_subsurface_indirect, L->indirect_subsurface);
	if(light_flag & PASSMASK(VOLUME_INDIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_volume_indirect, L->indirect_scatter);
	if(light_flag & PASSMASK(DIFFUSE_DIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_diffuse_direct, L->direct_diffuse);
	if(light_flag & PASSMASK(GLOSSY_DIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_glossy_direct, L->direct_glossy);
	if(light_flag & PASSMASK(TRANSMISSION_DIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_transmission_direct, L->direct_transmission);
	if(light_flag & PASSMASK(SUBSURFACE_DIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_subsurface_direct, L->direct_subsurface);
	if(light_flag & PASSMASK(VOLUME_DIRECT))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_volume_direct, L->direct_scatter);

	if(light_flag & PASSMASK(EMISSION))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_emission, L->emission);
	if(light_flag & PASSMASK(BACKGROUND))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_background, L->background);
	if(light_flag & PASSMASK(AO))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_ao, L->ao);

	if(light_flag & PASSMASK(DIFFUSE_COLOR))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_diffuse_color, L->color_diffuse);
	if(light_flag & PASSMASK(GLOSSY_COLOR))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_glossy_color, L->color_glossy);
	if(light_flag & PASSMASK(TRANSMISSION_COLOR))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_transmission_color, L->color_transmission);
	if(light_flag & PASSMASK(SUBSURFACE_COLOR))
		kernel_write_pass_float3(buffer + kernel_data.film.pass_subsurface_color, L->color_subsurface);
	if(light_flag & PASSMASK(SHADOW)) {
		float4 shadow = L->shadow;
		shadow.w = kernel_data.film.pass_shadow_scale;
		kernel_write_pass_float4(buffer + kernel_data.film.pass_shadow, shadow);
	}
	if(light_flag & PASSMASK(MIST))
        kernel_write_pass_float(buffer + kernel_data.film.pass_mist, 1.0f - L->mist);
//#endif
}


ccl_device_inline void kernel_write_result(KernelGlobals *kg,
                                           ccl_global float *buffer,
                                           int sample,
                                           PathRadiance *L
                                           )
{
	float alpha;
	float3 L_sum = path_radiance_clamp_and_sum(kg, L, &alpha);

	kernel_write_pass_float4(buffer, make_float4(L_sum.x, L_sum.y, L_sum.z, alpha));

	kernel_write_light_passes(kg, buffer, L);

#ifdef __DENOISING_FEATURES__
	if(kernel_data.film.pass_denoising_data) {

//{{ robobeg: 2018-01-12
        int denoising_flags = kernel_data.film.denoising_flags;


//#  ifdef __SHADOW_TRICKS__
////		kernel_write_denoising_shadow(kg,
////		                              buffer + kernel_data.film.pass_denoising_data,
////		                              sample,
//////{{ robobeg: 2018-03-07: SHADOW ENHANCE
////		                              //average(L->path_total),
////		                              //average(L->path_total_shaded)
////                                      linear_rgb_to_gray(L->path_total),
////                                      linear_rgb_to_gray(L->path_total_shaded)
//////}} robobeg: 2018-03-07: SHADOW ENHANCE
////                                      );
//
//        kernel_write_pass_float_a_b_variance(
//            (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_A),
//            buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_A_VAR,
//            (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_B),
//            buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_B_VAR,
//            (sample&1) != 0,
//            ensure_finite(linear_rgb_to_gray(L->path_total_shaded)) / ensure_finite(max(linear_rgb_to_gray(L->path_total),1e-07f))
//            );
//
//#  else
//		//kernel_write_denoising_shadow(kg,
//		//                              buffer + kernel_data.film.pass_denoising_data,
//		//                              sample,
//		//                              0.0f, 0.0f);
//
//        kernel_write_pass_float_a_b_variance(
//            (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_A),
//            buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_A_VAR,
//            (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_B),
//            buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_B_VAR,
//            (sample & 1) != 0,
//            0.f,
//            );
//
//#  endif
//}} robobeg: 2018-01-12

//{{ robobeg: 2018-01-15
			//if(kernel_data.film.pass_denoising_clean) 
            if ((denoising_flags & DENOISING_ALL_PASSES) != DENOISING_ALL_PASSES )
//}} robobeg: 2018-01-15
            {
				float3 noisy, clean;

				path_radiance_split_denoising(kg, L, &noisy, &clean);

                kernel_write_pass_float3_variance(
                    (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NOISY),
                    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NOISY_VAR,
                    noisy
                    );
                kernel_write_pass_float3_variance(
                    (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_CLEAN),
                    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_CLEAN_VAR,
                    clean
                    );
			}
			else 
            {
                kernel_write_pass_float3_variance(
                    (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NOISY),
                    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NOISY_VAR,
                    ensure_finite3(L_sum)
                    );
			}
//{{ robobeg: 2018-04-12
            if ((kernel_data.film.light_pass_flag & PASSMASK(AO)) && (denoising_flags & DENOISING_AO) )
            {
                kernel_write_pass_float3_variance(
                    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_AO,
                    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_AO_VAR,
                    ensure_finite3(L->ao));
            }
//}} robobeg: 2018-04-12

		kernel_write_pass_float3_variance(
		        buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NORMAL,
                buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_NORMAL_VAR,
		        L->denoising_normal);
		kernel_write_pass_float3_variance(
		        buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_ALBEDO,
                buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_ALBEDO_VAR,
		        L->denoising_albedo);
		kernel_write_pass_float_variance(
		        buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_DEPTH,
                buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_DEPTH_VAR,
                L->denoising_depth);
#ifdef __DENOISING_ENHANCE_DOF__
        kernel_write_pass_float(buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_DOF
            , L->denoising_dof);
#endif __DENOISING_ENHANCE_DOF__


//#ifdef __DENOISING_ENHANCE__
        //kernel_write_pass_float_variance(
        //    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_TRANSMISSION,
        //    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_TRANSMISSION_VAR,
        //    L->denoising_transmission);
//#endif __DENOISING_ENHANCE__

#  ifdef __SHADOW_TRICKS__
        //		kernel_write_denoising_shadow(kg,
        //		                              buffer + kernel_data.film.pass_denoising_data,
        //		                              sample,
        ////{{ robobeg: 2018-03-07: SHADOW ENHANCE
        //		                              //average(L->path_total),
        //		                              //average(L->path_total_shaded)
        //                                      linear_rgb_to_gray(L->path_total),
        //                                      linear_rgb_to_gray(L->path_total_shaded)
        ////}} robobeg: 2018-03-07: SHADOW ENHANCE
        //                                      );

        //kernel_write_pass_float_variance(
        //    (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW),
        //    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_VAR,
        //    ensure_finite(linear_rgb_to_gray(L->path_total_shaded)) / ensure_finite(max(linear_rgb_to_gray(L->path_total), 1e-07f))
        //    );

#  else
        //kernel_write_denoising_shadow(kg,
        //                              buffer + kernel_data.film.pass_denoising_data,
        //                              sample,
        //                              0.0f, 0.0f);

        //kernel_write_pass_float_variance(
        //    (buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW),
        //    buffer + kernel_data.film.pass_denoising_data + DENOISING_PASS_SHADOW_VAR,
        //    0.f,
        //    );

#  endif

	}
#endif  /* __DENOISING_FEATURES__ */


#ifdef __KERNEL_DEBUG__
	kernel_write_debug_passes(kg, buffer, L);
#endif
}

CCL_NAMESPACE_END

