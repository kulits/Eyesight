

#include "postprocess/postprocess_colorspillnode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_colorspilloperation.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessColorSpillNode)
{
    NodeType* type = NodeType::add("pp_color_spill", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */


    static NodeEnum channel_rgb_enum;
    channel_rgb_enum.insert("r", CHANNEL_RGB_R);
    channel_rgb_enum.insert("g", CHANNEL_RGB_G);
    channel_rgb_enum.insert("b", CHANNEL_RGB_B);
    SOCKET_ENUM(channel, "Channel", channel_rgb_enum, CHANNEL_RGB_G);

    static NodeEnum limit_algorithm_enum;
    limit_algorithm_enum.insert("simple", LIMIT_ALGORITHM_SIMPLE);
    limit_algorithm_enum.insert("average", LIMIT_ALGORITHM_AVERAGE);
    SOCKET_ENUM(limit_method, "LimitMethod", limit_algorithm_enum, LIMIT_ALGORITHM_SIMPLE);

    SOCKET_ENUM(limit_channel, "LimitChannel", channel_rgb_enum, CHANNEL_RGB_R);
    SOCKET_FLOAT(ratio, "Ratio", 1.f);
    SOCKET_BOOLEAN(use_unspill, "UseUnspill", false);
    SOCKET_FLOAT(unspill_red, "UnspillRed", 0.f);
    SOCKET_FLOAT(unspill_green, "UnspillGreen", 0.f);
    SOCKET_FLOAT(unspill_blue, "UnspillBlue", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(fac, "Fac", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessColorSpillNode::PostprocessColorSpillNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessColorSpillNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
    NodeColorspill data;

    data.limchan = limit_channel;
    data.limscale = ratio;
    data.unspill = use_unspill;
    data.uspillr = unspill_red;
    data.uspillg = unspill_green;
    data.uspillb = unspill_blue;
	
	PostprocessInput *inputSocketImage = this->getInputSocket(0);
	PostprocessInput *inputSocketFac = this->getInputSocket(1);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	
	ColorSpillOperation *operation;
	operation = new ColorSpillOperation();
    operation->setSettings(data);
    operation->setSpillChannel(channel - 1); // Channel for spilling
    operation->setSpillMethod(limit_method); // Channel method
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocketImage, operation->getInputSocket(0));
	converter.mapInputSocket(inputSocketFac, operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocketImage, operation->getOutputSocket());
}

CCL_NAMESPACE_END

