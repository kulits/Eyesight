/*
 * Copyright 2014, Blender Foundation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 * Contributor:
 *		Lukas Toenne
 */

#include "postprocess/postprocess_cornerpinnode.h"
#include "postprocess/postprocess_postprocess.h"

#include "postprocess/postprocess_planecornerpinoperation.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessCornerPinNode)
{
    NodeType* type = NodeType::add("pp_cornerpin", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.0f, 0.0f, 0.0f, 0.0f));
    SOCKET_IN_VECTOR(upper_left, "UpperLeft", make_float3(0, 1, 0));
    SOCKET_IN_VECTOR(upper_right, "UpperRight", make_float3(1, 1, 0));
    SOCKET_IN_VECTOR(lower_left, "LowerLeft", make_float3(0, 0, 0));
    SOCKET_IN_VECTOR(lower_right, "LowerRight", make_float3(1, 0, 0));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(plane, "Plane")

    return type;
}


PostprocessCornerPinNode::PostprocessCornerPinNode() : PostprocessNode(node_type)
{
}

void PostprocessCornerPinNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *input_image = this->getInputSocket(0);
	/* note: socket order differs between UI node and operations:
	 * bNode uses intuitive order following top-down layout:
	 *   upper-left, upper-right, lower-left, lower-right
	 * Operations use same order as the tracking blenkernel functions expect:
	 *   lower-left, lower-right, upper-right, upper-left
	 */
	const int node_corner_index[4] = { 3, 4, 2, 1 };

	PostprocessOutput *output_warped_image = this->getOutputSocket(0);
	PostprocessOutput *output_plane = this->getOutputSocket(1);

	PlaneCornerPinWarpImageOperation *warp_image_operation = new PlaneCornerPinWarpImageOperation();
	converter.addOperation(warp_image_operation);
	PlaneCornerPinMaskOperation *plane_mask_operation = new PlaneCornerPinMaskOperation();
	converter.addOperation(plane_mask_operation);
	
	converter.mapInputSocket(input_image, warp_image_operation->getInputSocket(0));
	for (int i = 0; i < 4; ++i) {
		PostprocessInput *corner_input = getInputSocket(node_corner_index[i]);
		converter.mapInputSocket(corner_input, warp_image_operation->getInputSocket(i + 1));
		converter.mapInputSocket(corner_input, plane_mask_operation->getInputSocket(i));
	}
	converter.mapOutputSocket(output_warped_image, warp_image_operation->getOutputSocket());
	converter.mapOutputSocket(output_plane, plane_mask_operation->getOutputSocket());
}

CCL_NAMESPACE_END

