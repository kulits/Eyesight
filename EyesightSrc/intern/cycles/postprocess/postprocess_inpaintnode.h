
#ifndef _POSTPROCESS_InpaintNode_h_
#define _POSTPROCESS_InpaintNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief InpaintNode
 * @ingroup Node
 */
class PostprocessInpaintNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessInpaintNode);

private:

    int         distance;

    float4      image;
};

CCL_NAMESPACE_END
#endif
