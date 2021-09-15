
#ifndef _POSTPROCESS_BlurNode_h_
#define _POSTPROCESS_BlurNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief BlurNode
 * @ingroup Node
 */
class PostprocessBlurNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBlurNode)

	//BlurNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    bool                use_variable_size;
    bool                use_extended_bounds;
    int                 size_x;
    int                 size_y;
    bool                use_relative;
    ENodeBlurAspectType aspect_correction;
    float               factor;
    float               x_percent;
    float               y_percent;
    ERFilterType        filter_type;
    bool                use_bokeh;
    bool                use_gamma_correction;

    float4              image;
    float               size;
};


CCL_NAMESPACE_END

#endif
