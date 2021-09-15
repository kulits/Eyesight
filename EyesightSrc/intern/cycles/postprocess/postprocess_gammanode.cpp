

#include "postprocess/postprocess_gammanode.h"
#include "postprocess/postprocess_gammaoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessGammaNode)
{
    NodeType* type = NodeType::add("pp_gamma", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(gamma, "Gamma", 1.f);

    SOCKET_OUT_FLOAT(image, "Image")

        return type;
}


PostprocessGammaNode::PostprocessGammaNode() : PostprocessNode(node_type)
{
    /* pass */
}




void PostprocessGammaNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	GammaOperation *operation = new GammaOperation();
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

