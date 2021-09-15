

#ifndef _POSTPROCESS_MathNode_h_
#define _POSTPROCESS_MathNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief MathNode
 * @ingroup Node
 */
class PostprocessMathNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMathNode)


    PostprocessMath     operation;
    bool                use_clamp;
    float               value1;
    float               value2;

//public:
//	MathNode(bNode *editorNode) : Node(editorNode) {}
//	void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
