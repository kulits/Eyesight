
#ifndef _POSTPROCESS_GammaNode_h_
#define _POSTPROCESS_GammaNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief GammaNode
 * @ingroup Node
 */

class PostprocessGammaNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessGammaNode);

private:

    float4      image;
    float       gamma;

};

CCL_NAMESPACE_END
#endif
