

#include "postprocess/postprocess_scalenode.h"

#include "postprocess/postprocess_scaleoperation.h"
#include "postprocess/postprocess_postprocess.h"
//#include "bke_node.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_setsampleroperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessScaleNode)
{
    NodeType* type = NodeType::add("pp_scale", create, NodeType::POSTPROCESS);

    static NodeEnum space_enum;
    space_enum.insert("relative", POSTPROCESS_SCALE_SPACE_RELATIVE);
    space_enum.insert("absolute", POSTPROCESS_SCALE_SPACE_ABSOLUTE);
    space_enum.insert("scene_size", POSTPROCESS_SCALE_SPACE_SCENEPERCENT);
    space_enum.insert("render_size", POSTPROCESS_SCALE_SPACE_RENDERPERCENT);
    SOCKET_ENUM(space, "Space", space_enum, POSTPROCESS_SCALE_SPACE_RELATIVE);

    static NodeEnum framemethod_enum;
    framemethod_enum.insert("stretch", POSTPROCESS_SCALE_FRAME_METHOD_STRETCH);
    framemethod_enum.insert("fit", POSTPROCESS_SCALE_FRAME_METHOD_FIT);
    framemethod_enum.insert("crop", POSTPROCESS_SCALE_FRAME_METHOD_CROP);
    SOCKET_ENUM(frame_method, "FrameMethod", framemethod_enum, POSTPROCESS_SCALE_FRAME_METHOD_STRETCH);

    SOCKET_FLOAT(offset_x, "OffsetX", 0.f);
    SOCKET_FLOAT(offset_y, "OffsetY", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(x, "X", 1.f);
    SOCKET_IN_FLOAT(y, "Y", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessScaleNode::PostprocessScaleNode() 
    : PostprocessNode(node_type)
{
}


void PostprocessScaleNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	//bNode *bnode = this->getbNode();
	
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputXSocket = this->getInputSocket(1);
	PostprocessInput *inputYSocket = this->getInputSocket(2);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);

    switch (space)
    {
    case POSTPROCESS_SCALE_SPACE_RELATIVE:
	{
		ScaleOperation *operation = new ScaleOperation();
		converter.addOperation(operation);
			
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
		converter.mapInputSocket(inputXSocket, operation->getInputSocket(1));
		converter.mapInputSocket(inputYSocket, operation->getInputSocket(2));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));

        operation->setVariableSize(inputXSocket->isLinked() ||
            inputYSocket->isLinked());

		break;
	}
    case POSTPROCESS_SCALE_SPACE_SCENEPERCENT:
	{
		SetValueOperation *scaleXFactorOperation = new SetValueOperation();
        SetValueOperation *scaleYFactorOperation = new SetValueOperation();
        scaleXFactorOperation->setValue((float)context.getBufferX() / (float)context.getResolutionX() );
        scaleYFactorOperation->setValue((float)context.getBufferY() / (float)context.getResolutionY() );
        converter.addOperation(scaleXFactorOperation);
        converter.addOperation(scaleYFactorOperation);
			
		ScaleOperation *operation = new ScaleOperation();
		converter.addOperation(operation);
			
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
        converter.addLink(scaleXFactorOperation->getOutputSocket(), operation->getInputSocket(1));
        converter.addLink(scaleYFactorOperation->getOutputSocket(), operation->getInputSocket(2));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));

        operation->setVariableSize(inputXSocket->isLinked() ||
            inputYSocket->isLinked());

		break;
	}
    case POSTPROCESS_SCALE_SPACE_RENDERPERCENT:
	{
		//const RenderData *rd = context.getRenderData();
		ScaleFixedSizeOperation *operation = new ScaleFixedSizeOperation();
		/* framing options */
		//operation->setIsAspect((bnode->custom2 & CMP_SCALE_RENDERSIZE_FRAME_ASPECT) != 0);
        operation->setIsAspect(frame_method == POSTPROCESS_SCALE_FRAME_METHOD_FIT || frame_method == POSTPROCESS_SCALE_FRAME_METHOD_CROP);
		//operation->setIsCrop((bnode->custom2 & CMP_SCALE_RENDERSIZE_FRAME_CROP) != 0);
        operation->setIsCrop(frame_method == POSTPROCESS_SCALE_FRAME_METHOD_CROP);
		//operation->setOffset(bnode->custom3, bnode->custom4);
        operation->setOffset(offset_x, offset_y);
		//operation->setNewWidth(rd->xsch * rd->size / 100.0f);
		//operation->setNewHeight(rd->ysch * rd->size / 100.0f);
        operation->setNewWidth( context.getBufferX() );
        operation->setNewHeight(context.getBufferY() );

		operation->getInputSocket(0)->setResizeMode(COM_SC_NO_RESIZE);
		converter.addOperation(operation);
			
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));

        operation->setVariableSize(inputXSocket->isLinked() ||
            inputYSocket->isLinked());

		break;
	}
    case POSTPROCESS_SCALE_SPACE_ABSOLUTE:
	{
		/* TODO: what is the use of this one.... perhaps some issues when the ui was updated... */
		ScaleAbsoluteOperation *operation = new ScaleAbsoluteOperation();
		converter.addOperation(operation);
			
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
		converter.mapInputSocket(inputXSocket, operation->getInputSocket(1));
		converter.mapInputSocket(inputYSocket, operation->getInputSocket(2));
		converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));

        operation->setVariableSize(inputXSocket->isLinked() ||
            inputYSocket->isLinked());

		break;
	}
	}
}

CCL_NAMESPACE_END

