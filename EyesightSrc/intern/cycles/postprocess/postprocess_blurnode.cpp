

#include "postprocess/postprocess_blurnode.h"
//#include "dna_node_types.h"
#include "postprocess/postprocess_gaussianxbluroperation.h"
#include "postprocess/postprocess_gaussianybluroperation.h"
#include "postprocess/postprocess_gaussianalphaxbluroperation.h"
#include "postprocess/postprocess_gaussianalphaybluroperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_gaussianbokehbluroperation.h"
#include "postprocess/postprocess_fastgaussianbluroperation.h"
#include "postprocess/postprocess_mathbaseoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_gammacorrectoperation.h"
CCL_NAMESPACE_BEGIN



NODE_DEFINE(PostprocessBlurNode)
{
    NodeType* type = NodeType::add("pp_blur", create, NodeType::POSTPROCESS);

    
    SOCKET_BOOLEAN(use_variable_size, "UseVariableSize", false);
    SOCKET_BOOLEAN(use_extended_bounds, "UseExtendedBounds", false);
    SOCKET_INT(size_x, "SizeX", 0);
    SOCKET_INT(size_y, "SizeY", 0);
    SOCKET_BOOLEAN(use_relative, "UseRelative", false);

    static NodeEnum blur_aspect_enum;
    blur_aspect_enum.insert("none", CMP_NODE_BLUR_ASPECT_NONE);
    blur_aspect_enum.insert("y", CMP_NODE_BLUR_ASPECT_Y);
    blur_aspect_enum.insert("x", CMP_NODE_BLUR_ASPECT_X);
    SOCKET_ENUM(aspect_correction, "AspectCorrection", blur_aspect_enum, CMP_NODE_BLUR_ASPECT_NONE);

    SOCKET_FLOAT(factor, "Factor", 0.f);
    SOCKET_FLOAT(x_percent, "XPercent", 0.f);
    SOCKET_FLOAT(y_percent, "YPercent", 0.f);

    static NodeEnum filter_type_enum;
    filter_type_enum.insert("flat", R_FILTER_BOX);
    filter_type_enum.insert("tent", R_FILTER_TENT);
    filter_type_enum.insert("quad", R_FILTER_QUAD);
    filter_type_enum.insert("cubic", R_FILTER_CUBIC);
    filter_type_enum.insert("gauss", R_FILTER_GAUSS);
    filter_type_enum.insert("fast_gauss", R_FILTER_FAST_GAUSS);
    filter_type_enum.insert("catrom", R_FILTER_CATROM);
    filter_type_enum.insert("mitch", R_FILTER_MITCH);
    SOCKET_ENUM(filter_type, "FilterType", filter_type_enum, R_FILTER_GAUSS);

    SOCKET_BOOLEAN(use_bokeh, "UseBokeh", false);
    SOCKET_BOOLEAN(use_gamma_correction, "UseGammaCorrection", false);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(size, "Size", 1.f);
 
    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessBlurNode::PostprocessBlurNode() : PostprocessNode(node_type)
{
	/* pass */
    use_variable_size = false;
    use_extended_bounds = false;
    size_x = 0;
    size_y = 0;
    use_relative = false;
    aspect_correction = CMP_NODE_BLUR_ASPECT_NONE;
    factor = 0.f;
    x_percent = 0.f;
    y_percent = 0.f;
    filter_type = R_FILTER_GAUSS;
    use_bokeh = false;
    use_gamma_correction = false;

    image = make_float4(1, 1, 1, 1);
    size = 1.f;
}

void PostprocessBlurNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessInput *inputSizeSocket = this->getInputSocket(1);
	bool connectedSizeSocket = inputSizeSocket->isLinked();

	//const float size = this->getInputSocket(1)->getEditorValueFloat();
    const bool extend_bounds = use_extended_bounds;

	CompositorQuality quality = context.getQuality();
	NodeOperation *input_operation = NULL, *output_operation = NULL;

    NodeBlurData data;

    data.sizex = size_x;
    data.sizey = size_y;
    data.relative = use_relative;
    data.aspect = (short)aspect_correction;
    data.fac = factor;
    data.percentx = x_percent;
    data.percenty = y_percent;
    data.filtertype = (short)filter_type;
    data.bokeh = use_bokeh;
    data.gamma = use_gamma_correction;

    if (filter_type == R_FILTER_FAST_GAUSS)
    {
		FastGaussianBlurOperation *operationfgb = new FastGaussianBlurOperation();
		operationfgb->setData(data);
		operationfgb->setExtendBounds(extend_bounds);
		converter.addOperation(operationfgb);
		
		converter.mapInputSocket(getInputSocket(1), operationfgb->getInputSocket(1));
		
		input_operation = operationfgb;
		output_operation = operationfgb;
	}
    else if (use_variable_size)
    {
		MathAddOperation *clamp = new MathAddOperation();
		SetValueOperation *zero = new SetValueOperation();
		zero->setValue(0.0f);
		clamp->setUseClamp(true);
		
		converter.addOperation(clamp);
		converter.addOperation(zero);
		converter.mapInputSocket(getInputSocket(1), clamp->getInputSocket(0));
		converter.addLink(zero->getOutputSocket(), clamp->getInputSocket(1));
		
		GaussianAlphaXBlurOperation *operationx = new GaussianAlphaXBlurOperation();
		operationx->setData(data);
		operationx->setQuality(quality);
		operationx->setSize(1.0f);
		operationx->setFalloff(PROP_SMOOTH);
		operationx->setSubtract(false);
		operationx->setExtendBounds(extend_bounds);
		
		converter.addOperation(operationx);
		converter.addLink(clamp->getOutputSocket(), operationx->getInputSocket(0));
		
		GaussianAlphaYBlurOperation *operationy = new GaussianAlphaYBlurOperation();
		operationy->setData(data);
		operationy->setQuality(quality);
		operationy->setSize(1.0f);
		operationy->setFalloff(PROP_SMOOTH);
		operationy->setSubtract(false);
		operationy->setExtendBounds(extend_bounds);

		converter.addOperation(operationy);
		converter.addLink(operationx->getOutputSocket(), operationy->getInputSocket(0));
		
		GaussianBlurReferenceOperation *operation = new GaussianBlurReferenceOperation();
		operation->setData(data);
		operation->setQuality(quality);
		operation->setExtendBounds(extend_bounds);

		converter.addOperation(operation);
		converter.addLink(operationy->getOutputSocket(), operation->getInputSocket(1));
		
		output_operation = operation;
		input_operation = operation;
	}
    else if (!use_bokeh)
    {
		GaussianXBlurOperation *operationx = new GaussianXBlurOperation();
		operationx->setData(data);
		operationx->setQuality(quality);
		//operationx->checkOpenCL();
		operationx->setExtendBounds(extend_bounds);

		converter.addOperation(operationx);
		converter.mapInputSocket(getInputSocket(1), operationx->getInputSocket(1));
		
		GaussianYBlurOperation *operationy = new GaussianYBlurOperation();
		operationy->setData(data);
		operationy->setQuality(quality);
		//operationy->checkOpenCL();
		operationy->setExtendBounds(extend_bounds);

		converter.addOperation(operationy);
		converter.mapInputSocket(getInputSocket(1), operationy->getInputSocket(1));
		converter.addLink(operationx->getOutputSocket(), operationy->getInputSocket(0));

		if (!connectedSizeSocket) 
        {
			operationx->setSize(size);
			operationy->setSize(size);
		}

		input_operation = operationx;
		output_operation = operationy;
	}
	else 
    {
		GaussianBokehBlurOperation *operation = new GaussianBokehBlurOperation();
		operation->setData(data);
		operation->setQuality(quality);
		operation->setExtendBounds(extend_bounds);

		converter.addOperation(operation);
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));

		if (!connectedSizeSocket) 
        {
			operation->setSize(size);
		}

		input_operation = operation;
		output_operation = operation;
	}

    if (use_gamma_correction) 
    {
		GammaCorrectOperation *correct = new GammaCorrectOperation();
		GammaUncorrectOperation *inverse = new GammaUncorrectOperation();
		converter.addOperation(correct);
		converter.addOperation(inverse);
		
		converter.mapInputSocket(getInputSocket(0), correct->getInputSocket(0));
		converter.addLink(correct->getOutputSocket(), input_operation->getInputSocket(0));
		converter.addLink(output_operation->getOutputSocket(), inverse->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(), inverse->getOutputSocket());
		
//{{ robobeg : 2017-10-27
		//converter.addPreview(inverse->getOutputSocket());
//}} robobeg : 2017-10-27
	}
	else 
    {
		converter.mapInputSocket(getInputSocket(0), input_operation->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(), output_operation->getOutputSocket());
		
//{{ robobeg : 2017-10-27
		//converter.addPreview(output_operation->getOutputSocket());
//}} robobeg : 2017-10-27
	}
}

CCL_NAMESPACE_END

