

#include "postprocess/postprocess_despecklenode.h"
//#include "dna_scene_types.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_despeckleoperation.h"
#include "util/util_bli_math_base.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessDespeckleNode)
{
    NodeType* type = NodeType::add("pp_despeckle", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(threshold, "Threshold", 0.5f);
    SOCKET_FLOAT(threshold_neighbor, "ThresholdNeighbor", 0.5f);

    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessDespeckleNode::PostprocessDespeckleNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDespeckleNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputImageSocket = this->getInputSocket(1);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	DespeckleOperation *operation = new DespeckleOperation();
    operation->setThreshold(threshold);
    operation->setThresholdNeighbor(threshold_neighbor);
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputImageSocket, operation->getInputSocket(0));
	converter.mapInputSocket(inputSocket, operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket());
//{{ robobeg : 2017-10-27	
	//converter.addPreview(operation->getOutputSocket(0));
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

