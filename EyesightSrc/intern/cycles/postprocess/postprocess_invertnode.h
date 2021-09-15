

#ifndef _POSTPROCESS_InvertNode_h_
#define _POSTPROCESS_InvertNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief InvertNode
 * @ingroup Node
 */
class PostprocessInvertNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessInvertNode)

private:

    bool            invert_rgb;
    bool            invert_alpha;

    float           fac;
    float4          color;
};

CCL_NAMESPACE_END
#endif
