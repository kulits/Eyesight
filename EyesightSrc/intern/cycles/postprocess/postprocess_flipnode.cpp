
#include "postprocess/postprocess_flipnode.h"

#include "postprocess/postprocess_flipoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessFlipNode)
{
    NodeType* type = NodeType::add("pp_flip", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum flip_axis_enum;
    flip_axis_enum.insert("x", FLIP_AXIS_X);
    flip_axis_enum.insert("y", FLIP_AXIS_Y);
    flip_axis_enum.insert("xy", FLIP_AXIS_XY);
    SOCKET_ENUM(axis, "Axis", flip_axis_enum, FLIP_AXIS_X);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1,1,1,1));
    SOCKET_OUT_FLOAT(image, "Image")

        return type;
}


PostprocessFlipNode::PostprocessFlipNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessFlipNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	FlipOperation *operation = new FlipOperation();
    switch (this->axis) {
        case FLIP_AXIS_X: /// @TODO: I didn't find any constants in the old implementation, should I introduce them.
			operation->setFlipX(true);
			operation->setFlipY(false);
			break;
        case FLIP_AXIS_Y:
			operation->setFlipX(false);
			operation->setFlipY(true);
			break;
        case FLIP_AXIS_XY:
        default:
			operation->setFlipX(true);
			operation->setFlipY(true);
			break;
	}
	
	converter.addOperation(operation);
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

