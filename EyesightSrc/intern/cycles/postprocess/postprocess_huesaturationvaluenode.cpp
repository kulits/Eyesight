

#include "postprocess/postprocess_huesaturationvaluenode.h"

#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_mixoperation.h"
#include "postprocess/postprocess_setcoloroperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_changehsvoperation.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessHueSaturationValueNode)
{
    NodeType* type = NodeType::add("pp_hue_sat", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(hue, "Hue", 0.5f);
    SOCKET_IN_FLOAT(saturation, "Saturation", 1.f);
    SOCKET_IN_FLOAT(value, "Value", 1.f);
    SOCKET_IN_FLOAT(fac, "Fac", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessHueSaturationValueNode::PostprocessHueSaturationValueNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessHueSaturationValueNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *colorSocket = this->getInputSocket(0);
	PostprocessInput *hueSocket = this->getInputSocket(1);
	PostprocessInput *saturationSocket = this->getInputSocket(2);
	PostprocessInput *valueSocket = this->getInputSocket(3);
	PostprocessInput *facSocket = this->getInputSocket(4);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);

	ConvertRGBToHSVOperation *rgbToHSV = new ConvertRGBToHSVOperation();
	converter.addOperation(rgbToHSV);
	
	ConvertHSVToRGBOperation *hsvToRGB = new ConvertHSVToRGBOperation();
	converter.addOperation(hsvToRGB);
	
	ChangeHSVOperation *changeHSV = new ChangeHSVOperation();
	converter.mapInputSocket(hueSocket, changeHSV->getInputSocket(1));
	converter.mapInputSocket(saturationSocket, changeHSV->getInputSocket(2));
	converter.mapInputSocket(valueSocket, changeHSV->getInputSocket(3));
	converter.addOperation(changeHSV);
	
	MixBlendOperation *blend = new MixBlendOperation();
	blend->setResolutionInputSocketIndex(1);
	converter.addOperation(blend);

	converter.mapInputSocket(colorSocket, rgbToHSV->getInputSocket(0));
	converter.addLink(rgbToHSV->getOutputSocket(), changeHSV->getInputSocket(0));
	converter.addLink(changeHSV->getOutputSocket(), hsvToRGB->getInputSocket(0));
	converter.addLink(hsvToRGB->getOutputSocket(), blend->getInputSocket(2));
	converter.mapInputSocket(colorSocket, blend->getInputSocket(1));
	converter.mapInputSocket(facSocket, blend->getInputSocket(0));
	converter.mapOutputSocket(outputSocket, blend->getOutputSocket());
}

CCL_NAMESPACE_END

