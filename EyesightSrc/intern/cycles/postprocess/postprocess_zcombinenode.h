
#ifndef _POSTPROCESS_ZCombineNode_h_
#define _POSTPROCESS_ZCombineNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief ZCombineNode
 * @ingroup Node
 */
class PostprocessZCombineNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessZCombineNode);

private:

    bool                use_alpha;
    bool                use_antialias_z;

    float4              image1;    
    float               z1;
    float4              image2;
    float               z2;
};

CCL_NAMESPACE_END
#endif
