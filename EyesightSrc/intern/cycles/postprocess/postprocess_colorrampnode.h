

#ifndef _POSTPROCESS_ColorRampNode_h_
#define _POSTPROCESS_ColorRampNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorRampNode
 * @ingroup Node
 */
class PostprocessColorRampNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorRampNode);

private:

    array<float4>       ramp;
    bool                interpolate;
    float               fac;
};

CCL_NAMESPACE_END

#endif  /* _POSTPROCESS_ColorRampNode_h_ */
