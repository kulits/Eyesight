

#include "postprocess/postprocess_normalnode.h"
#include "postprocess/postprocess_postprocess.h"
//#include "bke_node.h"
#include "postprocess/postprocess_dotproductoperation.h"
#include "postprocess/postprocess_setvectoroperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessNormalNode)
{
    NodeType* type = NodeType::add("pp_normal", create, NodeType::POSTPROCESS);

    SOCKET_NORMAL(normal_out, "NormalOut", make_float3(0, 0, 1));

    SOCKET_IN_NORMAL(normal, "Normal", make_float3(0,0,0));

    SOCKET_OUT_NORMAL(normal, "Normal");
    SOCKET_OUT_FLOAT(dot, "Dot");

    return type;
}


PostprocessNormalNode::PostprocessNormalNode() : PostprocessNode(node_type)
{
}


void PostprocessNormalNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	PostprocessOutput *outputSocketDotproduct = this->getOutputSocket(1);
	
	SetVectorOperation *operationSet = new SetVectorOperation();

    float3 normalized = normalize(normal_out);

    operationSet->setX(normalized.x);
    operationSet->setY(normalized.y);
    operationSet->setZ(normalized.z);
	operationSet->setW(0.0f);
	converter.addOperation(operationSet);
	
	converter.mapOutputSocket(outputSocket, operationSet->getOutputSocket(0));
	
	DotproductOperation *operation = new DotproductOperation();
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.addLink(operationSet->getOutputSocket(0), operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocketDotproduct, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

