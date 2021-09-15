

#ifndef _POSTPROCESS_DisplaceNode_h_
#define _POSTPROCESS_DisplaceNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DisplaceNode
 * @ingroup Node
 */
class PostprocessDisplaceNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDisplaceNode);

private:

    float4              image;
    float3              vector;
    float               x_scale;
    float               y_scale;

};
CCL_NAMESPACE_END
#endif
