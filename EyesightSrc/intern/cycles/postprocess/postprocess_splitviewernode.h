

#ifndef _POSTPROCESS_SplitViewerNode_h_
#define _POSTPROCESS_SplitViewerNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief SplitViewerNode
 * @ingroup Node
 */
class PostprocessSplitViewerNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessSplitViewerNode);

private:

    float4  image1;
    float4  image2;
};
CCL_NAMESPACE_END
#endif
