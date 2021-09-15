

#include "postprocess/postprocess_lensdistortionnode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_projectorlensdistortionoperation.h"
#include "postprocess/postprocess_screenlensdistortionoperation.h"

CCL_NAMESPACE_BEGIN






NODE_DEFINE(PostprocessLensDistortionNode)
{
    NodeType* type = NodeType::add("pp_lensdist", create, NodeType::POSTPROCESS);

    float screen_balance;
    float despill_factor;
    float despill_balance;
    int edge_kernel_radius;
    float edge_kernel_tolerance;
    float clip_black, clip_white;
    int dilate_distance;
    int feather_distance;
    int feather_falloff;
    int blur_pre, blur_post;

    SOCKET_BOOLEAN(use_projector, "UseProjector", false);
    SOCKET_BOOLEAN(use_jitter, "UseJitter", false);
    SOCKET_BOOLEAN(use_fit, "UseFit", false);


    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(distort, "Distort", 0.0f);
    SOCKET_IN_FLOAT(dispersion, "Dispersion", 0.0f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessLensDistortionNode::PostprocessLensDistortionNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessLensDistortionNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{

    if (use_projector)
    {
		ProjectorLensDistortionOperation *operation = new ProjectorLensDistortionOperation();
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(1));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
	}
	else 
    {
		ScreenLensDistortionOperation *operation = new ScreenLensDistortionOperation();
        operation->setFit(use_fit);
        operation->setJitter(use_jitter);

		if (!getInputSocket(1)->isLinked())
			operation->setDistortion(getInputSocket(1)->getEditorValueFloat());
		if (!getInputSocket(2)->isLinked())
			operation->setDispersion(getInputSocket(2)->getEditorValueFloat());
		
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
	}
}

CCL_NAMESPACE_END

