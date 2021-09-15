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

#ifndef _POSTPROCESS_ConvertAlphaNode_h_
#define _POSTPROCESS_ConvertAlphaNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief ConvertAlphaNode
 * @ingroup Node
 */

enum EConvertAlphMappingType
{
    CONVERT_ALPHA_MAPPING_STRAIGHT_TO_PREMUL = 0,
    CONVERT_ALPHA_MAPPING_PREMUL_TO_STRAIGHT = 1,
};

class PostprocessConvertAlphaNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessConvertAlphaNode)

private:

    EConvertAlphMappingType mapping;

    float4          image;
};

CCL_NAMESPACE_END
#endif
