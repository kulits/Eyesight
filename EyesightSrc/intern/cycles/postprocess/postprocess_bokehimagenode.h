

#ifndef _POSTPROCESS_BokehImageNode_h_
#define _POSTPROCESS_BokehImageNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief BokehImageNode
 * @ingroup Node
 */

class PostprocessBokehImageNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBokehImageNode);

private:

    float               angle_deg;
    int                 flaps;
    float               rounding;
    float               catadioptric;
    float               shift;
};


CCL_NAMESPACE_END

#endif
