

#include "postprocess/postprocess_pixelatenode.h"

#include "postprocess/postprocess_pixelateoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessPixelateNode)
{
    NodeType* type = NodeType::add("pp_pixelate", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(color, "Color", make_float4(0, 0, 0, 1));

    SOCKET_OUT_COLOR4(color, "Color");

    return type;
}

PostprocessPixelateNode::PostprocessPixelateNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessPixelateNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
    SocketDataCategory datatype = inputSocket->getSocketDataCategory();
	
	if (inputSocket->isLinked()) 
    {
		PostprocessOutput *link = inputSocket->getLink();
        datatype = link->getSocketDataCategory();
	}

	PixelateOperation *operation = new PixelateOperation(datatype);
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

