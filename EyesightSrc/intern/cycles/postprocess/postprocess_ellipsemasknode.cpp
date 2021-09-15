

#include "postprocess/postprocess_ellipsemasknode.h"
#include "postprocess/postprocess_ellipsemaskoperation.h"
#include "postprocess/postprocess_postprocess.h"

#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_scaleoperation.h"
#include "util/util_bli_math_rotation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessEllipseMaskNode)
{
    NodeType* type = NodeType::add("pp_ellipsemask", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum mask_type_enum;
    mask_type_enum.insert("add", CMP_NODE_MASKTYPE_ADD);
    mask_type_enum.insert("subtract", CMP_NODE_MASKTYPE_SUBTRACT);
    mask_type_enum.insert("multiply", CMP_NODE_MASKTYPE_MULTIPLY);
    mask_type_enum.insert("not", CMP_NODE_MASKTYPE_NOT);
    SOCKET_ENUM(mask_type, "MaskType", mask_type_enum, CMP_NODE_MASKTYPE_ADD);

    SOCKET_FLOAT(x, "X", 0.5f);
    SOCKET_FLOAT(y, "Y", 0.5f);
    SOCKET_FLOAT(width, "Width", 0.2f);
    SOCKET_FLOAT(height, "Height", 0.1f);
    SOCKET_FLOAT(rotation_deg, "RotationDeg", 0.f);

    SOCKET_IN_FLOAT(mask, "Mask", 0.f);
    SOCKET_IN_FLOAT(value, "Value", 1.f);
    SOCKET_OUT_FLOAT(mask, "Mask")

    return type;
}


PostprocessEllipseMaskNode::PostprocessEllipseMaskNode() 
    : PostprocessNode(node_type)
{
	/* pass */
    mask_type = CMP_NODE_MASKTYPE_ADD;
    x = 0.5f;
    y = 0.5f;
    width = 0.2f;
    height = 0.1f;
    rotation_deg = 0.f;
    mask = 0.f;
    value = 1.f;
}

void PostprocessEllipseMaskNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	EllipseMaskOperation *operation;
	operation = new EllipseMaskOperation();

    NodeMask info;
    info.mask_type = mask_type;
    info.x = x;
    info.y = y;
    info.width = width;
    info.height = height;
    info.rotation = DEG2RADF(rotation_deg);

    operation->setData(info);
	converter.addOperation(operation);
	
	if (inputSocket->isLinked()) 
    {
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket());
	}
	else
    {
		/* Value operation to produce original transparent image */
		SetValueOperation *valueOperation = new SetValueOperation();
		valueOperation->setValue(0.0f);
		converter.addOperation(valueOperation);

		/* Scale that image up to render resolution */
		ScaleFixedSizeOperation *scaleOperation = new ScaleFixedSizeOperation();
		scaleOperation->setIsAspect(false);
		scaleOperation->setIsCrop(false);
		scaleOperation->setOffset(0.0f, 0.0f);
		scaleOperation->setNewWidth(context.getBufferX());
        scaleOperation->setNewHeight(context.getBufferY());
		scaleOperation->getInputSocket(0)->setResizeMode(COM_SC_NO_RESIZE);
		converter.addOperation(scaleOperation);

		converter.addLink(valueOperation->getOutputSocket(0), scaleOperation->getInputSocket(0));
		converter.addLink(scaleOperation->getOutputSocket(0), operation->getInputSocket(0));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
	}
	
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
}

CCL_NAMESPACE_END

