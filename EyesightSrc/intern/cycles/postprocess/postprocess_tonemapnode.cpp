

#include "postprocess/postprocess_tonemapnode.h"
#include "postprocess/postprocess_tonemapoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessTonemapNode)
{
    NodeType* type = NodeType::add("pp_tonemap", create, NodeType::POSTPROCESS);

    enum ETonemapType
    {
        TONEMAP_TYPE_RH_SIMPLE = 0,
        TONEMAP_TYPE_RD_PHOTORECEPTOR = 1,
    };

    static NodeEnum tonemap_type_enum;
    tonemap_type_enum.insert("rh_simple", TONEMAP_TYPE_RH_SIMPLE);
    tonemap_type_enum.insert("rd_photoreceptor", TONEMAP_TYPE_RD_PHOTORECEPTOR);
    SOCKET_ENUM(tonemap_type, "TonemapType", tonemap_type_enum, TONEMAP_TYPE_RD_PHOTORECEPTOR);

    SOCKET_FLOAT(key, "Key", 0.18f);
    SOCKET_FLOAT(offset, "Offset", 1.f);
    SOCKET_FLOAT(gamma, "Gamma", 1.f);
    SOCKET_FLOAT(intensity, "Intensity", 0.f);
    SOCKET_FLOAT(contrast, "Contrast", 0.f);
    SOCKET_FLOAT(adaptation, "Adaptation", 1.f);
    SOCKET_FLOAT(correction, "ColorCorrection", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessTonemapNode::PostprocessTonemapNode() : PostprocessNode(node_type)
{
	/* pass */

    tonemap_type = TONEMAP_TYPE_RD_PHOTORECEPTOR;
    key = 0.18f;
    offset = 1.f;
    gamma = 1.f;
    intensity = 0.f;
    contrast = 0.f;
    adaptation = 1.f;
    correction = 0.f;

    image = make_float4(1, 1, 1, 1);
}

void PostprocessTonemapNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
    NodeTonemap data;
    data.type = (int)tonemap_type;
    data.key = key;
    data.offset = offset;
    data.gamma = gamma;
    data.f = intensity;
    data.m = contrast;
    data.a = adaptation;
    data.c = correction;
	
    TonemapOperation *operation = tonemap_type == TONEMAP_TYPE_RD_PHOTORECEPTOR ? new PhotoreceptorTonemapOperation() : new TonemapOperation();
	operation->setData(data);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

