

#ifndef _POSTPROCESS_DifferenceMatteNode_h_
#define _POSTPROCESS_DifferenceMatteNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DifferenceMatteNode
 * @ingroup Node
 */

class PostprocessDifferenceMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDifferenceMatteNode);

private:

    float               tolerance;
    float               falloff;

    float4              image1;
    float4              image2;
};

CCL_NAMESPACE_END
#endif  /* COM_DifferenceMatteNODE_H */
