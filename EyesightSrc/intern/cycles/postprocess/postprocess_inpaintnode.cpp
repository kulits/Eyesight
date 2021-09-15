

#include "postprocess/postprocess_inpaintnode.h"
//#include "dna_scene_types.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_inpaintoperation.h"
#include "util/util_bli_math_base.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessInpaintNode)
{
    NodeType* type = NodeType::add("pp_inpaint", create, NodeType::POSTPROCESS);

    SOCKET_INT(distance, "Distance", 0);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessInpaintNode::PostprocessInpaintNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessInpaintNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	

	/* if (editorNode->custom1 == CMP_NODE_INPAINT_SIMPLE) { */
	if (true) {
		InpaintSimpleOperation *operation = new InpaintSimpleOperation();
        operation->setIterations(distance);
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
	}
}

CCL_NAMESPACE_END

