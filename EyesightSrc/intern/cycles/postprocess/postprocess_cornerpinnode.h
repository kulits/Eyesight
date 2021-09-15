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

#ifndef _POSTPROCESS_CornerPinNode_h
#define _POSTPROCESS_CornerPinNode_h

#include "postprocess/postprocess_node.h"

//extern "C" {
//#include "DNA_node_types.h"
//}

CCL_NAMESPACE_BEGIN


/**
 * @brief CornerPinNode
 * @ingroup Node
 */
class PostprocessCornerPinNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessCornerPinNode)

private:

    float4              image;
    float3              upper_left;
    float3              upper_right;
    float3              lower_left;
    float3              lower_right;

};

CCL_NAMESPACE_END
#endif /* _COM_CornerPinNode_h */
