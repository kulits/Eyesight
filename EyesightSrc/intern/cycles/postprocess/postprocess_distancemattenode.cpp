

#include "postprocess/postprocess_distancemattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_distancergbmatteoperation.h"
#include "postprocess/postprocess_distanceyccmatteoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"
#include "postprocess/postprocess_convertoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessDistanceMatteNode)
{
    NodeType* type = NodeType::add("pp_distance_matte", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum color_space_enum;
    color_space_enum.insert("rgb", CMP_NODE_DISTANCE_MATTE_CS_RGB);
    color_space_enum.insert("ycc", CMP_NODE_DISTANCE_MATTE_CS_YCC);
    SOCKET_ENUM(channel, "Channel", color_space_enum, CMP_NODE_DISTANCE_MATTE_CS_RGB);

    SOCKET_FLOAT(tolerance, "Tolerance", 0.1f);
    SOCKET_FLOAT(falloff, "Falloff", 0.1f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(key_color, "KeyColor", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}


PostprocessDistanceMatteNode::PostprocessDistanceMatteNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDistanceMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	
	PostprocessInput *inputSocketImage = this->getInputSocket(0);
	PostprocessInput *inputSocketKey = this->getInputSocket(1);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);
	
	SetAlphaOperation *operationAlpha = new SetAlphaOperation();
	converter.addOperation(operationAlpha);

    NodeChroma data;
    data.channel = (short)channel;
    data.t1 = tolerance;
    data.t2 = falloff;
	
	/* work in RGB color space */
	NodeOperation *operation;
    if (channel == CMP_NODE_DISTANCE_MATTE_CS_RGB)
    {
		DistanceRGBMatteOperation *matte = new DistanceRGBMatteOperation();
        matte->setSettings(data);
		converter.addOperation(matte);
		
		converter.mapInputSocket(inputSocketImage, matte->getInputSocket(0));
		converter.mapInputSocket(inputSocketImage, operationAlpha->getInputSocket(0));
		
		converter.mapInputSocket(inputSocketKey, matte->getInputSocket(1));
		
		operation = matte;
	}
	/* work in YCbCr color space */
	else {
		DistanceYCCMatteOperation *matte = new DistanceYCCMatteOperation();
        matte->setSettings(data);
		converter.addOperation(matte);
		
		ConvertRGBToYCCOperation *operationYCCImage = new ConvertRGBToYCCOperation();
		ConvertRGBToYCCOperation *operationYCCMatte = new ConvertRGBToYCCOperation();
		operationYCCImage->setMode(0);  /* BLI_YCC_ITU_BT601 */
		operationYCCMatte->setMode(0);  /* BLI_YCC_ITU_BT601 */
		converter.addOperation(operationYCCImage);
		converter.addOperation(operationYCCMatte);
		
		converter.mapInputSocket(inputSocketImage, operationYCCImage->getInputSocket(0));
		converter.addLink(operationYCCImage->getOutputSocket(), matte->getInputSocket(0));
		converter.addLink(operationYCCImage->getOutputSocket(), operationAlpha->getInputSocket(0));
		
		converter.mapInputSocket(inputSocketKey, operationYCCMatte->getInputSocket(0));
		converter.addLink(operationYCCMatte->getOutputSocket(), matte->getInputSocket(1));
		
		operation = matte;
	}
	
	converter.mapOutputSocket(outputSocketMatte, operation->getOutputSocket(0));
	converter.addLink(operation->getOutputSocket(), operationAlpha->getInputSocket(1));
	
    if (channel != CMP_NODE_DISTANCE_MATTE_CS_RGB)
    {
		ConvertYCCToRGBOperation *inv_convert = new ConvertYCCToRGBOperation();
		inv_convert->setMode(0); /* BLI_YCC_ITU_BT601 */

		converter.addOperation(inv_convert);
		converter.addLink(operationAlpha->getOutputSocket(0), inv_convert->getInputSocket(0));
		converter.mapOutputSocket(outputSocketImage, inv_convert->getOutputSocket());
//{{ robobeg : 2017-10-27
		//converter.addPreview(inv_convert->getOutputSocket());
//}} robobeg : 2017-10-27
	}
	else {
		converter.mapOutputSocket(outputSocketImage, operationAlpha->getOutputSocket());
//{{ robobeg : 2017-10-27
		//converter.addPreview(operationAlpha->getOutputSocket());
//}} robobeg : 2017-10-27
	}
}

CCL_NAMESPACE_END

