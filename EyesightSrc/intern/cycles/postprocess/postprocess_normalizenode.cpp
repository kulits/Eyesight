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
 */

#include "postprocess/postprocess_normalizenode.h"
#include "postprocess/postprocess_normalizeoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessNormalizeNode)
{
    NodeType* type = NodeType::add("pp_normalize", create, NodeType::POSTPROCESS);

    SOCKET_IN_FLOAT(value, "Value", 1.f);
    SOCKET_OUT_FLOAT(value, "Value");

    return type;
}


PostprocessNormalizeNode::PostprocessNormalizeNode() : PostprocessNode(node_type)
{
}

void PostprocessNormalizeNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	NormalizeOperation *operation = new NormalizeOperation();
	converter.addOperation(operation);

	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

