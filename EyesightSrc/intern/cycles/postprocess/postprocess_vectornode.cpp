

#include "postprocess/postprocess_vectornode.h"
#include "postprocess/postprocess_setvectoroperation.h"
#include "postprocess/postprocess_postprocess.h"
CCL_NAMESPACE_BEGIN


//VectorNode::VectorNode(bNode *editorNode) : Node(editorNode)
//{
//	/* pass */
//}

NODE_DEFINE(PostprocessVectorNode)
{
    NodeType* type = NodeType::add("pp_vector", create, NodeType::POSTPROCESS);

    SOCKET_VECTOR(default_value, "DefaultValue", make_float3(0,0,0));
    SOCKET_OUT_VECTOR(vector, "Vector");

    return type;
}

PostprocessVectorNode::PostprocessVectorNode()
    : PostprocessNode(node_type)
{
    default_value = make_float3(0, 0, 0);
}



void PostprocessVectorNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
    SetVectorOperation *operation = new SetVectorOperation();
    PostprocessOutput *output = this->getOutputSocket(0);
    //float col[4];
    //output->getEditorValueVector(col);
    //operation->setChannels(col);
    operation->setVector(&default_value.x);
    converter.addOperation(operation);

    converter.mapOutputSocket(output, operation->getOutputSocket());
}

CCL_NAMESPACE_END

