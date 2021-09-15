

#include "postprocess/postprocess_bokehblurnode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_bokehbluroperation.h"
#include "postprocess/postprocess_variablesizebokehbluroperation.h"
#include "postprocess/postprocess_convertdepthtoradiusoperation.h"
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessBokehBlurNode)
{
    NodeType* type = NodeType::add("pp_bokehblur", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_variable_size, "UseVariableSize", false);
    SOCKET_BOOLEAN(use_extended_bounds, "UseExtendedBounds", false);
    SOCKET_FLOAT(blur_max, "BlurMax", 16.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.8f, 0.8f, 0.8f, 1.0f));
    SOCKET_IN_COLOR4(bokeh, "Bokeh", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(size, "Size", 1.f);
    SOCKET_IN_FLOAT(bounding_box, "Boundingbox", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessBokehBlurNode::PostprocessBokehBlurNode() : PostprocessNode(node_type)
{
    use_variable_size = false;
    use_extended_bounds = false;
    blur_max = 16.f;

    image = make_float4(0.8f, 0.8f, 0.8f, 1.0f);
    bokeh = make_float4(1, 1, 1, 1);
    size = 1.f;
    bounding_box = 1.f;

}

void PostprocessBokehBlurNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	PostprocessInput *inputSizeSocket = this->getInputSocket(2);

	bool connectedSizeSocket = inputSizeSocket->isLinked();

    if (use_variable_size && connectedSizeSocket) 
    {
		VariableSizeBokehBlurOperation *operation = new VariableSizeBokehBlurOperation();
		operation->setQuality(context.getQuality());
		operation->setThreshold(0.0f);
        operation->setMaxBlur(blur_max);
		operation->setDoScaleSize(true);
		
		converter.addOperation(operation);
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
	}
	else 
    {
		BokehBlurOperation *operation = new BokehBlurOperation();
		operation->setQuality(context.getQuality());
        operation->setExtendBounds(use_extended_bounds);
		
		converter.addOperation(operation);
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));

		// NOTE: on the bokeh blur operation the sockets are switched.
		// for this reason the next two lines are correct.
		// Fix for T43771
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(3));
		converter.mapInputSocket(getInputSocket(3), operation->getInputSocket(2));

		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());

		if (!connectedSizeSocket) {
			operation->setSize(this->getInputSocket(2)->getEditorValueFloat());
		}
	}
}

CCL_NAMESPACE_END

