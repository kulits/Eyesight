

#include "postprocess/postprocess_viewlevelsnode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_calculatemeanoperation.h"
#include "postprocess/postprocess_calculatestandarddeviationoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessViewLevelsNode)
{
    NodeType* type = NodeType::add("pp_levels", create, NodeType::POSTPROCESS);

    enum EViewLevelsChannelType
    {
        VIEWLEVELS_CHANNEL_COMBINED_RGB = 1,
        VIEWLEVELS_CHANNEL_RED = 2,
        VIEWLEVELS_CHANNEL_GREEN = 3,
        VIEWLEVELS_CHANNEL_BLUE = 4,
        VIEWLEVELS_CHANNEL_LUMINANCE = 5,
    };


    static NodeEnum channel_enum;
    channel_enum.insert("combined_rgb", VIEWLEVELS_CHANNEL_COMBINED_RGB);
    channel_enum.insert("red", VIEWLEVELS_CHANNEL_RED);
    channel_enum.insert("green", VIEWLEVELS_CHANNEL_GREEN);
    channel_enum.insert("blue", VIEWLEVELS_CHANNEL_BLUE);
    channel_enum.insert("luminance", VIEWLEVELS_CHANNEL_LUMINANCE);
    SOCKET_ENUM(channel, "Channel", channel_enum, VIEWLEVELS_CHANNEL_COMBINED_RGB);


    SOCKET_IN_COLOR4(image, "Image", make_float4(0, 0, 0, 1));

    SOCKET_OUT_FLOAT(mean, "Mean");
    SOCKET_OUT_FLOAT(std_dev, "StdDev");

    return type;
}



PostprocessViewLevelsNode::PostprocessViewLevelsNode() : PostprocessNode(node_type)
{
	/* pass */

}

void PostprocessViewLevelsNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *input = this->getInputSocket(0);
	if (input->isLinked()) 
    {
		// add preview to inputSocket;
		
		/* calculate mean operation */
		{
			CalculateMeanOperation *operation = new CalculateMeanOperation();
            operation->setSetting(channel);
			
			converter.addOperation(operation);
			converter.mapInputSocket(input, operation->getInputSocket(0));
			converter.mapOutputSocket(this->getOutputSocket(0), operation->getOutputSocket());
		}

		/* calculate standard deviation operation */
		{
			CalculateStandardDeviationOperation *operation = new CalculateStandardDeviationOperation();
            operation->setSetting(channel);
			
			converter.addOperation(operation);
			converter.mapInputSocket(input, operation->getInputSocket(0));
			converter.mapOutputSocket(this->getOutputSocket(1), operation->getOutputSocket());
		}
	}
	else 
    {
		converter.addOutputValue(getOutputSocket(0), 0.0f);
		converter.addOutputValue(getOutputSocket(1), 0.0f);
	}
}

CCL_NAMESPACE_END

