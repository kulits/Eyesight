
#include "postprocess/postprocess_viewernode.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessViewerNode)
{
    NodeType* type = NodeType::add("pp_viewer", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0, 0, 0, 1));
    SOCKET_IN_FLOAT(alpha, "Alpha", 1.f);
    SOCKET_IN_FLOAT(z, "Z", 1.f);

    return type;
}



PostprocessViewerNode::PostprocessViewerNode() : PostprocessNode(node_type)
{
	/* pass */
    image = make_float4(0, 0, 0, 1);
    alpha = 1.f;
    z = 1.f;
}

void PostprocessViewerNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}

CCL_NAMESPACE_END

