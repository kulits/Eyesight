

#include "postprocess/postprocess_vectorblurnode.h"
//#include "dna_node_types.h"
#include "postprocess/postprocess_vectorbluroperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessVectorBlurNode)
{
    NodeType* type = NodeType::add("pp_vecblur", create, NodeType::POSTPROCESS);

    float4  image;
    float   z;
    float3  speed;

    SOCKET_INT(samples, "Samples", 32);
    SOCKET_INT(speed_min, "SpeedMin", 0);
    SOCKET_INT(speed_max, "SpeedMax", 0);
    SOCKET_FLOAT(factor, "Factor", 1.f);
    SOCKET_BOOLEAN(use_curved, "UseCurved", false);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_FLOAT(z, "Z", 0.0f);
    SOCKET_IN_VECTOR(speed, "Speed", make_float3(0, 0, 0));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessVectorBlurNode::PostprocessVectorBlurNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessVectorBlurNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    NodeBlurData data;
    data.samples = samples;
    data.minspeed = speed_min;
    data.maxspeed = speed_max;
    data.fac = factor;
    data.curved = use_curved;


	VectorBlurOperation *operation = new VectorBlurOperation();
    operation->setVectorBlurSettings(data);
	operation->setQuality(context.getQuality());
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
	converter.mapOutputSocket(getOutputSocket(), operation->getOutputSocket());
}

CCL_NAMESPACE_END

