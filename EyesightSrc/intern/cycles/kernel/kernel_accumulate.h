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

#ifndef __KERNEL_ACCUMULATE_H__
#define __KERNEL_ACCUMULATE_H__

CCL_NAMESPACE_BEGIN

/* BSDF Eval
 *
 * BSDF evaluation result, split per BSDF type. This is used to accumulate
 * render passes separately. */

ccl_device float3 shader_bsdf_transparency(KernelGlobals *kg,
                                           const ShaderData *sd);

ccl_device_inline void bsdf_eval_init(BsdfEval *eval, ClosureType type, float3 value, int use_light_pass)
{
//#ifdef __PASSES__
	eval->use_light_pass = use_light_pass;

	if(eval->use_light_pass) {
		eval->diffuse = make_float3(0.0f, 0.0f, 0.0f);
		eval->glossy = make_float3(0.0f, 0.0f, 0.0f);
		eval->transmission = make_float3(0.0f, 0.0f, 0.0f);
		eval->transparent = make_float3(0.0f, 0.0f, 0.0f);
		eval->subsurface = make_float3(0.0f, 0.0f, 0.0f);
		eval->scatter = make_float3(0.0f, 0.0f, 0.0f);

		if(type == CLOSURE_BSDF_TRANSPARENT_ID)
			eval->transparent = value;
		else if(CLOSURE_IS_BSDF_DIFFUSE(type))
			eval->diffuse = value;
		else if(CLOSURE_IS_BSDF_GLOSSY(type))
			eval->glossy = value;
		else if(CLOSURE_IS_BSDF_TRANSMISSION(type))
			eval->transmission = value;
		else if(CLOSURE_IS_BSDF_BSSRDF(type))
			eval->subsurface = value;
		else if(CLOSURE_IS_PHASE(type))
			eval->scatter = value;
	}
	else
//#endif
	{
		eval->diffuse = value;
	}
#ifdef __SHADOW_TRICKS__
	eval->sum_no_mis = make_float3(0.0f, 0.0f, 0.0f);
#endif
}

ccl_device_inline void bsdf_eval_accum(BsdfEval *eval, ClosureType type, float3 value, float mis_weight)
{
#ifdef __SHADOW_TRICKS__
	eval->sum_no_mis += value;
#endif
	value *= mis_weight;
//#ifdef __PASSES__
	if(eval->use_light_pass) {
		if(CLOSURE_IS_BSDF_DIFFUSE(type))
			eval->diffuse += value;
		else if(CLOSURE_IS_BSDF_GLOSSY(type))
			eval->glossy += value;
		else if(CLOSURE_IS_BSDF_TRANSMISSION(type))
			eval->transmission += value;
		else if(CLOSURE_IS_BSDF_BSSRDF(type))
			eval->subsurface += value;
		else if(CLOSURE_IS_PHASE(type))
			eval->scatter += value;

		/* skipping transparent, this function is used by for eval(), will be zero then */
	}
	else
//#endif
	{
		eval->diffuse += value;
	}
}

ccl_device_inline bool bsdf_eval_is_zero(BsdfEval *eval)
{
//#ifdef __PASSES__
	if(eval->use_light_pass) {
		return is_zero(eval->diffuse)
			&& is_zero(eval->glossy)
			&& is_zero(eval->transmission)
			&& is_zero(eval->transparent)
			&& is_zero(eval->subsurface)
			&& is_zero(eval->scatter);
	}
	else
//#endif
	{
		return is_zero(eval->diffuse);
	}
}

ccl_device_inline void bsdf_eval_mis(BsdfEval *eval, float value)
{
//#ifdef __PASSES__
	if(eval->use_light_pass) {
		eval->diffuse *= value;
		eval->glossy *= value;
		eval->transmission *= value;
		eval->subsurface *= value;
		eval->scatter *= value;

		/* skipping transparent, this function is used by for eval(), will be zero then */
	}
	else
//#endif
	{
		eval->diffuse *= value;
	}
}

ccl_device_inline void bsdf_eval_mul(BsdfEval *eval, float value)
{
#ifdef __SHADOW_TRICKS__
	eval->sum_no_mis *= value;
#endif
	bsdf_eval_mis(eval, value);
}

ccl_device_inline void bsdf_eval_mul3(BsdfEval *eval, float3 value)
{
#ifdef __SHADOW_TRICKS__
	eval->sum_no_mis *= value;
#endif
//#ifdef __PASSES__
	if(eval->use_light_pass) {
		eval->diffuse *= value;
		eval->glossy *= value;
		eval->transmission *= value;
		eval->subsurface *= value;
		eval->scatter *= value;

		/* skipping transparent, this function is used by for eval(), will be zero then */
	}
	else
		eval->diffuse *= value;
//#else
//	eval->diffuse *= value;
//#endif
}

ccl_device_inline float3 bsdf_eval_sum(const BsdfEval *eval)
{
//#ifdef __PASSES__
	if(eval->use_light_pass) {
		return eval->diffuse + eval->glossy + eval->transmission + eval->subsurface + eval->scatter;
	}
	else
//#endif
	return eval->diffuse;
}

/* Path Radiance
 *
 * We accumulate different render passes separately. After summing at the end
 * to get the combined result, it should be identical. We definite directly
 * visible as the first non-transparent hit, while indirectly visible are the
 * bounces after that. */

ccl_device_inline void path_radiance_init(PathRadiance *L, int use_light_pass)
{
	/* clear all */
//#ifdef __PASSES__
	L->use_light_pass = use_light_pass;

	if(use_light_pass) {
		L->indirect = make_float3(0.0f, 0.0f, 0.0f);
		L->direct_emission = make_float3(0.0f, 0.0f, 0.0f);

		L->color_diffuse = make_float3(0.0f, 0.0f, 0.0f);
		L->color_glossy = make_float3(0.0f, 0.0f, 0.0f);
		L->color_transmission = make_float3(0.0f, 0.0f, 0.0f);
		L->color_subsurface = make_float3(0.0f, 0.0f, 0.0f);

		L->direct_diffuse = make_float3(0.0f, 0.0f, 0.0f);
		L->direct_glossy = make_float3(0.0f, 0.0f, 0.0f);
		L->direct_transmission = make_float3(0.0f, 0.0f, 0.0f);
		L->direct_subsurface = make_float3(0.0f, 0.0f, 0.0f);
		L->direct_scatter = make_float3(0.0f, 0.0f, 0.0f);

		L->indirect_diffuse = make_float3(0.0f, 0.0f, 0.0f);
		L->indirect_glossy = make_float3(0.0f, 0.0f, 0.0f);
		L->indirect_transmission = make_float3(0.0f, 0.0f, 0.0f);
		L->indirect_subsurface = make_float3(0.0f, 0.0f, 0.0f);
		L->indirect_scatter = make_float3(0.0f, 0.0f, 0.0f);

//{{ robobeg: 2018-03-07: SHADOW ENHANCE
        //L->transparent = 0.0f;
        L->transparent = make_float3(0.0f, 0.0f, 0.0f);
//}} robobeg: 2018-03-07: SHADOW ENHANCE  
		L->emission = make_float3(0.0f, 0.0f, 0.0f);
		L->background = make_float3(0.0f, 0.0f, 0.0f);
		L->ao = make_float3(0.0f, 0.0f, 0.0f);
		L->shadow = make_float4(0.0f, 0.0f, 0.0f, 0.0f);
		L->mist = 0.0f;

		L->state.diffuse = make_float3(0.0f, 0.0f, 0.0f);
		L->state.glossy = make_float3(0.0f, 0.0f, 0.0f);
		L->state.transmission = make_float3(0.0f, 0.0f, 0.0f);
		L->state.subsurface = make_float3(0.0f, 0.0f, 0.0f);
		L->state.scatter = make_float3(0.0f, 0.0f, 0.0f);
		L->state.direct = make_float3(0.0f, 0.0f, 0.0f);
	}
	else
//#endif
	{
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
        //L->transparent = 0.0f;
        L->transparent = make_float3(0.0f, 0.0f, 0.0f);
//}} robobeg: 2018-03-07: SHADOW ENHANCE  
		L->emission = make_float3(0.0f, 0.0f, 0.0f);
	}

#ifdef __SHADOW_TRICKS__
	L->path_total = make_float3(0.0f, 0.0f, 0.0f);
	L->path_total_shaded = make_float3(0.0f, 0.0f, 0.0f);
	L->shadow_background_color = make_float3(0.0f, 0.0f, 0.0f);
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
	//L->shadow_throughput = 0.0f;
	//L->shadow_transparency = 1.0f;
    L->shadow_throughput = make_float3(0.0f, 0.0f, 0.0f);
    L->shadow_transparency = make_float3(1.0f, 1.0f, 1.0f);
//}} robobeg: 2018-03-07: SHADOW ENHANCE
	L->has_shadow_catcher = 0;
#endif

#ifdef __DENOISING_FEATURES__
	L->denoising_normal = make_float3(0.0f, 0.0f, 0.0f);
	L->denoising_albedo = make_float3(0.0f, 0.0f, 0.0f);
	L->denoising_depth = 0.0f;
#ifdef __DENOISING_ENHANCE_DOF__
    L->denoising_dof = 0.0f;
#endif __DENOISING_ENHANCE_DOF__
//#ifdef __DENOISING_ENHANCE__
    //L->denoising_transmission = 0.0f;
//#endif __DENOISING_ENHANCE__
#endif

#ifdef __KERNEL_DEBUG__
	L->debug_data.num_bvh_traversed_nodes = 0;
	L->debug_data.num_bvh_traversed_instances = 0;
	L->debug_data.num_bvh_intersections = 0;
	L->debug_data.num_ray_bounces = 0;
#endif
}

ccl_device_inline void path_radiance_bsdf_bounce(
	KernelGlobals *kg,
	PathRadianceState *L_state,
	ccl_addr_space float3 *throughput,
	BsdfEval *bsdf_eval,
	float bsdf_pdf, int bounce, int bsdf_label)
{
	float inverse_pdf = 1.0f/bsdf_pdf;

//#ifdef __PASSES__
	if(kernel_data.film.use_light_pass) {
		if(bounce == 0 && !(bsdf_label & LABEL_TRANSPARENT)) {
			/* first on directly visible surface */
			float3 value = *throughput*inverse_pdf;

			L_state->diffuse = bsdf_eval->diffuse*value;
			L_state->glossy = bsdf_eval->glossy*value;
			L_state->transmission = bsdf_eval->transmission*value;
			L_state->subsurface = bsdf_eval->subsurface*value;
			L_state->scatter = bsdf_eval->scatter*value;

			*throughput = L_state->diffuse +
			              L_state->glossy +
			              L_state->transmission +
			              L_state->subsurface +
			              L_state->scatter;
			
			L_state->direct = *throughput;
		}
		else {
			/* transparent bounce before first hit, or indirectly visible through BSDF */
			float3 sum = (bsdf_eval_sum(bsdf_eval) + bsdf_eval->transparent) * inverse_pdf;
			*throughput *= sum;
		}
	}
	else
//#endif
	{
		*throughput *= bsdf_eval->diffuse*inverse_pdf;
	}
}

ccl_device_inline void path_radiance_accum_emission(PathRadiance *L,
                                                    ccl_addr_space PathState *state,
                                                    float3 throughput,
                                                    float3 value)
{
#ifdef __SHADOW_TRICKS__
	if(state->flag & PATH_RAY_SHADOW_CATCHER) {
		return;
	}
#endif

//#ifdef __PASSES__
	if(L->use_light_pass) {
        if (state->bounce == 0)
        {

            L->emission += throughput*value;
#ifdef _DEBUG
            float sum = fabsf((L->emission).x) + fabsf((L->emission).y) + fabsf((L->emission).z);
            kernel_assert(isfinite_safe(sum));
#endif
        }
        else if (state->bounce == 1)
        {
            L->direct_emission += throughput*value;
#ifdef _DEBUG
            float sum = fabsf((L->direct_emission).x) + fabsf((L->direct_emission).y) + fabsf((L->direct_emission).z);
            kernel_assert(isfinite_safe(sum));
#endif
        }
        else
        {
kernel_assert(isfinite3_safe(L->indirect));
            L->indirect += throughput*value;
kernel_assert(isfinite3_safe(L->indirect));
        }
	}
	else
//#endif
	{
		L->emission += throughput*value;
#ifdef _DEBUG
        float sum = fabsf((L->emission).x) + fabsf((L->emission).y) + fabsf((L->emission).z);
        kernel_assert(isfinite_safe(sum));
#endif
	}
}

ccl_device_inline void path_radiance_accum_ao(PathRadiance *L,
                                              ccl_addr_space PathState *state,
                                              float3 throughput,
                                              float3 alpha,
                                              float3 bsdf,
                                              float3 ao
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
                                               , float factor
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
                                              )
{
#ifdef __SHADOW_TRICKS__
	if(state->flag & PATH_RAY_STORE_SHADOW_INFO) {
		float3 light = throughput * bsdf;
		L->path_total += light;
		L->path_total_shaded += ao * light;

		if(state->flag & PATH_RAY_SHADOW_CATCHER)
        {
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
//#ifdef __PASSES__
            if (L->use_light_pass) 
            {
                if (state->bounce == 0) {
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
                    //L->ao += alpha*throughput*ao;
                    L->ao += alpha*throughput*interp(ao, make_float3(1.f, 1.f, 1.f), factor);
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
                }
            }
//#endif __PASSES__
//}} robobeg: 2018-03-07: SHADOW ENHANCE
			return;
		}
	}
#endif

//#ifdef __PASSES__
	if(L->use_light_pass) {
		if(state->bounce == 0) {
			/* directly visible lighting */
			L->direct_diffuse += throughput*bsdf*ao;
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
			//L->ao += alpha*throughput*ao;
            L->ao += alpha*throughput*interp(ao, make_float3(1.f, 1.f, 1.f), factor);
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
		}
		else {
			/* indirectly visible lighting after BSDF bounce */
kernel_assert(isfinite3_safe(L->indirect));
			L->indirect += throughput*bsdf*ao;
kernel_assert(isfinite3_safe(L->indirect));
		}
	}
	else
//#endif
	{
		L->emission += throughput*bsdf*ao;
#ifdef _DEBUG
        float sum = fabsf((L->emission).x) + fabsf((L->emission).y) + fabsf((L->emission).z);
        kernel_assert(isfinite_safe(sum));
#endif
	}
}

ccl_device_inline void path_radiance_accum_total_ao(
        PathRadiance *L,
        ccl_addr_space PathState *state,
        float3 throughput,
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        float3 alpha,
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
        float3 bsdf
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        , float factor
//}} robobeg: 2018-04-19, REFLECT AO FACTOR        
        )
{
#ifdef __SHADOW_TRICKS__
	if(state->flag & PATH_RAY_STORE_SHADOW_INFO) {
		L->path_total += throughput * bsdf;
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        if (state->flag & PATH_RAY_SHADOW_CATCHER)
        {
            if (L->use_light_pass)
            {
                if (state->bounce == 0) {
                    L->ao += alpha*throughput*(1.f-factor);
                }
            }
            return;
        }
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
	}
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
#else
//	(void) L;
//	(void) state;
//	(void) throughput;
	(void) bsdf;
#endif
    //#ifdef __PASSES__
    if (L->use_light_pass) {
        if (state->bounce == 0) {
            L->ao += alpha*throughput*(1.f - factor);
        }
    }
//#endif
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
}

ccl_device_inline void path_radiance_accum_light(PathRadiance *L,
                                                 ccl_addr_space PathState *state,
                                                 float3 throughput,
                                                 BsdfEval *bsdf_eval,
                                                 float3 shadow,
                                                 float shadow_fac,
                                                 bool is_lamp)
{
#ifdef __SHADOW_TRICKS__
	if(state->flag & PATH_RAY_STORE_SHADOW_INFO) {
		float3 light = throughput * bsdf_eval->sum_no_mis;
		L->path_total += light;
		L->path_total_shaded += shadow * light;

		if(state->flag & PATH_RAY_SHADOW_CATCHER) {
			return;
		}
	}
#endif

//#ifdef __PASSES__
	if(L->use_light_pass) {
		if(state->bounce == 0) {
			/* directly visible lighting */
			L->direct_diffuse += throughput*bsdf_eval->diffuse*shadow;
			L->direct_glossy += throughput*bsdf_eval->glossy*shadow;
			L->direct_transmission += throughput*bsdf_eval->transmission*shadow;
			L->direct_subsurface += throughput*bsdf_eval->subsurface*shadow;
			L->direct_scatter += throughput*bsdf_eval->scatter*shadow;

			if(is_lamp) {
				L->shadow.x += shadow.x*shadow_fac;
				L->shadow.y += shadow.y*shadow_fac;
				L->shadow.z += shadow.z*shadow_fac;
			}
		}
		else {
			/* indirectly visible lighting after BSDF bounce */
kernel_assert(isfinite3_safe(L->indirect));
			L->indirect += throughput*bsdf_eval_sum(bsdf_eval)*shadow;
kernel_assert(isfinite3_safe(L->indirect));
		}
	}
	else
//#endif
	{
		L->emission += throughput*bsdf_eval->diffuse*shadow;
#ifdef _DEBUG
        float sum = fabsf((L->emission).x) + fabsf((L->emission).y) + fabsf((L->emission).z);
        kernel_assert(isfinite_safe(sum));
#endif
	}
}

ccl_device_inline void path_radiance_accum_total_light(
        PathRadiance *L,
        ccl_addr_space PathState *state,
        float3 throughput,
        const BsdfEval *bsdf_eval)
{
#ifdef __SHADOW_TRICKS__
	if(state->flag & PATH_RAY_STORE_SHADOW_INFO) {
		L->path_total += throughput * bsdf_eval->sum_no_mis;
	}
#else
	(void) L;
	(void) state;
	(void) throughput;
	(void) bsdf_eval;
#endif
}

ccl_device_inline void path_radiance_accum_background(
    KernelGlobals* kg,
    PathRadiance *L,
    ccl_addr_space PathState *state,
    float3 throughput,
    float3 value
//{{ robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
    , ShaderData* sd
//}} robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION    
    )
{
    int path_flag = state->flag;
#ifdef __SHADOW_TRICKS__
    if (path_flag & PATH_RAY_STORE_SHADOW_INFO) {
        L->path_total += throughput * value;
        L->path_total_shaded += throughput * value * L->shadow_transparency;

        if (path_flag & PATH_RAY_SHADOW_CATCHER) {
            return;
        }
    }
#endif

//#ifdef __PASSES__
    if (L->use_light_pass) {
        if (path_flag & PATH_RAY_TRANSPARENT_BACKGROUND)
            L->background += throughput*value;
        else if (state->bounce == 1)
        {
            L->direct_emission += throughput*value;
#ifdef _DEBUG
            float sum = fabsf((L->direct_emission).x) + fabsf((L->direct_emission).y) + fabsf((L->direct_emission).z);
            kernel_assert(isfinite_safe(sum));
#endif
        }
        else
kernel_assert(isfinite3_safe(L->indirect));
            L->indirect += throughput*value;
kernel_assert(isfinite3_safe(L->indirect));
    }
    else
//#endif
    {
        L->emission += throughput*value;
#ifdef _DEBUG
        float sum = fabsf((L->emission).x) + fabsf((L->emission).y) + fabsf((L->emission).z);
        kernel_assert(isfinite_safe(sum));
#endif
    }

#ifdef __DENOISING_FEATURES__
//#ifdef __DENOISING_ENHANCE__
    if (state->denoising_feature_weight > 0.f)
    {
        //if (path_flag & PATH_RAY_DENOISING_COLLECTING_DEPTH)
        //{
        //    if (kernel_data.integrator.clamp_ray_length > 0.f)
        //    {
        //        float denoising_interim_lum = linear_rgb_to_float(state->denoising_interim_weight, kernel_data.integrator.color_weighting);
        //        L->denoising_depth += ensure_finite(state->denoising_feature_weight * kernel_data.integrator.clamp_ray_length * denoising_interim_lum);
        //    }
        //    path_flag &= ~PATH_RAY_DENOISING_COLLECTING_DEPTH;
        //}
        if (path_flag & PATH_RAY_DENOISING_COLLECTING_ALBEDO)
        {
            bool bAddAlbedo = false;

            if (path_flag & PATH_RAY_REFLECT)
            {
                if ((path_flag & (PATH_RAY_GLOSSY | PATH_RAY_SINGULAR)) != 0)
                    bAddAlbedo = true;
            }
            if (path_flag & PATH_RAY_TRANSMIT)
            {
                if ((path_flag & (PATH_RAY_GLOSSY | PATH_RAY_SINGULAR | PATH_RAY_TRANSPARENT)) != 0)
                    bAddAlbedo = true;
            }
            if (path_flag & PATH_RAY_TRANSPARENT_BACKGROUND)
            {
                bAddAlbedo = true;
            }
            if (bAddAlbedo == true )
            {
                L->denoising_albedo += ensure_finite3(state->denoising_feature_weight * value * state->denoising_interim_weight);
            }
        }
        path_flag &= ~(PATH_RAY_DENOISING_COLLECTING_ALBEDO | PATH_RAY_DENOISING_COLLECTING_NORMAL | PATH_RAY_DENOISING_COLLECTING_DEPTH | PATH_RAY_DENOISING_COLLECTING_DOF);
        state->flag = path_flag;
    }
//#else __DENOISING_ENHANCE__
//    L->denoising_albedo += state->denoising_feature_weight * value;
//#endif __DENOISING_ENHANCE__
#endif  /* __DENOISING_FEATURES__ */
}

ccl_device_inline void path_radiance_accum_transparent(
        PathRadiance *L,
        ccl_addr_space PathState *state,
        float3 throughput)
{
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
    //L->transparent += average(throughput);
    L->transparent += throughput;
//}} robobeg: 2018-03-07: SHADOW ENHANCE 
}

#ifdef __SHADOW_TRICKS__
ccl_device_inline void path_radiance_accum_shadowcatcher(
        PathRadiance *L,
        float3 throughput,
        float3 background)
{
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
    //L->shadow_throughput += average(throughput);
    L->shadow_throughput += throughput;
//}} robobeg: 2018-03-07: SHADOW ENHANCE

	L->shadow_background_color += throughput * background;
	L->has_shadow_catcher = 1;
}
#endif

ccl_device_inline void path_radiance_sum_indirect(PathRadiance *L)
{
//#ifdef __PASSES__
	/* this division is a bit ugly, but means we only have to keep track of
	 * only a single throughput further along the path, here we recover just
	 * the indirect path that is not influenced by any particular BSDF type */
	if(L->use_light_pass) {
		L->direct_emission = safe_divide_color(L->direct_emission, L->state.direct);
		L->direct_diffuse += L->state.diffuse*L->direct_emission;
		L->direct_glossy += L->state.glossy*L->direct_emission;
		L->direct_transmission += L->state.transmission*L->direct_emission;
		L->direct_subsurface += L->state.subsurface*L->direct_emission;
		L->direct_scatter += L->state.scatter*L->direct_emission;

kernel_assert(isfinite3_safe(L->indirect));
		L->indirect = safe_divide_color(L->indirect, L->state.direct);
kernel_assert(isfinite3_safe(L->indirect));
		L->indirect_diffuse += L->state.diffuse*L->indirect;
		L->indirect_glossy += L->state.glossy*L->indirect;
		L->indirect_transmission += L->state.transmission*L->indirect;
		L->indirect_subsurface += L->state.subsurface*L->indirect;
		L->indirect_scatter += L->state.scatter*L->indirect;
	}
//#endif
}

ccl_device_inline void path_radiance_reset_indirect(PathRadiance *L)
{
//#ifdef __PASSES__
	if(L->use_light_pass) {
		L->state.diffuse = make_float3(0.0f, 0.0f, 0.0f);
		L->state.glossy = make_float3(0.0f, 0.0f, 0.0f);
		L->state.transmission = make_float3(0.0f, 0.0f, 0.0f);
		L->state.subsurface = make_float3(0.0f, 0.0f, 0.0f);
		L->state.scatter = make_float3(0.0f, 0.0f, 0.0f);

		L->direct_emission = make_float3(0.0f, 0.0f, 0.0f);
		L->indirect = make_float3(0.0f, 0.0f, 0.0f);
	}
//#endif
}

ccl_device_inline void path_radiance_copy_indirect(PathRadiance *L,
                                                   const PathRadiance *L_src)
{
//#ifdef __PASSES__
	if(L->use_light_pass) {
		L->state = L_src->state;

		L->direct_emission = L_src->direct_emission;
#ifdef _DEBUG
        float sum = fabsf((L->direct_emission).x) + fabsf((L->direct_emission).y) + fabsf((L->direct_emission).z);
        kernel_assert(isfinite_safe(sum));
#endif
		L->indirect = L_src->indirect;
kernel_assert(isfinite3_safe(L->indirect));
	}
//#endif
}

#ifdef __SHADOW_TRICKS__
ccl_device_inline void path_radiance_sum_shadowcatcher(KernelGlobals *kg,
                                                       PathRadiance *L,
                                                       float3 *L_sum,
                                                       float *alpha)
{
	/* Calculate current shadow of the path. */
//{{ robobeg: 2018-03-07: SHADOW ENHANCE    
	//float path_total = average(L->path_total);
	//float shadow;

	//if(UNLIKELY(!isfinite_safe(path_total))) {
	//	kernel_assert(!"Non-finite total radiance along the path");
	//	shadow = 0.0f;
	//}
	//else if(path_total == 0.0f) {
	//	shadow = L->shadow_transparency;
	//}
	//else {
	//	float path_total_shaded = average(L->path_total_shaded);
	//	shadow = path_total_shaded / path_total;
	//}
    float3 shadow = make_float3(0, 0, 0);
    if (isfinite_safe(L->path_total.x))
    {
        shadow.x = (L->path_total.x == 0.0f) ? L->shadow_transparency.x : L->path_total_shaded.x / L->path_total.x;
    }
    if (isfinite_safe(L->path_total.y))
    {
        shadow.y = (L->path_total.y == 0.0f) ? L->shadow_transparency.y : L->path_total_shaded.y / L->path_total.y;
    }
    if (isfinite_safe(L->path_total.z))
    {
        shadow.z = (L->path_total.z == 0.0f) ? L->shadow_transparency.z : L->path_total_shaded.z / L->path_total.z;
    }
//}} robobeg: 2018-03-07: SHADOW ENHANCE    

	/* Calculate final light sum and transparency for shadow catcher object. */
	if(kernel_data.background.transparent) 
    {
//{{ robobeg: 2018-03-07: SHADOW ENHANCE  
		//*alpha -= L->shadow_throughput * shadow;
        *alpha -= linear_rgb_to_gray(L->shadow_throughput * shadow);
//}} robobeg: 2018-03-07: SHADOW ENHANCE  
	}
	else {
		L->shadow_background_color *= shadow;
		*L_sum += L->shadow_background_color;
	}
}
#endif

ccl_device_inline float3 path_radiance_clamp_and_sum(KernelGlobals *kg, PathRadiance *L, float *alpha)
{
	float3 L_sum;
	/* Light Passes are used */
//#ifdef __PASSES__
	float3 L_direct, L_indirect;
	float clamp_direct = kernel_data.integrator.sample_clamp_direct;
	float clamp_indirect = kernel_data.integrator.sample_clamp_indirect;
	if(L->use_light_pass) {
		path_radiance_sum_indirect(L);

		L_direct = L->direct_diffuse + L->direct_glossy + L->direct_transmission + L->direct_subsurface + L->direct_scatter + L->emission;
		L_indirect = L->indirect_diffuse + L->indirect_glossy + L->indirect_transmission + L->indirect_subsurface + L->indirect_scatter;

		if(!kernel_data.background.transparent)
			L_direct += L->background;

		L_sum = L_direct + L_indirect;
		float sum = fabsf((L_sum).x) + fabsf((L_sum).y) + fabsf((L_sum).z);

		/* Reject invalid value */
		if(!isfinite_safe(sum)) {
			kernel_assert(!"Non-finite sum in path_radiance_clamp_and_sum!");
			L_sum = make_float3(0.0f, 0.0f, 0.0f);

			L->direct_diffuse = make_float3(0.0f, 0.0f, 0.0f);
			L->direct_glossy = make_float3(0.0f, 0.0f, 0.0f);
			L->direct_transmission = make_float3(0.0f, 0.0f, 0.0f);
			L->direct_subsurface = make_float3(0.0f, 0.0f, 0.0f);
			L->direct_scatter = make_float3(0.0f, 0.0f, 0.0f);

			L->indirect_diffuse = make_float3(0.0f, 0.0f, 0.0f);
			L->indirect_glossy = make_float3(0.0f, 0.0f, 0.0f);
			L->indirect_transmission = make_float3(0.0f, 0.0f, 0.0f);
			L->indirect_subsurface = make_float3(0.0f, 0.0f, 0.0f);
			L->indirect_scatter = make_float3(0.0f, 0.0f, 0.0f);

			L->emission = make_float3(0.0f, 0.0f, 0.0f);
		}

		/* Clamp direct and indirect samples */
#ifdef __CLAMP_SAMPLE__
		else if(sum > clamp_direct || sum > clamp_indirect) {
			float scale;

			/* Direct */
			float sum_direct = fabsf(L_direct.x) + fabsf(L_direct.y) + fabsf(L_direct.z);
			if(sum_direct > clamp_direct) {
				scale = clamp_direct/sum_direct;
				L_direct *= scale;

				L->direct_diffuse *= scale;
				L->direct_glossy *= scale;
				L->direct_transmission *= scale;
				L->direct_subsurface *= scale;
				L->direct_scatter *= scale;
				L->emission *= scale;
				L->background *= scale;
			}

			/* Indirect */
			float sum_indirect = fabsf(L_indirect.x) + fabsf(L_indirect.y) + fabsf(L_indirect.z);
			if(sum_indirect > clamp_indirect) {
				scale = clamp_indirect/sum_indirect;
				L_indirect *= scale;

				L->indirect_diffuse *= scale;
				L->indirect_glossy *= scale;
				L->indirect_transmission *= scale;
				L->indirect_subsurface *= scale;
				L->indirect_scatter *= scale;
			}

			/* Sum again, after clamping */
			L_sum = L_direct + L_indirect;
		}
#endif
	}

	/* No Light Passes */
	else
//#endif
	{
		L_sum = L->emission;

		/* Reject invalid value */
		float sum = fabsf((L_sum).x) + fabsf((L_sum).y) + fabsf((L_sum).z);
		if(!isfinite_safe(sum)) {
			kernel_assert(!"Non-finite final sum in path_radiance_clamp_and_sum!");
			L_sum = make_float3(0.0f, 0.0f, 0.0f);
		}
	}

	/* Compute alpha. */
//{{ robobeg: 2018-03-07: SHADOW ENHANCE
    //*alpha = 1.0f - L->transparent;
    *alpha = saturate(1.0f - linear_rgb_to_gray(L->transparent));
//}} robobeg: 2018-03-07: SHADOW ENHANCE

	/* Add shadow catcher contributions. */
#ifdef __SHADOW_TRICKS__
	if(L->has_shadow_catcher) {
		path_radiance_sum_shadowcatcher(kg, L, &L_sum, alpha);
	}
#endif  /* __SHADOW_TRICKS__ */

	return L_sum;
}

ccl_device_inline void path_radiance_split_denoising(KernelGlobals *kg, PathRadiance *L, float3 *noisy, float3 *clean)
{
//#ifdef __PASSES__
	kernel_assert(L->use_light_pass);

//{{ robobeg : 2018-01-15
	//*clean = L->emission + L->background;
	//*noisy = L->direct_scatter + L->indirect_scatter;
    *clean = make_float3(0, 0, 0);
    *noisy = make_float3(0, 0, 0);
//}} robobeg : 2018-01-15

//{{ robobeg: 2018-01-15
//#  define ADD_COMPONENT(flag, component)     \
//	if(kernel_data.film.denoising_flags & flag) \
//		*clean += component;                 \
//	else                                     \
//		*noisy += component;
//
//	ADD_COMPONENT(DENOISING_CLEAN_DIFFUSE_DIR,      L->direct_diffuse);
//	ADD_COMPONENT(DENOISING_CLEAN_DIFFUSE_IND,      L->indirect_diffuse);
//	ADD_COMPONENT(DENOISING_CLEAN_GLOSSY_DIR,       L->direct_glossy);
//	ADD_COMPONENT(DENOISING_CLEAN_GLOSSY_IND,       L->indirect_glossy);
//	ADD_COMPONENT(DENOISING_CLEAN_TRANSMISSION_DIR, L->direct_transmission);
//	ADD_COMPONENT(DENOISING_CLEAN_TRANSMISSION_IND, L->indirect_transmission);
//	ADD_COMPONENT(DENOISING_CLEAN_SUBSURFACE_DIR,   L->direct_subsurface);
//	ADD_COMPONENT(DENOISING_CLEAN_SUBSURFACE_IND,   L->indirect_subsurface);

#  define ADD_COMPONENT(flag, component)     \
	if(kernel_data.film.denoising_flags & flag) \
		*noisy += component;                 \
    	else                                     \
		*clean += component;

    ADD_COMPONENT(DENOISING_DIFFUSE_DIR, L->direct_diffuse);
    ADD_COMPONENT(DENOISING_DIFFUSE_IND, L->indirect_diffuse);
    ADD_COMPONENT(DENOISING_GLOSSY_DIR, L->direct_glossy);
    ADD_COMPONENT(DENOISING_GLOSSY_IND, L->indirect_glossy);
    ADD_COMPONENT(DENOISING_TRANSMISSION_DIR, L->direct_transmission);
    ADD_COMPONENT(DENOISING_TRANSMISSION_IND, L->indirect_transmission);
    ADD_COMPONENT(DENOISING_SUBSURFACE_DIR, L->direct_subsurface);
    ADD_COMPONENT(DENOISING_SUBSURFACE_IND, L->indirect_subsurface);
    ADD_COMPONENT(DENOISING_SCATTER_DIR, L->direct_scatter);
    ADD_COMPONENT(DENOISING_SCATTER_IND, L->indirect_scatter);
    ADD_COMPONENT(DENOISING_EMISSION, L->emission);
//{{ robobeg: 2018-08-06
    if (!kernel_data.background.transparent)
    {
        ADD_COMPONENT(DENOISING_BACKGROUND, L->background);
    }
//}} robobeg: 2018-08-06
    //}} robobeg : 2018-01-15
#  undef ADD_COMPONENT
//}} robobeg: 2018-01-15
//#else
//	*noisy = L->emission;
//	*clean = make_float3(0.0f, 0.0f, 0.0f);
//#endif

#ifdef __SHADOW_TRICKS__
	if(L->has_shadow_catcher) {
		*noisy += L->shadow_background_color;
	}
#endif

	*noisy = ensure_finite3(*noisy);
	*clean = ensure_finite3(*clean);
}

ccl_device_inline void path_radiance_accum_sample(PathRadiance *L, PathRadiance *L_sample)
{
#ifdef __SPLIT_KERNEL__
#  define safe_float3_add(f, v) \
	do { \
		ccl_global float *p = (ccl_global float*)(&(f)); \
		atomic_add_and_fetch_float(p+0, (v).x); \
		atomic_add_and_fetch_float(p+1, (v).y); \
		atomic_add_and_fetch_float(p+2, (v).z); \
	} while(0)
#  define safe_float_add(f, v) \
		atomic_add_and_fetch_float(&(f), (v))
#else
#  define safe_float3_add(f, v) (f) += (v)
#  define safe_float_add(f, v) (f) += (v)
#endif  /* __SPLIT_KERNEL__ */

//#ifdef __PASSES__
	safe_float3_add(L->direct_diffuse, L_sample->direct_diffuse);
	safe_float3_add(L->direct_glossy, L_sample->direct_glossy);
	safe_float3_add(L->direct_transmission, L_sample->direct_transmission);
	safe_float3_add(L->direct_subsurface, L_sample->direct_subsurface);
	safe_float3_add(L->direct_scatter, L_sample->direct_scatter);

	safe_float3_add(L->indirect_diffuse, L_sample->indirect_diffuse);
	safe_float3_add(L->indirect_glossy, L_sample->indirect_glossy);
	safe_float3_add(L->indirect_transmission, L_sample->indirect_transmission);
	safe_float3_add(L->indirect_subsurface, L_sample->indirect_subsurface);
	safe_float3_add(L->indirect_scatter, L_sample->indirect_scatter);

	safe_float3_add(L->background, L_sample->background);
	safe_float3_add(L->ao, L_sample->ao);
	safe_float3_add(L->shadow, L_sample->shadow);
	safe_float_add(L->mist, L_sample->mist);
//#endif  /* __PASSES__ */
	safe_float3_add(L->emission, L_sample->emission);

#undef safe_float_add
#undef safe_float3_add
}

CCL_NAMESPACE_END

#endif