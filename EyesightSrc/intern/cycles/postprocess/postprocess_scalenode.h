

#ifndef _POSTPROCESS_ScaleNode_h_
#define _POSTPROCESS_ScaleNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief ScaleNode
 * @ingroup Node
 */
class PostprocessScaleNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessScaleNode)

private:

    PostprocessScaleSpace space;
    PostprocessScaleFrameMethod  frame_method;
    float offset_x;
    float offset_y;

    float4 image;
    float x;
    float y;

	//ScaleNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
