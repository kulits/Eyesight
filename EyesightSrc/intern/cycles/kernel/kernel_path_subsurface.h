/*
 * Copyright 2017 Blender Foundation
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

#ifdef __SUBSURFACE__
#  ifndef __KERNEL_CUDA__
ccl_device
#  else
ccl_device_inline
#  endif
bool kernel_path_subsurface_scatter(
        KernelGlobals *kg,
        ShaderData *sd,
        ShaderData *emission_sd,
        PathRadiance *L,
        ccl_addr_space PathState *state,
        ccl_addr_space Ray *ray,
        ccl_addr_space float3 *throughput,
        ccl_addr_space SubsurfaceIndirectRays *ss_indirect
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS        
        )
{
	float bssrdf_u, bssrdf_v;
	path_state_rng_2D(kg, state, PRNG_BSDF_U, &bssrdf_u, &bssrdf_v);

	const ShaderClosure *sc = shader_bssrdf_pick(sd, throughput, &bssrdf_u);

	/* do bssrdf scatter step if we picked a bssrdf closure */
	if(sc) {
		/* We should never have two consecutive BSSRDF bounces,
		 * the second one should be converted to a diffuse BSDF to
		 * avoid this.
		 */
		kernel_assert(!(state->flag & PATH_RAY_DIFFUSE_ANCESTOR));

//{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   
		//uint lcg_state = lcg_state_init_addrspace(state, 0x68bc21eb);
        float bvh_rand = path_state_rng_1D(kg, state, PRNG_BVH_INTERSECTION);
//}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   

		LocalIntersection ss_isect;
		int num_hits = subsurface_scatter_multi_intersect(kg,
		                                                  &ss_isect,
		                                                  sd,
		                                                  state,
		                                                  sc,
            //{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   
            //&lcg_state,
            &bvh_rand,
            //}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   
            bssrdf_u, bssrdf_v,
            false
            //{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING    
            , kernel_data.integrator.subsurface_hits
            //}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING          
            );

#  ifdef __VOLUME__
		bool need_update_volume_stack =
		        kernel_data.integrator.use_volumes &&
		        sd->object_flag & SD_OBJECT_INTERSECTS_VOLUME;
#  endif  /* __VOLUME__ */

//{{ robobeg: 2018-04-14
        Bssrdf bssrdf(*((const Bssrdf*)sc));
//}} robobeg: 2018-04-14
//{{ robobeg: 2018-04-14
        state->rng_offset += PRNG_BOUNCE_NUM;
//}} robobeg: 2018-04-14

		/* compute lighting with the BSDF closure */
		for(int hit = 0; hit < num_hits; hit++) {
			/* NOTE: We reuse the existing ShaderData, we assume the path
			 * integration loop stops when this function returns true.
			 */
			subsurface_scatter_multi_setup(kg,
			                               &ss_isect,
			                               hit,
			                               sd,
			                               state,
			                               //sc);
                                           (const ShaderClosure *) &bssrdf);

			kernel_path_surface_connect_light(kg, sd, emission_sd, *throughput, state, L
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
                , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS                       
                );

			ccl_addr_space PathState *hit_state = &ss_indirect->state[ss_indirect->num_rays];
			ccl_addr_space Ray *hit_ray = &ss_indirect->rays[ss_indirect->num_rays];
			ccl_addr_space float3 *hit_tp = &ss_indirect->throughputs[ss_indirect->num_rays];
			PathRadianceState *hit_L_state = &ss_indirect->L_state[ss_indirect->num_rays];

			*hit_state = *state;
			*hit_ray = *ray;
			*hit_tp = *throughput;
			*hit_L_state = L->state;

//{{ robobeg: 2018-04-14
			//hit_state->rng_offset += PRNG_BOUNCE_NUM;
//}} robobeg: 2018-04-14

//{{ robobeg: 2018-04-14
            hit_state->last_subscatter_object = sd->object;
            hit_state->last_subscatter_ray_length = state->total_ray_length;
//}} robobeg: 2018-04-14

			if(kernel_path_surface_bounce(kg,
			                              sd,
			                              hit_tp,
			                              hit_state,
			                              hit_L_state,
			                              hit_ray))
			{
#  ifdef __LAMP_MIS__
				hit_state->ray_t = 0.0f;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
                hit_state->ray_object = hit_ray->src_object;
                hit_state->ray_prim = hit_ray->src_prim;
                //hit_state->ray_type = hit_ray->src_type;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
#  endif  /* __LAMP_MIS__ */

#  ifdef __VOLUME__
				if(need_update_volume_stack) {
					Ray volume_ray = *ray;
					/* Setup ray from previous surface point to the new one. */
					volume_ray.D = normalize_len(hit_ray->P - volume_ray.P,
					                             &volume_ray.t);

					kernel_volume_stack_update_for_subsurface(
					    kg,
					    emission_sd,
					    &volume_ray,
					    hit_state->volume_stack);
				}
#  endif  /* __VOLUME__ */
				ss_indirect->num_rays++;
//{{ robobeg: 2018-04-14
                state->rng_offset = hit_state->rng_offset;
//}} robobeg: 2018-04-14
			}
            else
            {
//{{ robobeg: 2018-04-14
                state->rng_offset += PRNG_BOUNCE_NUM;
//{{ robobeg: 2018-04-14
            }
		}
		return true;
	}
	return false;
}

//{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING

#  ifndef __KERNEL_CUDA__
ccl_device
#  else
ccl_device_inline
#  endif
int kernel_path_subsurface_scatter_one(
    KernelGlobals *kg,
    ShaderData *sd,
    ShaderData *emission_sd,
    PathRadiance *L,
    ccl_addr_space PathState *state,
    ccl_addr_space Ray *ray,
    ccl_addr_space float3 *throughput
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    , ccl_addr_space PathState* volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS      
    )
{
    float bssrdf_u, bssrdf_v;
    path_state_rng_2D(kg, state, PRNG_BSDF_U, &bssrdf_u, &bssrdf_v);
    const ShaderClosure *sc = shader_bssrdf_pick(sd, throughput, &bssrdf_u);

    /* do bssrdf scatter step if we picked a bssrdf closure */
    if (sc) {
        /* We should never have two consecutive BSSRDF bounces,
        * the second one should be converted to a diffuse BSDF to
        * avoid this.
        */
        kernel_assert(!(state->flag & PATH_RAY_DIFFUSE_ANCESTOR));

        float bvh_rand = path_state_rng_1D(kg, state, PRNG_BVH_INTERSECTION);

        LocalIntersection ss_isect;

        //int num_hits = subsurface_random_walk(kg,
        //    &ss_isect,
        //    sd,
        //    state,
        //    sc,
        //    bssrdf_u, bssrdf_v);
        int num_hits = subsurface_scatter_disk(kg,
            &ss_isect,
            sd,
            sc,
            //{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   
            //&lcg_state,
            &bvh_rand,
            //}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING   
            bssrdf_u, bssrdf_v,
            false
            //{{ robobeg: 2018-04-13, MULTIPLE SUBSCATTERING    
            , 1
            //}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING        
            , ( sd->flag & SD_USE_LOCAL_TUNING ) ? sd->subsurface_factor : kernel_data.integrator.subsurface_factor
            );


#  ifdef __VOLUME__
        bool need_update_volume_stack =
            kernel_data.integrator.use_volumes &&
            sd->object_flag & SD_OBJECT_INTERSECTS_VOLUME;
#  endif  /* __VOLUME__ */

        if (num_hits > 0)
        {
            Bssrdf bssrdf(*((const Bssrdf*)sc));

            subsurface_scatter_multi_setup(kg,
                &ss_isect,
                0,
                sd,
                state,
                (const ShaderClosure*)&bssrdf);

            kernel_path_surface_connect_light(kg, sd, emission_sd, *throughput, state, L
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
                , volume_state
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS                
                );

            Ray prevRay = *ray;


            if (kernel_path_surface_bounce(kg,
                sd,
                throughput,
                state,
                &L->state,
                ray))
            {
#  ifdef __LAMP_MIS__
                state->ray_t = 0.0f;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
                state->ray_object = ray->src_object;
                state->ray_prim = ray->src_prim;
                //state->ray_type = ray->src_type;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
#  endif  /* __LAMP_MIS__ */

#  ifdef __VOLUME__
                if (need_update_volume_stack) {
                    /* Setup ray from previous surface point to the new one. */
                    prevRay.D = normalize_len(ray->P - prevRay.P,
                        &prevRay.t);

                    kernel_volume_stack_update_for_subsurface(
                        kg,
                        emission_sd,
                        &prevRay,
                        state->volume_stack);
                }
#  endif  /* __VOLUME__ */
                return 1; // continue;
            }
        }
        return 2; // break;
    }
    return 0; // process bsdf
}

//}} robobeg: 2018-04-13, MULTIPLE SUBSCATTERING

ccl_device_inline void kernel_path_subsurface_init_indirect(
        ccl_addr_space SubsurfaceIndirectRays *ss_indirect)
{
	ss_indirect->num_rays = 0;
}

ccl_device void kernel_path_subsurface_setup_indirect(
        KernelGlobals *kg,
        ccl_addr_space SubsurfaceIndirectRays *ss_indirect,
        ccl_addr_space PathState *state,
        ccl_addr_space Ray *ray,
        PathRadiance *L,
        ccl_addr_space float3 *throughput)
{
	/* Setup state, ray and throughput for indirect SSS rays. */
	ss_indirect->num_rays--;

	path_radiance_sum_indirect(L);
	path_radiance_reset_indirect(L);

//{{ robobeg: 2018-04-14
    int rng_offset = state->rng_offset;
//}} robobeg: 2018-04-14

	*state = ss_indirect->state[ss_indirect->num_rays];
	*ray = ss_indirect->rays[ss_indirect->num_rays];
	L->state = ss_indirect->L_state[ss_indirect->num_rays];
	*throughput = ss_indirect->throughputs[ss_indirect->num_rays];

//{{ robobeg: 2018-04-14
	//state->rng_offset += ss_indirect->num_rays * PRNG_BOUNCE_NUM;
    state->rng_offset = rng_offset + PRNG_BOUNCE_NUM;
//}} robobeg: 2018-04-14
}

#endif  /* __SUBSURFACE__ */

CCL_NAMESPACE_END

