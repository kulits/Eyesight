

#include "postprocess/postprocess_colornode.h"
#include "postprocess/postprocess_setcoloroperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN


//ColorNode::ColorNode(bNode *editorNode) : Node(editorNode)
//{
//	/* pass */
//}

NODE_DEFINE(PostprocessColorNode)
{
    NodeType* type = NodeType::add("pp_color", create, NodeType::POSTPROCESS);

    SOCKET_COLOR4(default_value, "DefaultValue", make_float4(0.5f,0.5f,0.5f,1.f));
    SOCKET_OUT_COLOR4(color, "RGBA");

    return type;
}

PostprocessColorNode::PostprocessColorNode()
    : PostprocessNode(node_type)
{
    default_value = make_float4(0.5f, 0.5f, 0.5f, 1.f);
}



void PostprocessColorNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	SetColorOperation *operation = new SetColorOperation();
	PostprocessOutput *output = this->getOutputSocket(0);
	//float col[4];
	//output->getEditorValueColor(col);
	//operation->setChannels(col);
    operation->setChannels(&default_value.x);
	converter.addOperation(operation);
	
	converter.mapOutputSocket(output, operation->getOutputSocket());
}

CCL_NAMESPACE_END

