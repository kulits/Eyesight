

#ifndef _POSTPROCESS_PixelateNode_h_
#define _POSTPROCESS_PixelateNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief PixelateNode
 * @ingroup Node
 */
class PostprocessPixelateNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessPixelateNode);

private:

    float4      color;
};


CCL_NAMESPACE_END
#endif
