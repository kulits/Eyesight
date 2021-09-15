
#ifndef _POSTPROCESS_BokehBlurNode_h_
#define _POSTPROCESS_BokehBlurNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief BokehBlurNode
 * @ingroup Node
 */

class PostprocessBokehBlurNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBokehBlurNode);

private:

    bool                use_variable_size;
    bool                use_extended_bounds;
    float               blur_max;

    float4              image;
    float4              bokeh;
    float               size;
    float               bounding_box;
};


CCL_NAMESPACE_END

#endif
