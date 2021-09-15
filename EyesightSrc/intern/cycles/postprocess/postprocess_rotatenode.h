

#ifndef _POSTPROCESS_RotateNode_h_
#define _POSTPROCESS_RotateNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief RotateNode
 * @ingroup Node
 */
class PostprocessRotateNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessRotateNode);

private:

    PixelSampler        filter_type;

    float4              image;
    float               degr;

};

CCL_NAMESPACE_END
#endif
