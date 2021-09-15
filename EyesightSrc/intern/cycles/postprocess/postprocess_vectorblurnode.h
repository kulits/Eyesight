

#ifndef _POSTPROCESS_VectorBlurNode_h_
#define _POSTPROCESS_VectorBlurNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief VectorBlurNode
 * @ingroup Node
 */
class PostprocessVectorBlurNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessVectorBlurNode)

private:

    int     samples;
    int     speed_min;
    int     speed_max;
    float   factor;
    bool    use_curved;

    float4  image;
    float   z;
    float3  speed;
};

CCL_NAMESPACE_END
#endif
