
#include "postprocess/postprocess_outputfilenode.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessOutputFileNode)
{
    NodeType* type = NodeType::add("pp_output_file", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0, 0, 0, 1));

    return type;
}


PostprocessOutputFileNode::PostprocessOutputFileNode() : PostprocessNode(node_type)
{
	/* pass */
    image = make_float4(0, 0, 0, 1);
}

void PostprocessOutputFileNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}

CCL_NAMESPACE_END

