

#include "postprocess/postprocess_socketproxynode.h"
#include "postprocess/postprocess_socketproxyoperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_setvectoroperation.h"
#include "postprocess/postprocess_setcoloroperation.h"
#include "postprocess/postprocess_writebufferoperation.h"
#include "postprocess/postprocess_readbufferoperation.h"

CCL_NAMESPACE_BEGIN

const NodeType* SocketProxyNode::node_types[SocketProxyNode::MAX_TYPE][SocketProxyNode::MAX_TYPE];
bool SocketProxyNode::initialized = SocketProxyNode::register_types();

/*static*/
Node* SocketProxyNode::create(const NodeType *type)
{
    return new SocketProxyNode(type->inputs[0].type, type->outputs[0].type);
}
/*static*/
bool SocketProxyNode::register_types()
{
    const int num_types = 10;
    SocketType::Type types[num_types] = { 
        SocketType::BOOLEAN,
        SocketType::FLOAT,
        SocketType::INT,
        SocketType::UINT,
        SocketType::COLOR,
        SocketType::VECTOR,
        SocketType::POINT,
        SocketType::NORMAL,
        SocketType::ENUM,
        SocketType::COLOR4,
     };

    for (size_t i = 0; i < num_types; i++) {
        SocketType::Type from = types[i];
        ustring from_name(SocketType::type_name(from));
        ustring from_value_name("value_" + from_name.string());

        for (size_t j = 0; j < num_types; j++) {
            SocketType::Type to = types[j];
            ustring to_name(SocketType::type_name(to));
            ustring to_value_name("value_" + to_name.string());

            string node_name = "socketproxy_" + from_name.string() + "_to_" + to_name.string();
            NodeType* type = NodeType::add(node_name.c_str(), create, NodeType::POSTPROCESS);

            type->register_input(from_value_name, from_value_name, from,
                SOCKET_OFFSETOF(SocketProxyNode, value_float), SocketType::zero_default_value(),
                NULL, NULL, SocketType::LINKABLE);
            type->register_output(to_value_name, to_value_name, to);

            assert(from < MAX_TYPE);
            assert(to < MAX_TYPE);

            node_types[from][to] = type;
        }
    }

    return true;
}



//{{ robobeg : 2017-10-30
//SocketProxyNode::SocketProxyNode(bNode *editorNode, bNodeSocket *editorInput, bNodeSocket *editorOutput, bool use_conversion) :
//    Node(editorNode, false),
//    m_use_conversion(use_conversion)
SocketProxyNode::SocketProxyNode(SocketType::Type input, SocketType::Type output)
    : PostprocessNode(node_types[input][output])
//}} robobeg : 2017-10-30
{
    m_use_conversion = true;
//{{ robobeg : 2017-10-27
	//SocketDataCategory dt;

	//dt = COM_DT_VALUE;
	//if (editorInput->type == SOCK_RGBA) dt = COM_DT_COLOR;
	//if (editorInput->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
	//this->addInputSocket(dt, editorInput);

	//dt = COM_DT_VALUE;
	//if (editorOutput->type == SOCK_RGBA) dt = COM_DT_COLOR;
	//if (editorOutput->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
	//this->addOutputSocket(dt, editorOutput);
//}} robobeg : 2017-10-27
}

void SocketProxyNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	NodeOperationOutput *proxy_output = converter.addInputProxy(getInputSocket(0), m_use_conversion);
	converter.mapOutputSocket(getOutputSocket(), proxy_output);
}


const NodeType* SocketBufferNode::node_types[SocketBufferNode::MAX_TYPE][SocketBufferNode::MAX_TYPE];
bool SocketBufferNode::initialized = SocketBufferNode::register_types();

/*static*/
Node* SocketBufferNode::create(const NodeType *type)
{
    return new SocketBufferNode(type->inputs[0].type, type->outputs[0].type);
}
/*static*/
bool SocketBufferNode::register_types()
{
    const int num_types = 10;
    SocketType::Type types[num_types] = {
        SocketType::BOOLEAN,
        SocketType::FLOAT,
        SocketType::INT,
        SocketType::UINT,
        SocketType::COLOR,
        SocketType::VECTOR,
        SocketType::POINT,
        SocketType::NORMAL,
        SocketType::ENUM,
        SocketType::COLOR4,
    };

    for (size_t i = 0; i < num_types; i++) {
        SocketType::Type from = types[i];
        ustring from_name(SocketType::type_name(from));
        ustring from_value_name("value_" + from_name.string());

        for (size_t j = 0; j < num_types; j++) {
            SocketType::Type to = types[j];
            ustring to_name(SocketType::type_name(to));
            ustring to_value_name("value_" + to_name.string());

            string node_name = "socketbuffer_" + from_name.string() + "_to_" + to_name.string();
            NodeType* type = NodeType::add(node_name.c_str(), create, NodeType::POSTPROCESS);

            type->register_input(from_value_name, from_value_name, from,
                SOCKET_OFFSETOF(SocketBufferNode, value_float), SocketType::zero_default_value(),
                NULL, NULL, SocketType::LINKABLE);
            type->register_output(to_value_name, to_value_name, to);

            assert(from < MAX_TYPE);
            assert(to < MAX_TYPE);

            node_types[from][to] = type;
        }
    }

    return true;
}


//{{ robobeg : 2017-10-30
//SocketBufferNode::SocketBufferNode(bNode *editorNode, bNodeSocket *editorInput, bNodeSocket *editorOutput) : Node(editorNode, false)
//: Node(editorNode, false)
SocketBufferNode::SocketBufferNode( SocketType::Type input, SocketType::Type output)
    : PostprocessNode(node_types[input][output])
//}} 
{
	//SocketDataCategory dt;

	//dt = COM_DT_VALUE;
	//if (editorInput->type == SOCK_RGBA) dt = COM_DT_COLOR;
	//if (editorInput->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
	//this->addInputSocket(dt, editorInput);

	//dt = COM_DT_VALUE;
	//if (editorOutput->type == SOCK_RGBA) dt = COM_DT_COLOR;
	//if (editorOutput->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
	//this->addOutputSocket(dt, editorOutput);
}

void SocketBufferNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessOutput *output = this->getOutputSocket(0);
	PostprocessInput *input = this->getInputSocket(0);
	
	SocketDataCategory datatype = output->getSocketDataCategory();
	WriteBufferOperation *writeOperation = new WriteBufferOperation(datatype);
	ReadBufferOperation *readOperation = new ReadBufferOperation(datatype);
	readOperation->setMemoryProxy(writeOperation->getMemoryProxy());
	converter.addOperation(writeOperation);
	converter.addOperation(readOperation);
	
	converter.mapInputSocket(input, writeOperation->getInputSocket(0));
	converter.mapOutputSocket(output, readOperation->getOutputSocket());
}

CCL_NAMESPACE_END

