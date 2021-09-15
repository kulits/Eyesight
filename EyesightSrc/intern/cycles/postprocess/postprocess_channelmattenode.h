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

#ifndef _POSTPROCESS_ChannelMatteNode_h_
#define _POSTPROCESS_ChannelMatteNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/* comp channel matte */
enum EChannelMatteColorSpace
{
    CMP_NODE_CHANNEL_MATTE_CS_RGB = 1,
    CMP_NODE_CHANNEL_MATTE_CS_HSV = 2,
    CMP_NODE_CHANNEL_MATTE_CS_YUV = 3,
    CMP_NODE_CHANNEL_MATTE_CS_YCC = 4,
};

/**
 * @brief ChannelMatteNode
 * @ingroup Node
 */
class PostprocessChannelMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessChannelMatteNode);

private:

    EChannelMatteColorSpace 
                        color_space;
    EChannelRGB         matte_channel;

    EChannelLimitAlgorithm
                        limit_method;
    EChannelRGB         limit_channel;
    float               limit_max;
    float               limit_min;

    float4              image;

};

CCL_NAMESPACE_END
#endif  /* COM_ChannelMatteNODE_H */
