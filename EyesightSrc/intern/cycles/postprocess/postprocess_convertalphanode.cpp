
/* Copyright 2012, Blender Foundation.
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

#include "postprocess/postprocess_convertalphanode.h"
#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessConvertAlphaNode)
{
    NodeType* type = NodeType::add("pp_premulkey", create, NodeType::POSTPROCESS);

    static NodeEnum mapping_enum;
    mapping_enum.insert("straight_to_premul", CONVERT_ALPHA_MAPPING_STRAIGHT_TO_PREMUL);
    mapping_enum.insert("premul_to_straight", CONVERT_ALPHA_MAPPING_PREMUL_TO_STRAIGHT);
    SOCKET_ENUM(mapping, "Mapping", mapping_enum, CONVERT_ALPHA_MAPPING_STRAIGHT_TO_PREMUL);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessConvertAlphaNode::PostprocessConvertAlphaNode() : PostprocessNode(node_type)
{
    /* pass */

}


void PostprocessConvertAlphaNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	NodeOperation *operation = NULL;

	/* value hardcoded in rna_nodetree.c */
    if (mapping == CONVERT_ALPHA_MAPPING_PREMUL_TO_STRAIGHT) 
    {
		operation = new ConvertPremulToStraightOperation();
	}
	else {
		operation = new ConvertStraightToPremulOperation();
	}
	
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

