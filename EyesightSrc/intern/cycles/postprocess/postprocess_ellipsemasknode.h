

#ifndef _POSTPROCESS_EllipseMaskNode_h_
#define _POSTPROCESS_EllipseMaskNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief EllipseMaskNode
 * @ingroup Node
 */

class PostprocessEllipseMaskNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessEllipseMaskNode);
	//EllipseMaskNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    EMastkType  mask_type;
    float       x;
    float       y;
    float       width;
    float       height;
    float       rotation_deg;

    float       mask;
    float       value;
};

CCL_NAMESPACE_END
#endif
