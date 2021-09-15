

#ifndef _POSTPROCESS_ColorCurveNode_h_
#define _POSTPROCESS_ColorCurveNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorCurveNode
 * @ingroup Node
 */
class PostprocessColorCurveNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorCurveNode)

	//ColorCurveNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

public:

    float       fac;
    float4      image;
    float4      black_level;
    float4      white_level;
    array<float4> curves;
    float min_x, max_x;
    float min_y, max_y;
};

CCL_NAMESPACE_END
#endif
