

#ifndef _POSTPROCESS_MixNode_h_
#define _POSTPROCESS_MixNode_h_

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief MixNode
 * @ingroup Node
 */
class PostprocessMixNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMixNode)

	//PostprocessMixNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

public:
    PostprocessMix  blend_type;
    bool            use_alpha;
    bool            use_clamp;
    float4          image1;
    float4          image2;
    float           fac;
};
CCL_NAMESPACE_END
#endif
