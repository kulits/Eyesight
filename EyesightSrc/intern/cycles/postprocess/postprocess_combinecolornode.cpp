

#include "postprocess/postprocess_combinecolornode.h"

#include "postprocess/postprocess_convertoperation.h"

CCL_NAMESPACE_BEGIN


PostprocessCombineColorNode::PostprocessCombineColorNode(const NodeType *node_type)
: PostprocessNode(node_type)
{
}

void PostprocessCombineColorNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessInput *inputRSocket = this->getInputSocket(0);
	PostprocessInput *inputGSocket = this->getInputSocket(1);
	PostprocessInput *inputBSocket = this->getInputSocket(2);
	PostprocessInput *inputASocket = this->getInputSocket(3);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	CombineChannelsOperation *operation = new CombineChannelsOperation();
	if (inputRSocket->isLinked()) {
		operation->setResolutionInputSocketIndex(0);
	}
	else if (inputGSocket->isLinked()) {
		operation->setResolutionInputSocketIndex(1);
	}
	else if (inputBSocket->isLinked()) {
		operation->setResolutionInputSocketIndex(2);
	}
	else {
		operation->setResolutionInputSocketIndex(3);
	}
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputRSocket, operation->getInputSocket(0));
	converter.mapInputSocket(inputGSocket, operation->getInputSocket(1));
	converter.mapInputSocket(inputBSocket, operation->getInputSocket(2));
	converter.mapInputSocket(inputASocket, operation->getInputSocket(3));
	
	NodeOperation *color_conv = getColorConverter(context);
	if (color_conv) {
		converter.addOperation(color_conv);
		
		converter.addLink(operation->getOutputSocket(), color_conv->getInputSocket(0));
		converter.mapOutputSocket(outputSocket, color_conv->getOutputSocket());
	}
	else {
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket());
	}
}

NODE_DEFINE(PostprocessCombineRGBANode)
{
    NodeType* type = NodeType::add("pp_combrgba", create, NodeType::POSTPROCESS);

    SOCKET_IN_FLOAT(r, "R", 0.f);
    SOCKET_IN_FLOAT(g, "G", 0.f);
    SOCKET_IN_FLOAT(b, "B", 0.f);
    SOCKET_IN_FLOAT(a, "A", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessCombineRGBANode::PostprocessCombineRGBANode() : PostprocessCombineColorNode(node_type)
{
    /* pass */
}

void    PostprocessCombineRGBANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessCombineColorNode::convertToOperations(converter, context);
}


NodeOperation *PostprocessCombineRGBANode::getColorConverter(const CompositorContext &/*context*/) const
{
	return NULL; /* no conversion needed */
}

NODE_DEFINE(PostprocessCombineHSVANode)
{
    NodeType* type = NodeType::add("pp_combhsva", create, NodeType::POSTPROCESS);

    SOCKET_IN_FLOAT(h, "H", 0.f);
    SOCKET_IN_FLOAT(s, "S", 0.f);
    SOCKET_IN_FLOAT(v, "V", 0.f);
    SOCKET_IN_FLOAT(a, "A", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessCombineHSVANode::PostprocessCombineHSVANode() : PostprocessCombineColorNode(node_type)
{
    /* pass */
}

void    PostprocessCombineHSVANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessCombineColorNode::convertToOperations(converter, context);
}



NodeOperation *PostprocessCombineHSVANode::getColorConverter(const CompositorContext &/*context*/) const
{
	return new ConvertHSVToRGBOperation();
}

NODE_DEFINE(PostprocessCombineYCCANode)
{
    NodeType* type = NodeType::add("pp_combycca", create, NodeType::POSTPROCESS);

    static NodeEnum ycc_mode_enum;
    ycc_mode_enum.insert("itubt601", YCC_MODE_ITUBT601);
    ycc_mode_enum.insert("itubt709", YCC_MODE_ITUBT709);
    ycc_mode_enum.insert("jfif", YCC_MODE_JFIF);
    SOCKET_ENUM(mode, "Mode", ycc_mode_enum, YCC_MODE_ITUBT601);

    SOCKET_IN_FLOAT(y, "Y", 0.f);
    SOCKET_IN_FLOAT(cb, "Cb", 0.5f);
    SOCKET_IN_FLOAT(cr, "Cr", 0.5f);
    SOCKET_IN_FLOAT(a, "A", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessCombineYCCANode::PostprocessCombineYCCANode() : PostprocessCombineColorNode(node_type)
{
    /* pass */
}


void    PostprocessCombineYCCANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessCombineColorNode::convertToOperations(converter, context);
}


NodeOperation *PostprocessCombineYCCANode::getColorConverter(const CompositorContext &/*context*/) const
{
	ConvertYCCToRGBOperation *operation = new ConvertYCCToRGBOperation();
	operation->setMode(mode);
	return operation;
}


NODE_DEFINE(PostprocessCombineYUVANode)
{
    NodeType* type = NodeType::add("pp_combyuva", create, NodeType::POSTPROCESS);

    SOCKET_IN_FLOAT(y, "Y", 0.f);
    SOCKET_IN_FLOAT(u, "U", 0.f);
    SOCKET_IN_FLOAT(v, "V", 0.f);
    SOCKET_IN_FLOAT(a, "A", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessCombineYUVANode::PostprocessCombineYUVANode() : PostprocessCombineColorNode(node_type)
{
    /* pass */
}

void    PostprocessCombineYUVANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessCombineColorNode::convertToOperations(converter, context);
}


NodeOperation *PostprocessCombineYUVANode::getColorConverter(const CompositorContext &/*context*/) const
{
	return new ConvertYUVToRGBOperation();
}

CCL_NAMESPACE_END

