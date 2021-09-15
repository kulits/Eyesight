

#include "postprocess/postprocess_bilateralblurnode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_bilateralbluroperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessBilateralBlurNode)
{
    NodeType* type = NodeType::add("pp_bilateralblur", create, NodeType::POSTPROCESS);

    SOCKET_INT(iterations, "Iterations", 1);
    SOCKET_FLOAT(sigma_color, "SigmaColor", 0.3f);
    SOCKET_FLOAT(sigma_space, "SigmaSpace", 5.0f);
 
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(determinator, "Determinator", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessBilateralBlurNode::PostprocessBilateralBlurNode() : PostprocessNode(node_type)
{
	/* pass */

    iterations = 1;
    sigma_color = 0.3f;
    sigma_space = 5.0f;

    image = make_float4(1, 1, 1, 1);
    determinator = make_float4(1, 1, 1, 1);
}

void PostprocessBilateralBlurNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    NodeBilateralBlurData data;

    data.iter = iterations;
    data.sigma_color = sigma_color;
    data.sigma_space = sigma_space;
    
    BilateralBlurOperation *operation = new BilateralBlurOperation();
	operation->setQuality(context.getQuality());
	operation->setData(data);
	
	converter.addOperation(operation);
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

