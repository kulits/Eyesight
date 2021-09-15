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

 //{{ 20180123, azureheaven, UV DEGRADATION

CCL_NAMESPACE_BEGIN

ccl_device void svm_node_uv_degradation(KernelGlobals *kg, ShaderData *sd, ccl_addr_space PathState *state, float *stack, uint from_color_offset, uint to_color_offset, uint out_color_offset, int *offset)
{
	uint4 node1 = read_node(kg, offset);
	uint4 node2 = read_node(kg, offset);

	float3 from_color = stack_load_float3(stack, from_color_offset);
	float3 to_color = stack_load_float3(stack, to_color_offset);
	int levels = stack_load_int(stack, node1.y);
	float min_ratio = stack_load_float(stack, node1.z);
	float max_ratio = stack_load_float(stack, node1.w);

	float strength = stack_load_float(stack, node2.x);
//{{ robobeg: 2018-06-21
    int enable = stack_load_int(stack, node1.x);
//}} robobeg: 2018-06-21

	float min_roughness = stack_load_float(stack, node2.y);
	float max_roughness = stack_load_float(stack, node2.z);
	
	float3 out_color = from_color;
    float out_roughness = min_roughness;

//{{ robobeg: 2018-06-21
    if ( enable )
    {
	    float rand = object_random_number(kg, sd->object);
	    float t = 0.f;
	    if (levels > 1)
		    t = clamp((float)(floorf(rand * (float)levels) / (float)(levels - 1)), 0.0f, 1.0f);
	    out_color = interp(from_color, to_color, (t * (max_ratio - min_ratio) + min_ratio) * strength);
	    out_roughness = t * strength * (max_roughness - min_roughness) + min_roughness;
    }
//}} robobeg: 2018-06-21

	if (stack_valid(out_color_offset))
		stack_store_float3(stack, out_color_offset, out_color);
	if (stack_valid(node2.w))
		stack_store_float(stack, node2.w, out_roughness);
}

CCL_NAMESPACE_END

//}} 20180123, azureheaven, UV DEGRADATION