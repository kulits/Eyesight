

#ifndef _POSTPROCESS_TranslateNode_h_
#define _POSTPROCESS_TranslateNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief TranslateNode
 * @ingroup Node
 */
class PostprocessTranslateNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessTranslateNode)

private:

    bool            use_relative;
    EWrapType       wrap_axis;

    float4 image;
    float x;
    float y;

	//TranslateNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
};

CCL_NAMESPACE_END
#endif
