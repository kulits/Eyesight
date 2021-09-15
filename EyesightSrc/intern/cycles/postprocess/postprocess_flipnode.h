

#ifndef _POSTPROCESS_FlipNode_h_
#define _POSTPROCESS_FlipNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

enum EFlipAxis
{   
    FLIP_AXIS_X = 0,
    FLIP_AXIS_Y = 1,
    FLIP_AXIS_XY = 2,
};


/**
 * @brief FlipNode
 * @ingroup Node
 */
class PostprocessFlipNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessFlipNode);

private:

    EFlipAxis           axis;

    float4              image;

};

CCL_NAMESPACE_END
#endif
