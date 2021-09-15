
#ifndef _POSTPROCESS_ChromaMatteNode_h_
#define _POSTPROCESS_ChromaMatteNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ChromaMatteNode
 * @ingroup Node
 */

class PostprocessChromaMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessChromaMatteNode);

private:

    float               tolerance_deg;
    float               threshold_deg;
    float               lift;
    float               gain;
    float               shadow_adjust;

    float4              image;
    float4              key_color;

};


CCL_NAMESPACE_END
#endif  /* COM_ChromaMatteNODE_H */
