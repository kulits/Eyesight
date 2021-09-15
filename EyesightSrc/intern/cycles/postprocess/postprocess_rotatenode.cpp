

#include "postprocess/postprocess_rotatenode.h"

#include "postprocess/postprocess_rotateoperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_setsampleroperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessRotateNode)
{
    NodeType* type = NodeType::add("pp_rotate", create, NodeType::POSTPROCESS);

    static NodeEnum sampler_type_enum;
    sampler_type_enum.insert("nearest", COM_PS_NEAREST);
    sampler_type_enum.insert("bilinear", COM_PS_BILINEAR);
    sampler_type_enum.insert("bicubic", COM_PS_BICUBIC);
    SOCKET_ENUM(filter_type, "FilterType", sampler_type_enum, COM_PS_BILINEAR);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(degr, "Degr", 0.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessRotateNode::PostprocessRotateNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessRotateNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputDegreeSocket = this->getInputSocket(1);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	RotateOperation *operation = new RotateOperation();
	SetSamplerOperation *sampler = new SetSamplerOperation();
    sampler->setSampler(filter_type);
	
	converter.addOperation(sampler);
	converter.addOperation(operation);
	
	converter.addLink(sampler->getOutputSocket(), operation->getInputSocket(0));
	converter.mapInputSocket(inputSocket, sampler->getInputSocket(0));
	converter.mapInputSocket(inputDegreeSocket, operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

