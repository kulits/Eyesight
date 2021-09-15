

#include "postprocess/postprocess_colortobwnode.h"

#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessColorToBWNode)
{
    NodeType* type = NodeType::add("pp_rbgtobw", create, NodeType::POSTPROCESS);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.8f,0.8f,0.8f,1.f));
    SOCKET_OUT_FLOAT(val, "Val");

    return type;
}

PostprocessColorToBWNode::PostprocessColorToBWNode() : PostprocessNode(node_type)
{
	/* pass */

}

void PostprocessColorToBWNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *colorSocket = this->getInputSocket(0);
	PostprocessOutput *valueSocket = this->getOutputSocket(0);
	
	ConvertColorToBWOperation *convertProg = new ConvertColorToBWOperation();
	converter.addOperation(convertProg);
	
	converter.mapInputSocket(colorSocket, convertProg->getInputSocket(0));
	converter.mapOutputSocket(valueSocket, convertProg->getOutputSocket(0));
}

CCL_NAMESPACE_END

