

#ifndef _POSTPROCESS_DespeckleNode_h_
#define _POSTPROCESS_DespeckleNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DespeckleNode
 * @ingroup Node
 */
class PostprocessDespeckleNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDespeckleNode);

private:

    float   threshold;
    float   threshold_neighbor;

    float   fac;
    float4  image;
};

CCL_NAMESPACE_END
#endif
