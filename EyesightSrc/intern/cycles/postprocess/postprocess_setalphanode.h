
#ifndef _POSTPROCESS_SetAlphaNode_h_
#define _POSTPROCESS_SetAlphaNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief SetAlphaNode
 * @ingroup Node
 */
class PostprocessSetAlphaNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessSetAlphaNode)

private:

    float4      image;
    float       alpha;
};

CCL_NAMESPACE_END
#endif
