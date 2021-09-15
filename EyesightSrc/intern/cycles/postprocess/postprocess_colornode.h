
#ifndef _POSTPROCESS_ColorNode_h_
#define _POSTPROCESS_ColorNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorNode
 * @ingroup Node
 */
class PostprocessColorNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorNode)

private:

    float4   default_value;
    //ValueNode(bNode *editorNode);

	//ColorNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
