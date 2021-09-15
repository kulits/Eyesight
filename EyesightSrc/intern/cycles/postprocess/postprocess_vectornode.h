

#ifndef _POSTPROCESS_VectorNode_h_
#define _POSTPROCESS_VectorNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
* @brief VectorNode
* @ingroup Node
*/
class PostprocessVectorNode : public PostprocessNode {
public:


    POSTPROCESS_NODE_CLASS(PostprocessVectorNode)

    float3   default_value;
    //ValueNode(bNode *editorNode);

    //VectorNode(bNode *editorNode);
    //void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
