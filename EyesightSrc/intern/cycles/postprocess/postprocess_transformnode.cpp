

#include "postprocess/postprocess_transformnode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_translateoperation.h"
#include "postprocess/postprocess_rotateoperation.h"
#include "postprocess/postprocess_scaleoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_setsampleroperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessTransformNode)
{
    NodeType* type = NodeType::add("pp_transform", create, NodeType::POSTPROCESS);

    static NodeEnum sampler_type_enum;
    sampler_type_enum.insert("nearest", COM_PS_NEAREST);
    sampler_type_enum.insert("bilinear", COM_PS_BILINEAR);
    sampler_type_enum.insert("bicubic", COM_PS_BICUBIC);
    SOCKET_ENUM(filter_type, "FilterType", sampler_type_enum, COM_PS_BILINEAR);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.8f, 0.8f, 0.8f, 1));
    SOCKET_IN_FLOAT(x, "X", 0.f);
    SOCKET_IN_FLOAT(y, "Y", 0.f);
    SOCKET_IN_FLOAT(angle, "Angle", 0.f);
    SOCKET_IN_FLOAT(scale, "Scale", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessTransformNode::PostprocessTransformNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessTransformNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *imageInput = this->getInputSocket(0);
	PostprocessInput *xInput = this->getInputSocket(1);
	PostprocessInput *yInput = this->getInputSocket(2);
	PostprocessInput *angleInput = this->getInputSocket(3);
	PostprocessInput *scaleInput = this->getInputSocket(4);
	
	ScaleOperation *scaleOperation = new ScaleOperation();
	converter.addOperation(scaleOperation);
	
	RotateOperation *rotateOperation = new RotateOperation();
	rotateOperation->setDoDegree2RadConversion(false);
	converter.addOperation(rotateOperation);
	
	TranslateOperation *translateOperation = new TranslateOperation();
	converter.addOperation(translateOperation);
	
	SetSamplerOperation *sampler = new SetSamplerOperation();
    sampler->setSampler(filter_type);
	converter.addOperation(sampler);
	
	converter.mapInputSocket(imageInput, sampler->getInputSocket(0));
	converter.addLink(sampler->getOutputSocket(), scaleOperation->getInputSocket(0));
	converter.mapInputSocket(scaleInput, scaleOperation->getInputSocket(1));
	converter.mapInputSocket(scaleInput, scaleOperation->getInputSocket(2)); // xscale = yscale
	
	converter.addLink(scaleOperation->getOutputSocket(), rotateOperation->getInputSocket(0));
	converter.mapInputSocket(angleInput, rotateOperation->getInputSocket(1));
	
	converter.addLink(rotateOperation->getOutputSocket(), translateOperation->getInputSocket(0));
	converter.mapInputSocket(xInput, translateOperation->getInputSocket(1));
	converter.mapInputSocket(yInput, translateOperation->getInputSocket(2));
	
	converter.mapOutputSocket(getOutputSocket(), translateOperation->getOutputSocket());
}

CCL_NAMESPACE_END

