
#ifndef __COM_TRANSFORMNODE_H__
#define __COM_TRANSFORMNODE_H__

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief TransformNode
 * @ingroup Node
 */
class PostprocessTransformNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessTransformNode)

private:

    PixelSampler        filter_type;

    float4              image;
    float               x;
    float               y;
    float               angle;
    float               scale;

};

CCL_NAMESPACE_END
#endif  /* __COM_TRANSFORMNODE_H__ */
