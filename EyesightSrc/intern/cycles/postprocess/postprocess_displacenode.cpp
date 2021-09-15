

#include "postprocess/postprocess_displacenode.h"
#include "postprocess/postprocess_displaceoperation.h"
#include "postprocess/postprocess_displacesimpleoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessDisplaceNode)
{
    NodeType* type = NodeType::add("pp_displace", create, NodeType::POSTPROCESS);


    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_VECTOR(vector, "Vector", make_float3(1, 0,0));
    SOCKET_IN_FLOAT(x_scale, "XScale", 0.f);
    SOCKET_IN_FLOAT(y_scale, "YScale", 0.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessDisplaceNode::PostprocessDisplaceNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDisplaceNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	NodeOperation *operation;
	if (context.getQuality() == COM_QUALITY_LOW)
		operation = new DisplaceSimpleOperation();
	else
		operation = new DisplaceOperation();
	converter.addOperation(operation);

	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
	converter.mapInputSocket(getInputSocket(3), operation->getInputSocket(3));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

