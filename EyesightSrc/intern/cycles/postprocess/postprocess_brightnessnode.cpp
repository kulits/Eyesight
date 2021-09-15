

#include "postprocess/postprocess_brightnessnode.h"
#include "postprocess/postprocess_brightnessoperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessBrightnessNode)
{
    NodeType* type = NodeType::add("pp_brightcontrast", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_premultiply,  "UsePremultiply", false);
    
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(bright, "Bright", 0.f);
    SOCKET_IN_FLOAT(contrast, "Contrast", 0.f);

    SOCKET_OUT_COLOR4(image, "Image");


    return type;
}


PostprocessBrightnessNode::PostprocessBrightnessNode() : PostprocessNode(node_type)
{
	/* pass */
    use_premultiply = false;

    image = make_float4(1, 1, 1, 1);
    bright = 0.f;
    contrast = 0.f;
}

void PostprocessBrightnessNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	BrightnessOperation *operation = new BrightnessOperation();
    operation->setUsePremultiply(use_premultiply);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

