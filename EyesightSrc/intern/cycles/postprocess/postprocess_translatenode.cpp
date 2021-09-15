

#include "postprocess/postprocess_translatenode.h"

#include "postprocess/postprocess_translateoperation.h"
#include "postprocess/postprocess_wrapoperation.h"
#include "postprocess/postprocess_writebufferoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessTranslateNode)
{
    NodeType* type = NodeType::add("pp_translate", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_relative, "UseRelative", false);

    static NodeEnum wrap_axis_enum;
    wrap_axis_enum.insert("none", CMP_NODE_WRAP_NONE);
    wrap_axis_enum.insert("xaxis", CMP_NODE_WRAP_X);
    wrap_axis_enum.insert("yaxis", CMP_NODE_WRAP_Y);
    wrap_axis_enum.insert("both", CMP_NODE_WRAP_XY);
    SOCKET_ENUM(wrap_axis, "WrapAxis", wrap_axis_enum, CMP_NODE_WRAP_NONE);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(x, "X", 1.f);
    SOCKET_IN_FLOAT(y, "Y", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}




PostprocessTranslateNode::PostprocessTranslateNode() 
    : PostprocessNode(node_type)
{
	/* pass */

    use_relative = false;
    wrap_axis = CMP_NODE_WRAP_NONE;

    image = make_float4(1, 1, 1, 1);
    x = 1.f;
    y = 1.f;
}

void PostprocessTranslateNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	//bNode *bnode = this->getbNode();
	//NodeTranslateData *data = (NodeTranslateData *)bnode->storage;
	
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputXSocket = this->getInputSocket(1);
	PostprocessInput *inputYSocket = this->getInputSocket(2);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	TranslateOperation *operation = new TranslateOperation();
	//if (data->relative) 
    if ( use_relative )
    {
		//const RenderData *rd = context.getRenderData();
		//float fx = rd->xsch * rd->size / 100.0f;
		//float fy = rd->ysch * rd->size / 100.0f;
        float fx = (float) context.getBufferX();
        float fy = (float) context.getBufferY();
		
		operation->setFactorXY(fx, fy);
	}
	
	converter.addOperation(operation);
	converter.mapInputSocket(inputXSocket, operation->getInputSocket(1));
	converter.mapInputSocket(inputYSocket, operation->getInputSocket(2));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
	
	//if (data->wrap_axis) 
    if (wrap_axis != CMP_NODE_WRAP_NONE)
    {
		WriteBufferOperation *writeOperation = new WriteBufferOperation(COM_DT_COLOR);
		WrapOperation *wrapOperation = new WrapOperation(COM_DT_COLOR);
		wrapOperation->setMemoryProxy(writeOperation->getMemoryProxy());
        wrapOperation->setWrapping((int)wrap_axis);
		
		converter.addOperation(writeOperation);
		converter.addOperation(wrapOperation);
		converter.mapInputSocket(inputSocket, writeOperation->getInputSocket(0));
		converter.addLink(wrapOperation->getOutputSocket(), operation->getInputSocket(0));
	}
	else
    {
		converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	}
}


CCL_NAMESPACE_END

