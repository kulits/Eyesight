

#ifndef _POSTPROCESS_ColorMatteNode_h_
#define _POSTPROCESS_ColorMatteNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorMatteNode
 * @ingroup Node
 */

class PostprocessColorMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorMatteNode);

private:

    float               color_hue;
    float               color_saturation;
    float               color_value;

    float4              image;
    float4              key_color;
};

CCL_NAMESPACE_END
#endif  /* COM_ColorMatteNODE_H */
