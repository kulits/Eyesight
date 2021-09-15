

#include "postprocess/postprocess_valuenode.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessValueNode)
{
    NodeType* type = NodeType::add("pp_value", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(default_value, "DefaultValue", 0.5f);
    SOCKET_OUT_FLOAT(value, "Value");

    return type;
}

PostprocessValueNode::PostprocessValueNode()
    : PostprocessNode(node_type)
{
    default_value = 0.5f;
}


//ValueNode::ValueNode(bNode *editorNode) : Node(editorNode)
//{
//	/* pass */
//}

void PostprocessValueNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	SetValueOperation *operation = new SetValueOperation();
	PostprocessOutput *output = this->getOutputSocket(0);
	//operation->setValue(output->getEditorValueFloat());
    operation->setValue(default_value);
	converter.addOperation(operation);
	
	converter.mapOutputSocket(output, operation->getOutputSocket());
}

CCL_NAMESPACE_END

