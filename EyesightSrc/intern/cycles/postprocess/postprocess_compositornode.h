

#ifndef _POSTPROCESS_CompositorNode_h_
#define _POSTPROCESS_CompositorNode_h_

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief CompositorNode
 * @ingroup Node
 */
class PostprocessCompositorNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessCompositorNode)

	//CompositorNode(bNode *editorNode);

private:

   bool                use_alpha;
   float4              image;
   float                alpha;
   float                z;
};
CCL_NAMESPACE_END
#endif
