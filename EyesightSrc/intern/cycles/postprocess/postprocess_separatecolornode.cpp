

#include "postprocess/postprocess_separatecolornode.h"

#include "postprocess/postprocess_convertoperation.h"


CCL_NAMESPACE_BEGIN


PostprocessSeparateColorNode::PostprocessSeparateColorNode(const NodeType *node_type)
    : PostprocessNode(node_type)
{
}


void PostprocessSeparateColorNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessInput *imageSocket = this->getInputSocket(0);
	PostprocessOutput *outputRSocket = this->getOutputSocket(0);
	PostprocessOutput *outputGSocket = this->getOutputSocket(1);
	PostprocessOutput *outputBSocket = this->getOutputSocket(2);
	PostprocessOutput *outputASocket = this->getOutputSocket(3);
	
	NodeOperation *color_conv = getColorConverter(context);
	if (color_conv) {
		converter.addOperation(color_conv);
		
		converter.mapInputSocket(imageSocket, color_conv->getInputSocket(0));
	}
	
	{
		SeparateChannelOperation *operation = new SeparateChannelOperation();
		operation->setChannel(0);
		converter.addOperation(operation);
		
		if (color_conv)
			converter.addLink(color_conv->getOutputSocket(), operation->getInputSocket(0));
		else
			converter.mapInputSocket(imageSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputRSocket, operation->getOutputSocket(0));
	}
	
	{
		SeparateChannelOperation *operation = new SeparateChannelOperation();
		operation->setChannel(1);
		converter.addOperation(operation);
		
		if (color_conv)
			converter.addLink(color_conv->getOutputSocket(), operation->getInputSocket(0));
		else
			converter.mapInputSocket(imageSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputGSocket, operation->getOutputSocket(0));
	}
	
	{
		SeparateChannelOperation *operation = new SeparateChannelOperation();
		operation->setChannel(2);
		converter.addOperation(operation);
		
		if (color_conv)
			converter.addLink(color_conv->getOutputSocket(), operation->getInputSocket(0));
		else
			converter.mapInputSocket(imageSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputBSocket, operation->getOutputSocket(0));
	}
	
	{
		SeparateChannelOperation *operation = new SeparateChannelOperation();
		operation->setChannel(3);
		converter.addOperation(operation);
		
		if (color_conv)
			converter.addLink(color_conv->getOutputSocket(), operation->getInputSocket(0));
		else
			converter.mapInputSocket(imageSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputASocket, operation->getOutputSocket(0));
	}
}


NODE_DEFINE(PostprocessSeparateRGBANode)
{
    NodeType* type = NodeType::add("pp_seprgba", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_FLOAT(r, "R");
    SOCKET_OUT_FLOAT(g, "G");
    SOCKET_OUT_FLOAT(b, "B");
    SOCKET_OUT_FLOAT(a, "A");

    return type;
}


PostprocessSeparateRGBANode::PostprocessSeparateRGBANode() : PostprocessSeparateColorNode(node_type)
{
    /* pass */
}

void    PostprocessSeparateRGBANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessSeparateColorNode::convertToOperations(converter, context);
}

NodeOperation *PostprocessSeparateRGBANode::getColorConverter(const CompositorContext &/*context*/) const
{
	return NULL; /* no conversion needed */
}

NODE_DEFINE(PostprocessSeparateHSVANode)
{
    NodeType* type = NodeType::add("pp_sephsva", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_FLOAT(h, "H");
    SOCKET_OUT_FLOAT(s, "S");
    SOCKET_OUT_FLOAT(v, "V");
    SOCKET_OUT_FLOAT(a, "A");

    return type;
}


PostprocessSeparateHSVANode::PostprocessSeparateHSVANode() : PostprocessSeparateColorNode(node_type)
{
    /* pass */
}

void    PostprocessSeparateHSVANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessSeparateColorNode::convertToOperations(converter, context);
}


NodeOperation *PostprocessSeparateHSVANode::getColorConverter(const CompositorContext &/*context*/) const
{
	return new ConvertRGBToHSVOperation();
}


NODE_DEFINE(PostprocessSeparateYUVANode)
{
    NodeType* type = NodeType::add("pp_sepyuva", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_FLOAT(y, "Y");
    SOCKET_OUT_FLOAT(u, "U");
    SOCKET_OUT_FLOAT(v, "V");
    SOCKET_OUT_FLOAT(a, "A");

    return type;
}


PostprocessSeparateYUVANode::PostprocessSeparateYUVANode() : PostprocessSeparateColorNode(node_type)
{
    /* pass */
}

void    PostprocessSeparateYUVANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessSeparateColorNode::convertToOperations(converter, context);
}


NodeOperation *PostprocessSeparateYUVANode::getColorConverter(const CompositorContext &/*context*/) const
{
    return new ConvertRGBToYUVOperation();
}



NODE_DEFINE(PostprocessSeparateYCCANode)
{
    NodeType* type = NodeType::add("pp_sepycca", create, NodeType::POSTPROCESS);


    static NodeEnum ycc_mode_enum;
    ycc_mode_enum.insert("itubt601", YCC_MODE_ITUBT601);
    ycc_mode_enum.insert("itubt709", YCC_MODE_ITUBT709);
    ycc_mode_enum.insert("jfif", YCC_MODE_JFIF);
    SOCKET_ENUM(mode, "Mode", ycc_mode_enum, YCC_MODE_ITUBT601);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_OUT_FLOAT(y, "Y");
    SOCKET_OUT_FLOAT(cb, "Cb");
    SOCKET_OUT_FLOAT(cr, "Cr");
    SOCKET_OUT_FLOAT(a, "A");

    return type;
}


PostprocessSeparateYCCANode::PostprocessSeparateYCCANode() : PostprocessSeparateColorNode(node_type)
{
    /* pass */
}

void    PostprocessSeparateYCCANode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    PostprocessSeparateColorNode::convertToOperations(converter, context);
}



NodeOperation *PostprocessSeparateYCCANode::getColorConverter(const CompositorContext &/*context*/) const
{
	ConvertRGBToYCCOperation *operation = new ConvertRGBToYCCOperation();
	operation->setMode(mode);
	return operation;
}


CCL_NAMESPACE_END

