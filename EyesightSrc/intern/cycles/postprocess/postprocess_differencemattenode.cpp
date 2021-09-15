
#include "postprocess/postprocess_differencemattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_differencematteoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessDifferenceMatteNode)
{
    NodeType* type = NodeType::add("pp_diff_matte", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(tolerance, "Tolerance", 0.1f);
    SOCKET_FLOAT(falloff, "Falloff", 0.1f);

    SOCKET_IN_COLOR4(image1, "Image1", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(image2, "Image2", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}


PostprocessDifferenceMatteNode::PostprocessDifferenceMatteNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDifferenceMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputSocket2 = this->getInputSocket(1);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);

    NodeChroma data;

    data.t1 = tolerance;
    data.t2 = falloff;

	DifferenceMatteOperation *operationSet = new DifferenceMatteOperation();
    operationSet->setSettings(data);
	converter.addOperation(operationSet);
	
	converter.mapInputSocket(inputSocket, operationSet->getInputSocket(0));
	converter.mapInputSocket(inputSocket2, operationSet->getInputSocket(1));
	converter.mapOutputSocket(outputSocketMatte, operationSet->getOutputSocket(0));

	SetAlphaOperation *operation = new SetAlphaOperation();
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.addLink(operationSet->getOutputSocket(), operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocketImage, operation->getOutputSocket());
//{{ robobeg : 2017-10-27	
	//converter.addPreview(operation->getOutputSocket());
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

