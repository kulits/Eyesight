

#include "postprocess/postprocess_setalphanode.h"
#include "postprocess/postprocess_setalphaoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessSetAlphaNode)
{
    NodeType* type = NodeType::add("pp_setalpha", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(alpha, "Alpha", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessSetAlphaNode::PostprocessSetAlphaNode()
    : PostprocessNode(node_type)
{
}


void PostprocessSetAlphaNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	SetAlphaOperation *operation = new SetAlphaOperation();
	
	if (!this->getInputSocket(0)->isLinked() && this->getInputSocket(1)->isLinked()) {
		operation->setResolutionInputSocketIndex(1);
	}
	
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

