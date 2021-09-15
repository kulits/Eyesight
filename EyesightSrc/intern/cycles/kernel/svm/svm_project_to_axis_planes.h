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

 //{{ 20180124, azureheaven, PROJECT TO AXIS PLANES

CCL_NAMESPACE_BEGIN

ccl_device void svm_node_project_to_axis_planes(KernelGlobals *kg, ShaderData *sd, ccl_addr_space PathState *state, float *stack, uint in_vector_offset, uint out_vector_offset, int *offset)
{
	float3 in_vector = stack_load_float3(stack, in_vector_offset);
	float3 N = sd->N;

	float3 out_vector = in_vector;
	if (fabsf(dot(N, make_float3(0.0, 1.0, 0.0))) > 0.5f)
	{
		out_vector = make_float3(in_vector.x, in_vector.z, in_vector.y);
	}
	else if (fabsf(dot(N, make_float3(1.0, 0.0, 0.0))) > 0.5f)
	{
		out_vector = make_float3(in_vector.y, in_vector.z, in_vector.x);
	}

	if (stack_valid(out_vector_offset))
		stack_store_float3(stack, out_vector_offset, out_vector);
}

CCL_NAMESPACE_END

//}} 20180124, azureheaven, PROJECT TO AXIS PLANES