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

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief KeyingNode
 * @ingroup Node
 */
class PostprocessKeyingNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessKeyingNode);

protected:

	NodeOperationOutput *setupPreBlur(NodeConverter &converter, PostprocessInput *inputImage, int size) const;
	NodeOperationOutput *setupPostBlur(NodeConverter &converter, NodeOperationOutput *postBlurInput, int size) const;
	NodeOperationOutput *setupDilateErode(NodeConverter &converter, NodeOperationOutput *dilateErodeInput, int distance) const;
	NodeOperationOutput *setupFeather(NodeConverter &converter, const CompositorContext &context, NodeOperationOutput *featherInput,
	                           int falloff, int distance) const;
	NodeOperationOutput *setupDespill(NodeConverter &converter, NodeOperationOutput *despillInput, PostprocessInput *inputSrceen,
	                           float factor, float colorBalance) const;
	NodeOperationOutput *setupClip(NodeConverter &converter, NodeOperationOutput *clipInput, int kernelRadius, float kernelTolerance,
	                        float clipBlack, float clipWhite, bool edgeMatte) const;
private:

    float screen_balance;
    float despill_factor;
    float despill_balance;
    int edge_kernel_radius;
    float edge_kernel_tolerance;
    float clip_black, clip_white;
    int dilate_distance;
    int feather_distance;
    int feather_falloff;
    int blur_pre, blur_post;

    float4      image;
    float4      key_color;
    float       garbage_matte;
    float       core_matte;
};

CCL_NAMESPACE_END