

#include "postprocess/postprocess_invertnode.h"
#include "postprocess/postprocess_invertoperation.h"
#include "postprocess/postprocess_postprocess.h"
//#include "BKE_node.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessInvertNode)
{
    NodeType* type = NodeType::add("pp_invert", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(invert_rgb, "InvertRGB", false);
    SOCKET_BOOLEAN(invert_alpha, "InvertAlpha", false);

    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(color, "Color", make_float4(1, 1, 1, 1)); 

    SOCKET_OUT_COLOR4(color, "Color");

    return type;
}


PostprocessInvertNode::PostprocessInvertNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessInvertNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	InvertOperation *operation = new InvertOperation();

    operation->setColor(invert_rgb);
    operation->setAlpha(invert_alpha);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

