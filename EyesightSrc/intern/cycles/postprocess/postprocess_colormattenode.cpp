

#include "postprocess/postprocess_colormattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_colormatteoperation.h"
#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessColorMatteNode)
{
    NodeType* type = NodeType::add("pp_color_matte", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(color_hue, "H", 0.01f);
    SOCKET_FLOAT(color_saturation, "S", 0.1f);
    SOCKET_FLOAT(color_value, "V", 0.1f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(key_color, "KeyColor", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}


PostprocessColorMatteNode::PostprocessColorMatteNode() : PostprocessNode(node_type)
{
	/* pass */
}


void PostprocessColorMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocketImage = this->getInputSocket(0);
	PostprocessInput *inputSocketKey = this->getInputSocket(1);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);
	
	ConvertRGBToHSVOperation *operationRGBToHSV_Image = new ConvertRGBToHSVOperation();
	ConvertRGBToHSVOperation *operationRGBToHSV_Key = new ConvertRGBToHSVOperation();
	converter.addOperation(operationRGBToHSV_Image);
	converter.addOperation(operationRGBToHSV_Key);

    NodeChroma data;
    data.t1 = color_hue;
    data.t2 = color_saturation;
    data.t3 = color_value;
    data.fsize = 0.f;
    data.fstrength = 1.f;
	
	ColorMatteOperation *operation = new ColorMatteOperation();
    operation->setSettings(data);
	converter.addOperation(operation);
	
	SetAlphaOperation *operationAlpha = new SetAlphaOperation();
	converter.addOperation(operationAlpha);
	
	converter.mapInputSocket(inputSocketImage, operationRGBToHSV_Image->getInputSocket(0));
	converter.mapInputSocket(inputSocketKey, operationRGBToHSV_Key->getInputSocket(0));
	converter.addLink(operationRGBToHSV_Image->getOutputSocket(), operation->getInputSocket(0));
	converter.addLink(operationRGBToHSV_Key->getOutputSocket(), operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocketMatte, operation->getOutputSocket(0));
	
	converter.mapInputSocket(inputSocketImage, operationAlpha->getInputSocket(0));
	converter.addLink(operation->getOutputSocket(), operationAlpha->getInputSocket(1));
	converter.mapOutputSocket(outputSocketImage, operationAlpha->getOutputSocket());
//{{ robobeg : 2017-10-27	
	//converter.addPreview(operationAlpha->getOutputSocket());
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

