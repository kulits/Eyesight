

#include "postprocess/postprocess_switchnode.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessSwitchNode)
{
    NodeType* type = NodeType::add("pp_switch", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(check, "Check", false);

    SOCKET_IN_COLOR4(off, "Off", make_float4(.8f, .8f, .8f, 1.f));
    SOCKET_IN_COLOR4(on, "On", make_float4(.8f, .8f, .8f, 1.f));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessSwitchNode::PostprocessSwitchNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessSwitchNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	
	NodeOperationOutput *result;
    if (!check)
		result = converter.addInputProxy(getInputSocket(0), false);
	else
		result = converter.addInputProxy(getInputSocket(1), false);
	
	converter.mapOutputSocket(getOutputSocket(0), result);
}

CCL_NAMESPACE_END

