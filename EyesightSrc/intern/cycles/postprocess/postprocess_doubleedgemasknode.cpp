
#include "postprocess/postprocess_doubleedgemasknode.h"
#include "postprocess/postprocess_doubleedgemaskoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessDoubleEdgeMaskNode)
{
    NodeType* type = NodeType::add("pp_doubleedgemask", create, NodeType::POSTPROCESS);

    enum EInnerEdgeMode
    {
        INNER_EDGE_MODE_ALL = 0,
        INNER_EDGE_MODE_ADJACENT_ONLY = 1,
    };

    enum EBufEdgeMode
    {
        BUF_EDGE_MODE_BLEED_OUT = 0,
        BUF_EDGE_MODE_KEEP_IN = 1,
    };

    /* data structs, for node->storage */
    static NodeEnum inner_mode_enum;
    inner_mode_enum.insert("all", INNER_EDGE_MODE_ALL);
    inner_mode_enum.insert("adjacent_only", INNER_EDGE_MODE_ADJACENT_ONLY);
    SOCKET_ENUM(inner_mode, "InnerMode", inner_mode_enum, INNER_EDGE_MODE_ALL);

    static NodeEnum edge_mode_enum;
    edge_mode_enum.insert("bleed_out", BUF_EDGE_MODE_BLEED_OUT);
    edge_mode_enum.insert("keep_in", BUF_EDGE_MODE_KEEP_IN);
    SOCKET_ENUM(edge_mode, "EdgeMode", edge_mode_enum, BUF_EDGE_MODE_BLEED_OUT);


    SOCKET_IN_FLOAT(inner_mask, "InnerMask", 0.8f);
    SOCKET_IN_FLOAT(outer_mask, "OuterMask", 0.8f);

    SOCKET_OUT_FLOAT(mask, "Mask");

    return type;
}


PostprocessDoubleEdgeMaskNode::PostprocessDoubleEdgeMaskNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDoubleEdgeMaskNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	DoubleEdgeMaskOperation *operation;
	
	operation = new DoubleEdgeMaskOperation();
    operation->setAdjecentOnly(inner_mode);
    operation->setKeepInside(edge_mode);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

