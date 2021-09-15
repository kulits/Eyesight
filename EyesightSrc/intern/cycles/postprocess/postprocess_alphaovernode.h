
#ifndef _POSTPROCESS_AlphaOverNode_h_
#define _POSTPROCESS_AlphaOverNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief AlphaOverNode
 * @ingroup Node
 */
class PostprocessAlphaOverNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessAlphaOverNode);

private:

    bool    use_premultiply;
    float   premul;

    float   fac;
    float4  image1;
    float4  image2;
};


CCL_NAMESPACE_END

#endif
