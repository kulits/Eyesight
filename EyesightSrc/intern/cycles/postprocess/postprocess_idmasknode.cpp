

#include "postprocess/postprocess_idmasknode.h"
#include "postprocess/postprocess_idmaskoperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_antialiasoperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessIDMaskNode)
{
    NodeType* type = NodeType::add("pp_id_mask", create, NodeType::POSTPROCESS);

    SOCKET_INT(index, "Index", 0);
    SOCKET_BOOLEAN(use_antialiasing, "UseAntialiasing", false);

    SOCKET_IN_FLOAT(id_value, "IDvalue", 1.f);
    SOCKET_OUT_FLOAT(alpha, "Alpha");

    return type;
}


PostprocessIDMaskNode::PostprocessIDMaskNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessIDMaskNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	IDMaskOperation *operation;
	operation = new IDMaskOperation();
    operation->setObjectIndex(index);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
    if (use_antialiasing == false )// || context.getRenderData()->scemode & R_FULL_SAMPLE) 
    {
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
	}
	else {
		AntiAliasOperation *antiAliasOperation = new AntiAliasOperation();
		converter.addOperation(antiAliasOperation);
		
		converter.addLink(operation->getOutputSocket(), antiAliasOperation->getInputSocket(0));
		converter.mapOutputSocket(getOutputSocket(0), antiAliasOperation->getOutputSocket(0));
	}
}

CCL_NAMESPACE_END

