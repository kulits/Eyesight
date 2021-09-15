

#include "postprocess/postprocess_luminancemattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_luminancematteoperation.h"
#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessLuminanceMatteNode)
{
    NodeType* type = NodeType::add("pp_luma_matte", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(limit_max, "LimitMax", 1.0f);
    SOCKET_FLOAT(limit_min, "LimitMin", 0.0f);

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}


PostprocessLuminanceMatteNode::PostprocessLuminanceMatteNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessLuminanceMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);

    NodeChroma data;
    data.t1 = limit_max;
    data.t2 = limit_min;

	ConvertRGBToYUVOperation *rgbToYUV = new ConvertRGBToYUVOperation();
	LuminanceMatteOperation *operationSet = new LuminanceMatteOperation();
    operationSet->setSettings(data);
	converter.addOperation(rgbToYUV);
	converter.addOperation(operationSet);

	converter.mapInputSocket(inputSocket, rgbToYUV->getInputSocket(0));
	converter.addLink(rgbToYUV->getOutputSocket(), operationSet->getInputSocket(0));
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

