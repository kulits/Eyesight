
#ifndef _POSTPROCESS_BilateralBlurNode_h_
#define _POSTPROCESS_BilateralBlurNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief BilateralBlurNode
 * @ingroup Node
 */
class PostprocessBilateralBlurNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBilateralBlurNode);

private:

    int                 iterations;
    float               sigma_color;
    float               sigma_space;

    float4              image;
    float4              determinator;
};


CCL_NAMESPACE_END

#endif
