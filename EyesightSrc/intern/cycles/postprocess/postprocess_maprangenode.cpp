/*
 * Copyright 2012, Blender Foundation.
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
 *		Dalai Felinto
 *		Daniel Salazar
 */

#include "postprocess/postprocess_maprangenode.h"

#include "postprocess/postprocess_maprangeoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessMapRangeNode)
{
    NodeType* type = NodeType::add("pp_map_range", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_clamp, "UseClamp", 0);

    SOCKET_IN_FLOAT(value, "Value", 1.f);
    SOCKET_IN_FLOAT(from_min, "FromMin", 1.f);
    SOCKET_IN_FLOAT(from_max, "FromMax", 1.f);
    SOCKET_IN_FLOAT(to_min, "ToMin", 1.f);
    SOCKET_IN_FLOAT(to_max, "ToMax", 1.f);

    SOCKET_OUT_FLOAT(value, "Value");

    return type;
}


PostprocessMapRangeNode::PostprocessMapRangeNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessMapRangeNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *valueSocket = this->getInputSocket(0);
	PostprocessInput *sourceMinSocket = this->getInputSocket(1);
	PostprocessInput *sourceMaxSocket = this->getInputSocket(2);
	PostprocessInput *destMinSocket = this->getInputSocket(3);
	PostprocessInput *destMaxSocket = this->getInputSocket(4);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	MapRangeOperation *operation = new MapRangeOperation();
    operation->setUseClamp(use_clamp);
	converter.addOperation(operation);
	
	converter.mapInputSocket(valueSocket, operation->getInputSocket(0));
	converter.mapInputSocket(sourceMinSocket, operation->getInputSocket(1));
	converter.mapInputSocket(sourceMaxSocket, operation->getInputSocket(2));
	converter.mapInputSocket(destMinSocket, operation->getInputSocket(3));
	converter.mapInputSocket(destMaxSocket, operation->getInputSocket(4));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

