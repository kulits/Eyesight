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

#include "postprocess/postprocess_sunbeamsnode.h"
#include "postprocess/postprocess_sunbeamsoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessSunBeamsNode)
{
    NodeType* type = NodeType::add("pp_sunbeams", create, NodeType::POSTPROCESS);

    SOCKET_POINT2(source, "Source", make_float2(0.5f, 0.5f));
    SOCKET_FLOAT(ray_length, "RayLength", 0.5f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessSunBeamsNode::PostprocessSunBeamsNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessSunBeamsNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);

	SunBeamsOperation *operation = new SunBeamsOperation();
	operation->setData(source, ray_length);
	converter.addOperation(operation);

	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

