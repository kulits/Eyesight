

#include "postprocess/postprocess_mapvaluenode.h"
#include "postprocess/postprocess_mapvalueoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessMapValueNode)
{
    NodeType* type = NodeType::add("pp_map_value", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(offset, "Offset", 0.f);
    SOCKET_FLOAT(size, "Size", 1.f);
    SOCKET_BOOLEAN(use_min, "UseMin", false);
    SOCKET_BOOLEAN(use_max, "UseMax", false);
    SOCKET_FLOAT(min, "Min", 0.f);
    SOCKET_FLOAT(max, "Max", 1.f);

    SOCKET_IN_FLOAT(value, "Value", 1.f);
    SOCKET_OUT_FLOAT(value, "Value");

    return type;
}


PostprocessMapValueNode::PostprocessMapValueNode() 
    : PostprocessNode(node_type)
{
	/* pass */
    offset = 0.f;
    size = 1.f;
    use_min = false;
    use_max = false;
    min = 0.f;
    max = 1.f;

    value = 1.f;
}


void PostprocessMapValueNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *colorSocket = this->getInputSocket(0);
	PostprocessOutput *valueSocket = this->getOutputSocket(0);
	
	MapValueOperation *convertProg = new MapValueOperation();
    convertProg->setSettings(offset, size, use_min, min, use_max, max);
    converter.addOperation(convertProg);
	
	converter.mapInputSocket(colorSocket, convertProg->getInputSocket(0));
	converter.mapOutputSocket(valueSocket, convertProg->getOutputSocket(0));
}

CCL_NAMESPACE_END

