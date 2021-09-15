

#include "postprocess/postprocess_chromamattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_chromamatteoperation.h"
#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"
#include "util/util_bli_math_rotation.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessChromaMatteNode)
{
    NodeType* type = NodeType::add("pp_chroma_matte", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(tolerance_deg, "Acceptance", 30.f);
    SOCKET_FLOAT(threshold_deg, "Threshold", 10.f);
    SOCKET_FLOAT(lift, "Lift", 0.f);
    SOCKET_FLOAT(gain, "Falloff", 1.f);
    SOCKET_FLOAT(shadow_adjust, "ShadowAdjust", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(key_color, "KeyColor", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}


PostprocessChromaMatteNode::PostprocessChromaMatteNode() : PostprocessNode(node_type)
{
	/* pass */
}



void PostprocessChromaMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocketImage = this->getInputSocket(0);
	PostprocessInput *inputSocketKey = this->getInputSocket(1);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);
	
	ConvertRGBToYCCOperation *operationRGBToYCC_Image = new ConvertRGBToYCCOperation();
	ConvertRGBToYCCOperation *operationRGBToYCC_Key = new ConvertRGBToYCCOperation();
	operationRGBToYCC_Image->setMode(0); /* BLI_YCC_ITU_BT601 */
	operationRGBToYCC_Key->setMode(0); /* BLI_YCC_ITU_BT601 */
	converter.addOperation(operationRGBToYCC_Image);
	converter.addOperation(operationRGBToYCC_Key);


    NodeChroma data;
    data.t1 = DEG2RADF(tolerance_deg);
    data.t2 = DEG2RADF(threshold_deg);
    data.fsize = lift;
    data.fstrength = gain;
    data.t3 = shadow_adjust;
	
	ChromaMatteOperation *operation = new ChromaMatteOperation();
    operation->setSettings(data);
	converter.addOperation(operation);
	
	SetAlphaOperation *operationAlpha = new SetAlphaOperation();
	converter.addOperation(operationAlpha);
	
	converter.mapInputSocket(inputSocketImage, operationRGBToYCC_Image->getInputSocket(0));
	converter.mapInputSocket(inputSocketKey, operationRGBToYCC_Key->getInputSocket(0));
	converter.addLink(operationRGBToYCC_Image->getOutputSocket(), operation->getInputSocket(0));
	converter.addLink(operationRGBToYCC_Key->getOutputSocket(), operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocketMatte, operation->getOutputSocket());
	
	converter.mapInputSocket(inputSocketImage, operationAlpha->getInputSocket(0));
	converter.addLink(operation->getOutputSocket(), operationAlpha->getInputSocket(1));
	converter.mapOutputSocket(outputSocketImage, operationAlpha->getOutputSocket());
//{{ robobeg : 2017-10-27	
	//converter.addPreview(operationAlpha->getOutputSocket());
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

