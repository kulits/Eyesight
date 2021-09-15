

#ifndef _POSTPROCESS_NormalNode_h_
#define _POSTPROCESS_NormalNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief NormalNode
 * @ingroup Node
 */
class PostprocessNormalNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessNormalNode)

private:

    float3    normal_out;
    float3    normal;
};

CCL_NAMESPACE_END
#endif  /* COM_NormalNODE_H */
