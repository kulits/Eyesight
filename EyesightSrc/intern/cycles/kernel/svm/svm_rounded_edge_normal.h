/*
 * Adapted from Open Shading Language with this license:
 *
 * Copyright (c) 2009-2010 Sony Pictures Imageworks Inc., et al.
 * All Rights Reserved.
 *
 * Modifications Copyright 2013, Blender Foundation.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the distribution.
 * * Neither the name of Sony Pictures Imageworks nor the names of its
 *   contributors may be used to endorse or promote products derived from
 *   this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

 //{{ 20170914, azureheaven, ROUNDED EDGE

CCL_NAMESPACE_BEGIN

ccl_device_noinline void shader_setup_from_ray(KernelGlobals *kg, ShaderData *sd, const Intersection *isect, const Ray *ray);

ccl_device_inline void rng_seed(int *rng, int seed)
{
	int chash = seed;
	if (chash == 0) chash = 1;
	*rng = chash * 30391861;
}

ccl_device_inline float rng_uniform(int *rng)
{
	float res = *rng / float(2137483647) * 0.5f + 0.5f;
	*rng *= 30391861;
	return res;
}

ccl_device void svm_node_rounded_edge_normal(KernelGlobals *kg, ShaderData *sd, ccl_addr_space PathState *state, float *stack, uint size_offset, uint samples_offset, uint normal_offset, int *offset)
{
	uint4 node1 = read_node(kg, offset);
	uint normal_out_offset = node1.y;
	//uint samples_offset = node1.z;

	/* Input */
	float size = stack_load_float(stack, size_offset);
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    size *= sd->material_scale;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
	int samples = stack_load_int(stack, samples_offset);
	//int bounces = 3;// stack_load_int(stack, bounces_offset);
//{{ robobeg: 2019-10-29
	//float3 normal = stack_load_float3(stack, normal_offset);
    float3 normal = (stack_valid(normal_offset)) ? stack_load_float3(stack, normal_offset) : sd->N;
//}} robobeg: 2019-10-29

	Ray ray_concave;
	Ray ray_convex;
	float3 out_normal = normal;

	//int rng;
	//float f;
	float gather_u, gather_v;

	/* Calculate wireframe */
//#ifdef __SPLIT_KERNEL__
//	/* TODO(sergey): This is because sd is actually a global space,
//	* which makes it difficult to re-use same wireframe() function.
//	*
//	* With OpenCL 2.0 it's possible to avoid this change, but for until
//	* then we'll be living with such an exception.
//	*/
//	float3 P = sd->P;
//	float fac = wireframe(kg, sd, size, 0, &P);
//#else
//	float fac = wireframe(kg, sd, size, 0, &sd->P);
//#endif
//	if (fac > 0.5f && (state->flag & PATH_RAY_CAMERA) != 0)
//	if ((state->flag & PATH_RAY_CAMERA) != 0)

	int total_bounce = state->bounce;
	int through_bounce = state->transmission_bounce + state->transparent_bounce;
	if (
		samples == 0 
		|| size < 1e-5f
		|| total_bounce < 2 || (total_bounce == through_bounce && through_bounce < 3)
		)
	{
		//f = noise( (sd->P * sd->inv_material_scale ) * 123456.0f);
		//rng_seed(&rng, int(f * 21374647));



		Intersection isect;

//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (sd->object_flag & SD_OBJECT_OFFSETS_BOUNCING_RAY)
		    ray_concave.P = ray_offset(sd->P, sd->Ng);
        else
            ray_concave.P = sd->P;
        ray_concave.src_prim = sd->prim;
        ray_concave.src_object = sd->object;
        ray_concave.dest_object = OBJECT_NONE;
        ray_concave.dest_prim = PRIM_NONE;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
		ray_concave.t = size;
#ifdef __OBJECT_MOTION__
		ray_concave.time = sd->time;
#endif  /* __OBJECT_MOTION__ */
		ray_concave.dP = sd->dP;
		ray_concave.dD = differential3_zero();

		ray_convex = ray_concave;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (sd->object_flag & SD_OBJECT_OFFSETS_BOUNCING_RAY)
		    ray_convex.P = ray_offset(sd->P, -sd->Ng);
        else
            ray_convex.P = sd->P;
        ray_convex.src_prim = sd->prim;
        ray_convex.src_object = sd->object;
        ray_convex.dest_object = OBJECT_NONE;
        ray_convex.dest_prim = PRIM_NONE;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

		for (int i = 0; i < samples; i++)
		{
			//path_state_rng_2D(kg, state, PRNG_GATHER_U, &gather_u, &gather_v);
			//gather_u = rng_uniform(&rng);
			//gather_v = rng_uniform(&rng);

            //float gather_u, gather_v;
            path_branched_rng_2D(kg, state->rng_hash, state, i, samples,
                PRNG_BEVEL_U, &gather_u, &gather_v);


			float pdf;
			sample_uniform_hemisphere(normal, gather_u, gather_v, &ray_concave.D, &pdf);
			ray_convex.D = -ray_concave.D;

			{
				int hit = scene_intersect(kg, ray_concave, PATH_RAY_SHADOW, &isect, NULL, 0.0f, 0.0f
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                
                    , OBJECT_NONE, true
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                     
                    );
				if (hit != 0 )
				{
					ShaderData hit_sd;
					shader_setup_from_ray(kg, &hit_sd, &isect, &ray_concave);
					float distance = len(sd->P - hit_sd.P);
					if (dot(sd->I, hit_sd.N) > 0.0f && distance < size && (hit_sd.flag & SD_HAS_BEVEL))
						out_normal = normal + hit_sd.N * (1 - (distance / size));
					break;
				}
			}
			{
				int hit = scene_intersect(kg, ray_convex, PATH_RAY_SHADOW, &isect, NULL, 0.0f, 0.0f
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                                
                    , OBJECT_NONE, true
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT                      
                    );
				if (hit != 0)
				{
					ShaderData hit_sd;
					shader_setup_from_ray(kg, &hit_sd, &isect, &ray_convex);
					float distance = len(sd->P - hit_sd.P);
					if (dot(sd->I, -hit_sd.N) > 0.0f && distance < size && (hit_sd.flag & SD_HAS_BEVEL))
						out_normal = normal - hit_sd.N * (1 - (distance / size));
					break;
				}
			}
		}
	}
	out_normal = normalize(out_normal);

	if(stack_valid(normal_out_offset))
		stack_store_float3(stack, normal_out_offset, out_normal);
}

CCL_NAMESPACE_END

//}} 20170914, azureheaven, ROUNDED EDGE