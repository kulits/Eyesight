

#ifndef _POSTPROCESS_ColorSpillNode_h_
#define _POSTPROCESS_ColorSpillNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorSpillNode
 * @ingroup Node
 */

enum ELimitAlgorithm
{
    LIMIT_ALGORITHM_SIMPLE = 0,
    LIMIT_ALGORITHM_AVERAGE = 1,
};

class PostprocessColorSpillNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorSpillNode)

private:

    EChannelRGB     channel;
    ELimitAlgorithm limit_method;
    EChannelRGB     limit_channel;
    float           ratio;
    bool            use_unspill;
    float           unspill_red;
    float           unspill_green;
    float           unspill_blue;

    float4          image;
    float           fac;
};


CCL_NAMESPACE_END
#endif  /* COM_ColorSpillNODE_H */
