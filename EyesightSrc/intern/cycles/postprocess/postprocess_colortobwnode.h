
#ifndef _POSTPROCESS_ColorToBWNode_h_
#define _POSTPROCESS_ColorToBWNode_h_

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorToBWNode
 * @ingroup Node
 */
class PostprocessColorToBWNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorToBWNode)

private:

    float4          image;

};
CCL_NAMESPACE_END
#endif
