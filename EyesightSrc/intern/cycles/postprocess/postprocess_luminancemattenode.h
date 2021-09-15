

#ifndef __COM_LUMINANCEMATTENODE_H__
#define __COM_LUMINANCEMATTENODE_H__

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief LuminanceMatteNode
 * @ingroup Node
 */
class PostprocessLuminanceMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessLuminanceMatteNode);

private:

    float               limit_max;
    float               limit_min;

    float4              image;

};

CCL_NAMESPACE_END
#endif  /* __COM_LUMINANCEMATTENODE_H__ */
