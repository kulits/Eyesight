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

#include "postprocess/postprocess_masknode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_maskoperation.h"

//extern "C" {
//#  include "DNA_mask_types.h"
//}

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessMaskNode)
{
    NodeType* type = NodeType::add("pp_mask", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_antialiasing, "UseAntialiasing", false);
    SOCKET_BOOLEAN(use_feather, "UseFeather", false);
    SOCKET_BOOLEAN(use_motion_blur, "UseMotionBlur", false);
    SOCKET_INT(motion_blur_samples, "MotionBlurSamples", 16);
    SOCKET_FLOAT(motion_blur_shutter, "MotionBlurShutter", 0.5f);

    static NodeEnum mask_size_enum;
    mask_size_enum.insert("scene", CMP_NODEFLAG_MASK_SCENE);
    mask_size_enum.insert("fixed", CMP_NODEFLAG_MASK_FIXED);
    mask_size_enum.insert("fixed_scene", CMP_NODEFLAG_MASK_FIXED_SCENE);
    SOCKET_ENUM(size_source, "SizeSource", mask_size_enum, CMP_NODEFLAG_MASK_SCENE);

    SOCKET_INT(size_x, "X", 256);
    SOCKET_INT(size_y, "Y", 256);

    SOCKET_OUT_FLOAT(mask, "Mask");

    return type;
}


PostprocessMaskNode::PostprocessMaskNode() : PostprocessNode(node_type)
{
	/* pass */
    use_antialiasing = false;
    use_feather = false;
    use_motion_blur = false;
    motion_blur_samples = 16;
    motion_blur_shutter = 0.5f;

    size_source = CMP_NODEFLAG_MASK_SCENE;
    size_x = 256;
    size_y = 256;

}

void PostprocessMaskNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessOutput *outputMask = this->getOutputSocket(0);

	// always connect the output image
	MaskOperation *operation = new MaskOperation();

    if (size_source == CMP_NODEFLAG_MASK_FIXED)
    {
		operation->setMaskWidth(size_x);
		operation->setMaskHeight(size_y);
	}
    else if (size_source == CMP_NODEFLAG_MASK_FIXED_SCENE) 
    {
		operation->setMaskWidth(size_x * context.getResolutionRatio());
        operation->setMaskHeight(size_y * context.getResolutionRatio());
	}
	else {
        operation->setMaskWidth(context.getResolutionX() * context.getResolutionRatio());
        operation->setMaskHeight(context.getResolutionY() * context.getResolutionRatio());
	}

	operation->setMask(mask);
	operation->setFramenumber(context.getFramenumber());
	operation->setSmooth((bool)(editorNode->custom1 & CMP_NODEFLAG_MASK_AA) != 0);
	operation->setFeather((bool)(editorNode->custom1 & CMP_NODEFLAG_MASK_NO_FEATHER) == 0);

	if ((editorNode->custom1 & CMP_NODEFLAG_MASK_MOTION_BLUR) &&
	    (editorNode->custom2 > 1) &&
	    (editorNode->custom3 > FLT_EPSILON))
	{
		operation->setMotionBlurSamples(editorNode->custom2);
		operation->setMotionBlurShutter(editorNode->custom3);
	}

	converter.addOperation(operation);
	converter.mapOutputSocket(outputMask, operation->getOutputSocket());
}

CCL_NAMESPACE_END

