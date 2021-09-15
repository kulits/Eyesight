

#include "postprocess/postprocess_mapuvnode.h"
#include "postprocess/postprocess_mapuvoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessMapUVNode)
{
    NodeType* type = NodeType::add("pp_map_uv", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(alpha, "Alpha", 0);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_VECTOR(uv, "UV", make_float3(1,0,0));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessMapUVNode::PostprocessMapUVNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessMapUVNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	
	MapUVOperation *operation = new MapUVOperation();
    operation->setAlpha((float) alpha);
	operation->setResolutionInputSocketIndex(1);
	converter.addOperation(operation);

	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

