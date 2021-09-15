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
 *		Jeroen Bakker
 *		Monique Dewanchand
 *		Sergey Sharybin
 */

#ifndef __COM_MASKNODE_H__
#define __COM_MASKNODE_H__

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief MaskNode
 * @ingroup Node
 */

enum EMaskSizeType
{
    CMP_NODEFLAG_MASK_SCENE = 0,
    CMP_NODEFLAG_MASK_FIXED = 1,
    CMP_NODEFLAG_MASK_FIXED_SCENE = 2,
};

class PostprocessMaskNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMaskNode)

private:

    bool use_antialiasing;
    bool use_feather;
    bool use_motion_blur;
    int  motion_blur_samples;
    float motion_blur_shutter;

    EMaskSizeType   size_source;
    int     size_x;
    int     size_y;
};

CCL_NAMESPACE_END
#endif  /* __COM_MASKNODE_H__ */
