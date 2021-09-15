

#ifndef _POSTPROCESS_ViewerNode_h_
#define _POSTPROCESS_ViewerNode_h_

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ViewerNode
 * @ingroup Node
 */
class PostprocessViewerNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessViewerNode);

private:

    float4      image;
    float       alpha;
    float       z;
};

CCL_NAMESPACE_END
#endif
