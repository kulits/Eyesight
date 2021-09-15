

#ifndef _POSTPROCESS_HueSaturationValueNode_h_
#define _POSTPROCESS_HueSaturationValueNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief HueSaturationValueNode
 * @ingroup Node
 */

class PostprocessHueSaturationValueNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessHueSaturationValueNode)

	//HueSaturationValueNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    float4                  image;
    float                   hue;
    float                   saturation;
    float                   value;
    float                   fac;
};
CCL_NAMESPACE_END
#endif
