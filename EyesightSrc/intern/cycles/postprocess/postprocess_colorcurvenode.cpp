

#include "postprocess/postprocess_colorcurvenode.h"
#include "postprocess/postprocess_colorcurveoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessColorCurveNode)
{
    NodeType* type = NodeType::add("pp_color_curve", create, NodeType::POSTPROCESS);

    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(black_level, "BlackLevel", make_float4(0, 0, 0, 1));
    SOCKET_IN_COLOR4(white_level, "WhiteLevel", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    SOCKET_COLOR4_ARRAY(curves, "Curves", array<float4>());

    SOCKET_FLOAT(min_x, "MinX", 0.0f);
    SOCKET_FLOAT(max_x, "MaxX", 1.0f);
    SOCKET_FLOAT(min_y, "MinY", 0.0f);
    SOCKET_FLOAT(max_y, "MaxY", 1.0f);

    return type;
}


PostprocessColorCurveNode::PostprocessColorCurveNode()
    : PostprocessNode(node_type)
{
    fac = 1.f;
    image = make_float4(1, 1, 1, 1);
    black_level = make_float4(0, 0, 0, 1);
    white_level = make_float4(1, 1, 1, 1);
    min_x = 0.f;
    max_x = 1.f;
    min_y = 0.f;
    max_y = 1.f;
}

void PostprocessColorCurveNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	if (this->getInputSocket(2)->isLinked() || this->getInputSocket(3)->isLinked())
    {
		ColorCurveOperation *operation = new ColorCurveOperation();
		//operation->setCurveMapping((CurveMapping *)this->getbNode()->storage);
        operation->setCurveMapping(this->curves);
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
		converter.mapInputSocket(getInputSocket(3), operation->getInputSocket(3));
		
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
	}
	else {
		ConstantLevelColorCurveOperation *operation = new ConstantLevelColorCurveOperation();
		float col[4];
		this->getInputSocket(2)->getEditorValueColor(col);
		operation->setBlackLevel(col);
		this->getInputSocket(3)->getEditorValueColor(col);
		operation->setWhiteLevel(col);
		//operation->setCurveMapping((CurveMapping *)this->getbNode()->storage);
        operation->setCurveMapping(this->curves);
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
	}
}

CCL_NAMESPACE_END

