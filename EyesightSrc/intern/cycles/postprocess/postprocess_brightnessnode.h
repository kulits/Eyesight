

#ifndef _POSTPROCESS_BrightnessNode_h_
#define _POSTPROCESS_BrightnessNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief BrightnessNode
 * @ingroup Node
 */
class PostprocessBrightnessNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBrightnessNode);

private:

    bool                use_premultiply;

    float4              image;
    float               bright;
    float               contrast;
};

CCL_NAMESPACE_END
#endif
