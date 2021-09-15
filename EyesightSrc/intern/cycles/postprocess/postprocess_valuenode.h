

#ifndef _POSTPROCESS_ValueNode_h_
#define _POSTPROCESS_ValueNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ValueNode
 * @ingroup Node
 */
class PostprocessValueNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessValueNode)
private:
    float   default_value;
	//ValueNode(bNode *editorNode);

	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
