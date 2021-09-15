

#include "postprocess/postprocess_colorrampnode.h"
#include "postprocess/postprocess_postprocess.h"
//#include "bke_node.h"
#include "postprocess/postprocess_colorrampoperation.h"
#include "postprocess/postprocess_convertoperation.h"
//#include "DNA_texture_types.h"
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessColorRampNode)
{
    NodeType* type = NodeType::add("pp_color_ramp", create, NodeType::POSTPROCESS);

    SOCKET_COLOR4_ARRAY(ramp, "Ramp", array<float4>());
    SOCKET_BOOLEAN(interpolate, "Interpolate", true);

    SOCKET_IN_FLOAT(fac, "Fac", 0.f);

    SOCKET_OUT_COLOR4(color, "Color");
    SOCKET_OUT_FLOAT(alpha, "Alpha");

    return type;
}


PostprocessColorRampNode::PostprocessColorRampNode()
    : PostprocessNode(node_type)
{
}


void PostprocessColorRampNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	PostprocessOutput *outputSocketAlpha = this->getOutputSocket(1);

	ColorRampOperation *operation = new ColorRampOperation();
    operation->setRamp(ramp, interpolate);
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));

    SeparateChannelOperation *operation2 = new SeparateChannelOperation();
    operation2->setChannel(3);
    converter.addOperation(operation2);

    converter.addLink(operation->getOutputSocket(), operation2->getInputSocket(0));
    converter.mapOutputSocket(outputSocketAlpha, operation2->getOutputSocket());

}

CCL_NAMESPACE_END

