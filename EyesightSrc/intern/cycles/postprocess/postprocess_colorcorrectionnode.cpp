

#include "postprocess/postprocess_colorcorrectionnode.h"
#include "postprocess/postprocess_colorcorrectionoperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessColorCorrectionNode)
{
    NodeType* type = NodeType::add("pp_colorcorrection", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    SOCKET_BOOLEAN(red, "Red", true);
    SOCKET_BOOLEAN(green, "Green", true);
    SOCKET_BOOLEAN(blue, "Blue", true);

    SOCKET_FLOAT(midtones_start, "MidtonesStart", 0.2f);
    SOCKET_FLOAT(midtones_end, "MidtonesEnd", 0.7f);

    SOCKET_FLOAT(master.saturation, "MasterSaturation", 1.f);
    SOCKET_FLOAT(master.contrast, "MasterContrast", 1.f);
    SOCKET_FLOAT(master.gamma, "MasterGamma", 1.f);
    SOCKET_FLOAT(master.gain, "MasterGain", 1.f);
    SOCKET_FLOAT(master.lift, "MasterLift", 0.f);

    SOCKET_FLOAT(shadows.saturation, "ShadowsSaturation", 1.f);
    SOCKET_FLOAT(shadows.contrast, "ShadowsContrast", 1.f);
    SOCKET_FLOAT(shadows.gamma, "ShadowsGamma", 1.f);
    SOCKET_FLOAT(shadows.gain, "ShadowsGain", 1.f);
    SOCKET_FLOAT(shadows.lift, "ShadowsLift", 0.f);

    SOCKET_FLOAT(midtones.saturation, "MidtonesSaturation", 1.f);
    SOCKET_FLOAT(midtones.contrast, "MidtonesContrast", 1.f);
    SOCKET_FLOAT(midtones.gamma, "MidtonesGamma", 1.f);
    SOCKET_FLOAT(midtones.gain, "MidtonesGain", 1.f);
    SOCKET_FLOAT(midtones.lift, "MidtonesLift", 0.f);

    SOCKET_FLOAT(highlights.saturation, "HighlightsSaturation", 1.f);
    SOCKET_FLOAT(highlights.contrast, "HighlightsContrast", 1.f);
    SOCKET_FLOAT(highlights.gamma, "HighlightsGamma", 1.f);
    SOCKET_FLOAT(highlights.gain, "HighlightsGain", 1.f);
    SOCKET_FLOAT(highlights.lift, "HighlightsLift", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(mask, "Mask", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessColorCorrectionNode::PostprocessColorCorrectionNode() : PostprocessNode(node_type)
{
}




void PostprocessColorCorrectionNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{

    NodeColorCorrection data;

    data.master = master;
    data.shadows = shadows;
    data.midtones = midtones;
    data.highlights = highlights;
    data.startmidtones = midtones_start;
    data.endmidtones = midtones_end;
	
	ColorCorrectionOperation *operation = new ColorCorrectionOperation();
    operation->setData(data);
	operation->setRedChannelEnabled(red);
	operation->setGreenChannelEnabled(green);
	operation->setBlueChannelEnabled(blue);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

