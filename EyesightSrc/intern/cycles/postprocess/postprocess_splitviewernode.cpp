

#include "postprocess/postprocess_splitviewernode.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessSplitViewerNode)
{
    NodeType* type = NodeType::add("pp_splitviewer", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image1, "Image", make_float4(0, 0, 0, 1));
    SOCKET_IN_COLOR4(image2, "Image", make_float4(0, 0, 0, 1));

    return type;
}



PostprocessSplitViewerNode::PostprocessSplitViewerNode() : PostprocessNode(node_type)
{
	/* pass */
    image1 = make_float4(0, 0, 0, 1);
    image2 = make_float4(0, 0, 0, 1);
}

void PostprocessSplitViewerNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}

CCL_NAMESPACE_END

