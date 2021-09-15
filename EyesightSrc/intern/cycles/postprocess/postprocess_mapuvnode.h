

#ifndef _POSTPROCESS_MapUVNode_h_
#define _POSTPROCESS_MapUVNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief MapUVNode
 * @ingroup Node
 */
class PostprocessMapUVNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMapUVNode);

private:

    float               alpha;

    float4              image;
    float3              uv;
};
CCL_NAMESPACE_END
#endif
