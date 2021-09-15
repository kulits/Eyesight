

#include "postprocess/postprocess_defocusnode.h"
//#include "dna_scene_types.h"
//#include "dna_camera_types.h"
//#include "dna_object_types.h"
//#include "dna_node_types.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_convertdepthtoradiusoperation.h"
#include "postprocess/postprocess_variablesizebokehbluroperation.h"
#include "postprocess/postprocess_bokehimageoperation.h"
#include "postprocess/postprocess_mathbaseoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_gammacorrectoperation.h"
#include "postprocess/postprocess_fastgaussianbluroperation.h"

#include "util/util_bli_math_rotation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessDefocusNode)
{
    NodeType* type = NodeType::add("pp_defocus", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum bokeh_enum;
    bokeh_enum.insert("octagon", 8);
    bokeh_enum.insert("heptagon", 7);
    bokeh_enum.insert("hexagon", 6);
    bokeh_enum.insert("pentagon", 5);
    bokeh_enum.insert("square", 4);
    bokeh_enum.insert("triangle", 3);
    bokeh_enum.insert("circle", 0);
    SOCKET_ENUM(bokeh, "Bokeh", bokeh_enum, 0);


    SOCKET_FLOAT(angle_deg, "AngleDeg", 90.f);
    SOCKET_BOOLEAN(use_gamma_correction, "UseGammaCorrection", false);
    SOCKET_FLOAT(f_stop, "FStop", 128.f);
    SOCKET_FLOAT(blur_max, "BlurMax", 16.f);
    SOCKET_FLOAT(threshold, "Threshold", 1.f);
    SOCKET_BOOLEAN(use_preview, "UsePreview", true);
    SOCKET_BOOLEAN(use_zbuffer, "UseZBuffer", false);
    SOCKET_FLOAT(z_scale, "ZScale", 1.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(z, "Z", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessDefocusNode::PostprocessDefocusNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDefocusNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{

	NodeOperation *radiusOperation;
    if (use_zbuffer == false )
    {
		MathMultiplyOperation *multiply = new MathMultiplyOperation();
		SetValueOperation *multiplier = new SetValueOperation();
        multiplier->setValue(z_scale);
		SetValueOperation *maxRadius = new SetValueOperation();
        maxRadius->setValue(blur_max);
		MathMinimumOperation *minimize = new MathMinimumOperation();
		
		converter.addOperation(multiply);
		converter.addOperation(multiplier);
		converter.addOperation(maxRadius);
		converter.addOperation(minimize);
		
		converter.mapInputSocket(getInputSocket(1), multiply->getInputSocket(0));
		converter.addLink(multiplier->getOutputSocket(), multiply->getInputSocket(1));
		converter.addLink(multiply->getOutputSocket(), minimize->getInputSocket(0));
		converter.addLink(maxRadius->getOutputSocket(), minimize->getInputSocket(1));
		
		radiusOperation = minimize;
	}
	else 
    {
		ConvertDepthToRadiusOperation *radius_op = new ConvertDepthToRadiusOperation();
		//radius_op->setCameraObject(camob);
        radius_op->setFocalDistance(context.getFocalDistance());
        radius_op->setfStop(f_stop);
        radius_op->setMaxRadius(blur_max);
		converter.addOperation(radius_op);
		
		converter.mapInputSocket(getInputSocket(1), radius_op->getInputSocket(0));
		
		FastGaussianBlurValueOperation *blur = new FastGaussianBlurValueOperation();
		/* maintain close pixels so far Z values don't bleed into the foreground */
		blur->setOverlay(FAST_GAUSS_OVERLAY_MIN);
		converter.addOperation(blur);
		
		converter.addLink(radius_op->getOutputSocket(0), blur->getInputSocket(0));
		radius_op->setPostBlur(blur);
		
		radiusOperation = blur;
	}
	
	NodeBokehImage bokehdata;
    bokehdata.angle = DEG2RADF(angle_deg);
	bokehdata.rounding = 0.0f;
    bokehdata.flaps = bokeh;
    if (bokeh < 3)
    {
		bokehdata.flaps = 5;
		bokehdata.rounding = 1.0f;
	}
	bokehdata.catadioptric = 0.0f;
	bokehdata.lensshift = 0.0f;
	
	BokehImageOperation *bokeh_ = new BokehImageOperation();
    bokeh_->setData(bokehdata);
    converter.addOperation(bokeh_);
	
//#ifdef COM_DEFOCUS_SEARCH
//	InverseSearchRadiusOperation *search = new InverseSearchRadiusOperation();
//	search->setMaxBlur(data->maxblur);
//	converter.addOperation(search);
//	
//	converter.addLink(radiusOperation->getOutputSocket(0), search->getInputSocket(0));
//#endif
	
	VariableSizeBokehBlurOperation *operation = new VariableSizeBokehBlurOperation();
    if (use_preview)
		operation->setQuality(COM_QUALITY_LOW);
	else
		operation->setQuality(context.getQuality());
    operation->setMaxBlur(blur_max);
    operation->setThreshold(threshold);
	converter.addOperation(operation);
	
	converter.addLink(bokeh_->getOutputSocket(), operation->getInputSocket(1));
	converter.addLink(radiusOperation->getOutputSocket(), operation->getInputSocket(2));
//#ifdef COM_DEFOCUS_SEARCH
//	converter.addLink(search->getOutputSocket(), operation->getInputSocket(3));
//#endif
	
    if (use_gamma_correction) 
    {
		GammaCorrectOperation *correct = new GammaCorrectOperation();
		converter.addOperation(correct);
		GammaUncorrectOperation *inverse = new GammaUncorrectOperation();
		converter.addOperation(inverse);
		
		converter.mapInputSocket(getInputSocket(0), correct->getInputSocket(0));
		converter.addLink(correct->getOutputSocket(), operation->getInputSocket(0));
		converter.addLink(operation->getOutputSocket(), inverse->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(), inverse->getOutputSocket());
	}
	else {
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(), operation->getOutputSocket());
	}
}

CCL_NAMESPACE_END

