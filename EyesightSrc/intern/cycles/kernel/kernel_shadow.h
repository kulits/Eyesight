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

#ifdef __VOLUME__
//typedef struct 
////{{ robobeg: 2018-08-14
//ccl_align(16)
////}} robobeg: 2018-08-14
//VolumeState {
//#  ifdef __SPLIT_KERNEL__
//#  else
//	PathState ps;
//#  endif
//} VolumeState;

/* Get PathState ready for use for volume stack evaluation. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//#  ifdef __SPLIT_KERNEL__
ccl_addr_space
//#  endif
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
ccl_device_inline PathState *shadow_blocked_volume_path_state(
        KernelGlobals *kg,
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        //VolumeState *volume_state,
        ccl_addr_space PathState* ps,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        ccl_addr_space PathState *state,
        ShaderData *sd,
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        //Ray *ray
        bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        )
{
#  ifdef __SPLIT_KERNEL__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
	//ccl_addr_space PathState *ps =
    ps = 
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
	        &kernel_split_state.state_shadow[ccl_global_id(1) * ccl_global_size(0) + ccl_global_id(0)];
//#  else
//	PathState *ps = &volume_state->ps;
#  endif
	*ps = *state;
	/* We are checking for shadow on the "other" side of the surface, so need
	 * to discard volume we are currently at.
	 */
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
	//if(dot(sd->Ng, ray->D) < 0.0f) {
    if (bLightTransmission) {
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT

		kernel_volume_stack_enter_exit(kg, sd, ps->volume_stack);
	}
	return ps;
}
#endif  /* __VOLUME__ */

/* Attenuate throughput accordingly to the given intersection event.
 * Returns true if the throughput is zero and traversal can be aborted.
 */
ccl_device_forceinline bool shadow_handle_transparent_isect(
        KernelGlobals *kg,
        ShaderData *shadow_sd,
        ccl_addr_space PathState *state,
#    ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        //ccl_addr_space struct PathState *volume_state,
        ccl_addr_space PathState *volume_state,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
#    endif
        Intersection *isect,
        Ray *ray,
        float3 *throughput)
{
#ifdef __VOLUME__
	/* Attenuation between last surface and next surface. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    {
        VolumeStack tmp = volume_state->volume_stack[0];
        //if(volume_state->volume_stack[0].shader != SHADER_NONE) 
        if (tmp.shader != SHADER_NONE)
            //}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        {
            Ray segment_ray = *ray;
            segment_ray.t = isect->t;
            kernel_volume_shadow(kg,
                shadow_sd,
                volume_state,
                &segment_ray,
                throughput);
        }
    }
#endif
	/* Setup shader data at surface. */
	shader_setup_from_ray(kg, shadow_sd, isect, ray);
	/* Attenuation from transparent surface. */
	if(!(shadow_sd->flag & SD_HAS_ONLY_VOLUME)) {
		path_state_modify_bounce(state, true);
		shader_eval_surface(kg,
		                    shadow_sd,
		                    state,
		                    PATH_RAY_SHADOW);
		path_state_modify_bounce(state, false);
		*throughput *= shader_bsdf_transparency(kg, shadow_sd);
	}
	/* Stop if all light is blocked. */
	if(is_zero(*throughput)) {
		return true;
	}
#ifdef __VOLUME__
	/* Exit/enter volume. */
	kernel_volume_stack_enter_exit(kg, shadow_sd, volume_state->volume_stack);
#endif
	return false;
}

//{{ robobeg: 2019-10-16
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
ccl_device_inline int scene_intersect_terminator_refine(KernelGlobals *kg,
            Ray *ray,
            const uint visibility,
            Intersection *isect,
            uint *lcg_state,
            float difl,
            float extmax,
            int object_for_terminator_refine,
            ShaderData *shadow_sd,
            bool force_instance_transform)
{
    if (object_for_terminator_refine == OBJECT_NONE || shadow_sd == NULL)
    {
        return scene_intersect(kg,
            *ray,
            visibility,
            isect,
            lcg_state,
            difl, extmax, OBJECT_NONE, force_instance_transform);
    }
    else
    {
        float3 rayStart = ray->P;
        float fTray = ray->t;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        int src_object = ray->src_object;
        int src_prim = ray->src_prim;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        int blocked = scene_intersect(kg,
            *ray,
            visibility,
            isect,
            lcg_state,
            difl, extmax, (visibility&PATH_RAY_SHADOW_OPAQUE) ? object_for_terminator_refine : OBJECT_NONE, force_instance_transform);
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        //if (blocked == 0 || blocked == 2 || isect->prim == PRIM_NONE)
        if (blocked == 0 || blocked == 2 || isect->prim_index == PRIM_INDEX_NONE)
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
            return blocked;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        //int object = (isect->object == OBJECT_NONE) ? kernel_tex_fetch(__prim_object, isect->prim) : isect->object;
        int object = isect->fobject;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (object != object_for_terminator_refine )
            return blocked;
        shader_setup_from_ray(kg, shadow_sd, isect, ray);
        //if (((sd_for_terminator_refine->flag&SD_BACKFACING) ^ (shadow_sd->flag&SD_BACKFACING)) == 0)
        //    goto out;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        float3 f3PAdvance = (shadow_sd->object_flag & SD_OBJECT_OFFSETS_BOUNCING_RAY) 
            ? ray_offset(shadow_sd->P, -shadow_sd->Ng) : shadow_sd->P;
        float fTadvance = dot(f3PAdvance - rayStart, ray->D);
        if (fTray <= fTadvance)
            return false;
        ray->P = f3PAdvance;
        if (fTray < FLT_MAX)
            ray->t = fTray - fTadvance;
        ray->src_object = shadow_sd->object;
        ray->src_prim = shadow_sd->prim;
        blocked = scene_intersect(kg,
            *ray,
            visibility,
            isect,
            NULL,
            0.0f, 0.0f, OBJECT_NONE, force_instance_transform);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        ray->P = rayStart;
        ray->t = fTray;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        ray->src_object = src_object;
        ray->src_prim = src_prim;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (blocked != 0 )
        {
            isect->t += fTadvance;
        }
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        return blocked;
    }
}

//}} robobeg: 2019-10-16

/* Special version which only handles opaque shadows. */
ccl_device bool shadow_blocked_opaque(KernelGlobals *kg,
                                      ShaderData *shadow_sd,
                                      ccl_addr_space PathState *state,
                                      const uint visibility,
                                      Ray *ray,
                                      Intersection *isect,
                                      float3 *shadow
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                      , ShaderData *sd_for_terminator_refine
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                      
                                      )
{
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
	//const bool blocked = scene_intersect(kg,
	//                                     *ray,
	//                                     visibility & PATH_RAY_SHADOW_OPAQUE,
	//                                     isect,
	//                                     NULL,
	//                                     0.0f, 0.0f);
    bool blocked = scene_intersect_terminator_refine(kg, ray, visibility & PATH_RAY_SHADOW_OPAQUE, isect, NULL, 0.f, 0.f
        , (sd_for_terminator_refine == NULL) ? OBJECT_NONE : sd_for_terminator_refine->object
        , (sd_for_terminator_refine == NULL) ? NULL : shadow_sd
        , false) != 0;
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
#ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    VolumeStack tmp = state->volume_stack[0];
	//if(!blocked && state->volume_stack[0].shader != SHADER_NONE) 
    if (!blocked && tmp.shader != SHADER_NONE)
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    {
		/* Apply attenuation from current volume shader. */
		kernel_volume_shadow(kg, shadow_sd, state, ray, shadow);
	}
#endif
	return blocked;
}

#ifdef __TRANSPARENT_SHADOWS__
#  ifdef __SHADOW_RECORD_ALL__
/* Shadow function to compute how much light is blocked,
 *
 * We trace a single ray. If it hits any opaque surface, or more than a given
 * number of transparent surfaces is hit, then we consider the geometry to be
 * entirely blocked. If not, all transparent surfaces will be recorded and we
 * will shade them one by one to determine how much light is blocked. This all
 * happens in one scene intersection function.
 *
 * Recording all hits works well in some cases but may be slower in others. If
 * we have many semi-transparent hairs, one intersection may be faster because
 * you'd be reinteresecting the same hairs a lot with each step otherwise. If
 * however there is mostly binary transparency then we may be recording many
 * unnecessary intersections when one of the first surfaces blocks all light.
 *
 * From tests in real scenes it seems the performance loss is either minimal,
 * or there is a performance increase anyway due to avoiding the need to send
 * two rays with transparent shadows.
 *
 * On CPU it'll handle all transparent bounces (by allocating storage for
 * intersections when they don't fit into the stack storage).
 *
 * On GPU it'll only handle SHADOW_STACK_MAX_HITS-1 intersections, so this
 * is something to be kept an eye on.
 */

#    define SHADOW_STACK_MAX_HITS 64

/* Actual logic with traversal loop implementation which is free from device
 * specific tweaks.
 *
 * Note that hits array should be as big as max_hits+1.
 */
ccl_device bool shadow_blocked_transparent_all_loop(KernelGlobals *kg,
                                                    ShaderData *sd,
                                                    ShaderData *shadow_sd,
                                                    ccl_addr_space PathState *state,
                                                    const uint visibility,
                                                    Ray *ray,
                                                    Intersection *hits,
                                                    uint max_hits,
                                                    float3 *shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
                                                    , ccl_addr_space PathState *volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS      
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                    , bool bTerminatorRefine
                                                    , bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                    )
{
	/* Intersect to find an opaque surface, or record all transparent
	 * surface hits.
	 */
    uint num_hits = 0;
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
	//const bool blocked = scene_intersect_shadow_all(kg,
	//                                                ray,
	//                                                hits,
	//                                                visibility,
	//                                                max_hits,
	//                                                &num_hits);
    const int si_result = scene_intersect_shadow_all(kg, ray, hits, visibility, max_hits, &num_hits, (bTerminatorRefine == true) ? sd->object : OBJECT_NONE);
    bool blocked = si_result == SCENE_INTERSECT_SHADOW_ALL_BLOCK || si_result == SCENE_INTERSECT_SHADOW_ALL_MAX_HITS;
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT

//#    ifdef __VOLUME__
//#  ifndef __SPLIT_KERNEL__
//	VolumeState volume_state;
//#endif 
//#    endif
	/* If no opaque surface found but we did find transparent hits,
	 * shade them.
	 */
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
    Intersection *isect = hits;
    if (!blocked && num_hits > 0)
    {
        sort_intersections(hits, num_hits);
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        //assert(isect->prim != PRIM_NONE);
        assert(isect->prim_index != PRIM_INDEX_NONE);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (si_result == SCENE_INTERSECT_SHADOW_ALL_BLOCK_TERMINATOR_CHECK)
        {
            if (isect->t < hits[num_hits].t)
                blocked = true;
        }
        else if (si_result == SCENE_INTERSECT_SHADOW_ALL_NO_BLOCK_TERMINATOR_CHECK)
        {
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
            //int object = (isect->object == OBJECT_NONE) ? kernel_tex_fetch(__prim_object, isect->prim) : isect->object;
            int object = isect->fobject;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
            if (object == sd->object)
            {
                isect++;
                num_hits--;
            }
        }
        if (num_hits > max_hits)
            blocked = true;
    }
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
	if(!blocked && num_hits > 0) 
    {
		float3 throughput = make_float3(1.0f, 1.0f, 1.0f);
		float3 Pend = ray->P + ray->D*ray->t;
		float last_t = 0.0f;
		int bounce = state->transparent_bounce;
#    ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//#      ifdef __SPLIT_KERNEL__
		ccl_addr_space
//#      endif
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		PathState *ps = shadow_blocked_volume_path_state(kg,
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 volume_state,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 state,
		                                                 sd,
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		                                               //ray);
                                                   bLightTransmission );
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
#    endif
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		//sort_intersections(hits, num_hits);
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		for(int hit = 0; hit < num_hits; hit++, isect++) {
			/* Adjust intersection distance for moving ray forward. */
			float new_t = isect->t;
			isect->t -= last_t;
			/* Skip hit if we did not move forward, step by step raytracing
			 * would have skipped it as well then.
			 */
			if(last_t == new_t) {
				continue;
			}
			last_t = new_t;
			/* Attenuate the throughput. */
			if(shadow_handle_transparent_isect(kg,
			                                   shadow_sd,
			                                   state,
#ifdef __VOLUME__
			                                   ps,
#endif
			                                   isect,
			                                   ray,
			                                   &throughput))
			{
kernel_assert(isfinite3_safe(throughput));
				return true;
			}
			/* Move ray forward. */
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
            // offset ·ÎÁ÷
            ray->P = shadow_sd->P;
            ray->src_object = shadow_sd->object;
            ray->src_prim = shadow_sd->prim;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
			if(ray->t != FLT_MAX) {
				ray->D = normalize_len(Pend - ray->P, &ray->t);
			}
			bounce++;
		}
#    ifdef __VOLUME__
		/* Attenuation for last line segment towards light. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        VolumeStack tmp = ps->volume_stack[0];
		//if(ps->volume_stack[0].shader != SHADER_NONE) 
        if (tmp.shader != SHADER_NONE)
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        {
			kernel_volume_shadow(kg, shadow_sd, ps, ray, &throughput);
kernel_assert(isfinite3_safe(throughput));
		}
#    endif
		*shadow = throughput;
		return is_zero(throughput);
	}
#    ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    ccl_addr_space VolumeStack *stack_begin = &state->volume_stack[0];
	//if(!blocked && state->volume_stack[0].shader != SHADER_NONE) 

    if (!blocked && stack_begin->shader != SHADER_NONE)
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    {
		/* Apply attenuation from current volume shader. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//#      ifdef __SPLIT_KERNEL__
		ccl_addr_space
//#      endif
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		PathState *ps = shadow_blocked_volume_path_state(kg,
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 volume_state,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 state,
		                                                 sd,
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		                                                 //ray);
                                                         bLightTransmission);
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		kernel_volume_shadow(kg, shadow_sd, ps, ray, shadow);
	}
#    endif
	return blocked;
}

/* Here we do all device specific trickery before invoking actual traversal
 * loop to help readability of the actual logic.
 */
ccl_device bool shadow_blocked_transparent_all(KernelGlobals *kg,
                                               ShaderData *sd,
                                               ShaderData *shadow_sd,
                                               ccl_addr_space PathState *state,
                                               const uint visibility,
                                               Ray *ray,
                                               uint max_hits,
                                               float3 *shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS     
                                                , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS           
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                , bool bTerminatorRefine
                                                , bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                               )
{
#    ifdef __SPLIT_KERNEL__
	Intersection hits_[SHADOW_STACK_MAX_HITS];
	Intersection *hits = &hits_[0];
#    elif defined(__KERNEL_CUDA__)
	Intersection *hits = kg->hits_stack;
#    else
	Intersection hits_stack[SHADOW_STACK_MAX_HITS];
	Intersection *hits = hits_stack;
#    endif
#    ifndef __KERNEL_GPU__
	/* Prefer to use stack but use dynamic allocation if too deep max hits
	 * we need max_hits + 1 storage space due to the logic in
	 * scene_intersect_shadow_all which will first store and then check if
	 * the limit is exceeded.
	 *
	 * Ignore this on GPU because of slow/unavailable malloc().
	 */
	if(max_hits + 1 > SHADOW_STACK_MAX_HITS) {
		if(kg->transparent_shadow_intersections == NULL) {
			const int transparent_max_bounce = kernel_data.integrator.transparent_max_bounce;
			kg->transparent_shadow_intersections =
				(Intersection*)malloc(sizeof(Intersection)*(transparent_max_bounce + 1));
		}
		hits = kg->transparent_shadow_intersections;
	}
#    endif  /* __KERNEL_GPU__ */
	/* Invoke actual traversal. */

	return shadow_blocked_transparent_all_loop(kg,
	                                           sd,
	                                           shadow_sd,
	                                           state,
	                                           visibility,
	                                           ray,
	                                           hits,
	                                           max_hits,
	                                           shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
                                               , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS   
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                , bTerminatorRefine
                                                , bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                               );
}
#  endif  /* __SHADOW_RECORD_ALL__ */

#  if defined(__KERNEL_GPU__) || !defined(__SHADOW_RECORD_ALL__)
/* Shadow function to compute how much light is blocked,
 *
 * Here we raytrace from one transparent surface to the next step by step.
 * To minimize overhead in cases where we don't need transparent shadows, we
 * first trace a regular shadow ray. We check if the hit primitive was
 * potentially transparent, and only in that case start marching. this gives
 * one extra ray cast for the cases were we do want transparency.
 */

/* This function is only implementing device-independent traversal logic
 * which requires some precalculation done.
 */
ccl_device bool shadow_blocked_transparent_stepped_loop(
        KernelGlobals *kg,
        ShaderData *sd,
        ShaderData *shadow_sd,
        ccl_addr_space PathState *state,
        const uint visibility,
        Ray *ray,
        Intersection *isect,
        const bool blocked,
        const bool is_transparent_isect,
        float3 *shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS            
        , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIAL       
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        , bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        )
{
//#    ifdef __VOLUME__
//#  ifndef __SPLIT_KERNEL__
//	VolumeState volume_state;
//#endif 
//#    endif
	if(blocked && is_transparent_isect) {
		float3 throughput = make_float3(1.0f, 1.0f, 1.0f);
		float3 Pend = ray->P + ray->D*ray->t;
		int bounce = state->transparent_bounce;
#    ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//#      ifdef __SPLIT_KERNEL__
		ccl_addr_space
//#      endif
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		PathState *ps = shadow_blocked_volume_path_state(kg,
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS  
                                                        volume_state,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIAL 
		                                                 state,
		                                                 sd,
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		                                                 //ray);
                                                         bLightTransmission);
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
#    endif
		for(;;) {
			if(bounce >= kernel_data.integrator.transparent_max_bounce) {
				return true;
			}
			if(scene_intersect(kg,
			                    *ray,
			                    visibility & PATH_RAY_SHADOW_TRANSPARENT,
			                    isect,
			                    NULL,
			                    0.0f, 0.0f
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                
                                , OBJECT_NONE
                                , true
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                
                                ) == 0)
			{
				break;
			}
			if(!shader_transparent_shadow(kg, isect)) {
				return true;
			}
			/* Attenuate the throughput. */
			if(shadow_handle_transparent_isect(kg,
			                                   shadow_sd,
			                                   state,
#ifdef __VOLUME__
			                                   ps,
#endif
			                                   isect,
			                                   ray,
			                                   &throughput))
			{
				return true;
			}
			/* Move ray forward. */
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
            if (shadow_sd->object_flag & SD_OBJECT_OFFSETS_BOUNCING_RAY)
			    ray->P = ray_offset(shadow_sd->P, -shadow_sd->Ng);
            else
                ray->P = shadow_sd->P;
            ray->src_prim = shadow_sd->prim;
            ray->src_object = shadow_sd->object;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
			if(ray->t != FLT_MAX) {
				ray->D = normalize_len(Pend - ray->P, &ray->t);
			}
			bounce++;
		}
#    ifdef __VOLUME__
		/* Attenuation for last line segment towards light. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        VolumeStack tmp = ps->volume_stack[0];
		//if(ps->volume_stack[0].shader != SHADER_NONE) 
        if(tmp.shader != SHADER_NONE) 
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        {
			kernel_volume_shadow(kg, shadow_sd, ps, ray, &throughput);
		}
#    endif
		*shadow *= throughput;
		return is_zero(throughput);
	}
#    ifdef __VOLUME__
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    VolumeStack tmp = state->volume_stack[0];
	//if(!blocked && state->volume_stack[0].shader != SHADER_NONE) 
    if(!blocked && tmp.shader != SHADER_NONE) 
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    {
		/* Apply attenuation from current volume shader. */
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//#      ifdef __SPLIT_KERNEL__
		ccl_addr_space
//#      endif
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		PathState *ps = shadow_blocked_volume_path_state(kg,
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 volume_state,
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		                                                 state,
		                                                 sd,
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                         //ray);
                                                         bLightTransmission);
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
		kernel_volume_shadow(kg, shadow_sd, ps, ray, shadow);
	}
#    endif
	return blocked;
}

ccl_device bool shadow_blocked_transparent_stepped(
        KernelGlobals *kg,
        ShaderData *sd,
        ShaderData *shadow_sd,
        ccl_addr_space PathState *state,
        const uint visibility,
        Ray *ray,
        Intersection *isect,
        float3 *shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        , bool bTerminatorRefine
        , bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        )
{

//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
//	bool blocked = scene_intersect(kg,
//	                               *ray,
//	                               visibility & PATH_RAY_SHADOW_OPAQUE,
//	                               isect,
//	                               NULL,
//	                               0.0f, 0.0f
////{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                
//                                   , OBJECT_NONE
////}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                     
//                                   );
    bool blocked = scene_intersect_terminator_refine(kg, ray, visibility & PATH_RAY_SHADOW_OPAQUE, isect, NULL, 0.f, 0.f
        , (bTerminatorRefine == true) ? sd->object : OBJECT_NONE
        , (bTerminatorRefine == true) ? shadow_sd : NULL
        , false) != 0;
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
	bool is_transparent_isect = blocked
		? shader_transparent_shadow(kg, isect)
		: false;
	return shadow_blocked_transparent_stepped_loop(kg,
	                                               sd,
	                                               shadow_sd,
	                                               state,
	                                               visibility,
	                                               ray,
	                                               isect,
	                                               blocked,
	                                               is_transparent_isect,
	                                               shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
                                                    , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                    , bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                   );
}

#  endif  /* __KERNEL_GPU__ || !__SHADOW_RECORD_ALL__ */
#endif /* __TRANSPARENT_SHADOWS__ */

ccl_device_inline bool shadow_blocked(KernelGlobals *kg,
                                      ShaderData *sd,
                                      ShaderData *shadow_sd,
                                      ccl_addr_space PathState *state,
                                      Ray *ray_input,
                                      float3 *shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS            
                                      , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                      , bool bTerminatorRefine
                                      , bool bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                      )
{
	Ray *ray = ray_input;
	Intersection isect;
	/* Some common early checks. */
	*shadow = make_float3(1.0f, 1.0f, 1.0f);
	if(ray->t == 0.0f) {
		return false;
	}
#ifdef __SHADOW_TRICKS__
	const uint visibility = (state->flag & PATH_RAY_SHADOW_CATCHER)
		? PATH_RAY_SHADOW_NON_CATCHER
		: PATH_RAY_SHADOW;
#else
	const uint visibility = PATH_RAY_SHADOW;
#endif
	/* Do actual shadow shading. */
	/* First of all, we check if integrator requires transparent shadows.
	 * if not, we use simplest and fastest ever way to calculate occlusion.
	 */
#ifdef __TRANSPARENT_SHADOWS__
	if(!kernel_data.integrator.transparent_shadows)
#endif
	{
//{{ robobeg: 2018-03-11, DEBUG
		//return shadow_blocked_opaque(kg,
		//                             shadow_sd,
		//                             state,
		//                             visibility,
		//                             ray,
		//                             &isect,
		//                             shadow);

        bool bRet = shadow_blocked_opaque(kg,
            shadow_sd,
            state,
            visibility,
            ray,
            &isect,
            shadow
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
            , (bTerminatorRefine == true ) ? sd : NULL
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
            );
        kernel_assert(isfinite3_safe(*shadow));
        return bRet;

//}} robobeg: 2018-03-11, DEBUG 
	}
#ifdef __TRANSPARENT_SHADOWS__
#  ifdef __SHADOW_RECORD_ALL__
	/* For the transparent shadows we try to use record-all logic on the
	 * devices which supports this.
	 */
	const int transparent_max_bounce = kernel_data.integrator.transparent_max_bounce;
	/* Check transparent bounces here, for volume scatter which can do
	 * lighting before surface path termination is checked.
	 */
	if(state->transparent_bounce >= transparent_max_bounce) {
		return true;
	}
	const uint max_hits = transparent_max_bounce - state->transparent_bounce - 1;
#    ifdef __KERNEL_GPU__
    {
	    /* On GPU we do trickey with tracing opaque ray first, this avoids speed
	     * regressions in some files.
	     *
	     * TODO(sergey): Check why using record-all behavior causes slowdown in such
	     * cases. Could that be caused by a higher spill pressure?
	     */
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT        
	    //const bool blocked = scene_intersect(kg,
	    //                                     *ray,
	    //                                     visibility & PATH_RAY_SHADOW_OPAQUE,
	    //                                     &isect,
	    //                                     NULL,
	    //                                     0.0f, 0.0f
     //                                        );

        const bool blocked = scene_intersect_terminator_refine(kg,
            ray,
            visibility & PATH_RAY_SHADOW_OPAQUE,
            &isect,
            NULL, 0.0f, 0.0f
            , (bTerminatorRefine == true) ? sd->object : OBJECT_NONE
            , (bTerminatorRefine == true ) ? shadow_sd : NULL
            , false) != 0;

//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                          
	    const bool is_transparent_isect = blocked
	            ? shader_transparent_shadow(kg, &isect)
	            : false;
	    if(!blocked || !is_transparent_isect ||
	       max_hits + 1 >= SHADOW_STACK_MAX_HITS)
	    {
		    return shadow_blocked_transparent_stepped_loop(kg,
		                                                   sd,
		                                                   shadow_sd,
		                                                   state,
		                                                   visibility,
		                                                   ray,
		                                                   &isect,
		                                                   blocked,
		                                                   is_transparent_isect,
		                                                   shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS  
                                                            , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS              
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                            , bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                                           );
	    }
    }
#    endif  /* __KERNEL_GPU__ */

//{{ robobeg: 2018-03-11, DEBUG

	//return shadow_blocked_transparent_all(kg,
	//                                      sd,
	//                                      shadow_sd,
	//                                      state,
	//                                      visibility,
	//                                      ray,
	//                                      max_hits,
	//                                      shadow);

    bool bRet = shadow_blocked_transparent_all(kg,
        sd,
        shadow_sd,
        state,
        visibility,
        ray,
        max_hits,
        shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS  
        , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS     
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        , bTerminatorRefine
        , bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        );
    kernel_assert(isfinite3_safe(*shadow));
    return bRet;

//}} robobeg: 2018-03-11, DEBUG

#  else  /* __SHADOW_RECORD_ALL__ */
	/* Fallback to a slowest version which works on all devices. */
	return shadow_blocked_transparent_stepped(kg,
	                                          sd,
	                                          shadow_sd,
	                                          state,
	                                          visibility,
	                                          ray,
	                                          &isect,
	                                          shadow
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS      
                                              , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                              , bTerminatorRefine
                                              , bLightTransmission
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
                                              );
#  endif  /* __SHADOW_RECORD_ALL__ */
#endif  /* __TRANSPARENT_SHADOWS__ */
}

#undef SHADOW_STACK_MAX_HITS

CCL_NAMESPACE_END
