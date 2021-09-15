

#include <string.h>

//extern "C" {
//#include "BKE_node.h"
//
//#include "RNA_access.h"
//}

//#include "postprocess/postprocess_postprocess.h"
//#include "postprocess/postprocess_nodeoperation.h"
//#include "postprocess/postprocess_translateoperation.h"

//#include "postprocess/postprocess_socketproxynode.h"

#include "postprocess/postprocess_defines.h"

#include "postprocess/postprocess_node.h" /* own include */

#include "util/util_foreach.h"

CCL_NAMESPACE_BEGIN


/**************
 **** Node ****
 **************/

 //{{ robobeg : 2017-10-27



//Node::Node(bNode *editorNode, bool create_sockets) :
//    m_editorNodeTree(NULL),
//    m_editorNode(editorNode),
//    m_inActiveGroup(false),
//    m_instanceKey(NODE_INSTANCE_KEY_NONE)
//{
//	if (create_sockets) {
//		bNodeSocket *input = (bNodeSocket *)editorNode->inputs.first;
//		while (input != NULL) {
//			SocketDataCategory dt = COM_DT_VALUE;
//			if (input->type == SOCK_RGBA) dt = COM_DT_COLOR;
//			if (input->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
//			
//			this->addInputSocket(dt, input);
//			input = input->next;
//		}
//		bNodeSocket *output = (bNodeSocket *)editorNode->outputs.first;
//		while (output != NULL) {
//			SocketDataCategory dt = COM_DT_VALUE;
//			if (output->type == SOCK_RGBA) dt = COM_DT_COLOR;
//			if (output->type == SOCK_VECTOR) dt = COM_DT_VECTOR;
//			
//			this->addOutputSocket(dt, output);
//			output = output->next;
//		}
//	}
//}

PostprocessNode::PostprocessNode(const NodeType *type)
: Node(type)
{
    name = type->name;
    //id = -1;
    //bump = SHADER_BUMP_NONE;
    //special_type = SHADER_SPECIAL_TYPE_NONE;

    //{{ robobeg : 2017-10-27
    //create_inputs_outputs(type);
    create_inputs_outputs();
    //}} robobeg : 2017-10-27
}

PostprocessNode::~PostprocessNode()
{
    foreach(PostprocessInput *socket, m_inputsockets)
        delete socket;

    foreach(PostprocessOutput *socket, m_outputsockets)
        delete socket;
}

//
//Node::~Node()
//{
//	while (!this->m_outputsockets.empty()) {
//		delete (this->m_outputsockets.back());
//		this->m_outputsockets.pop_back();
//	}
//	while (!this->m_inputsockets.empty()) {
//		delete (this->m_inputsockets.back());
//		this->m_inputsockets.pop_back();
//	}
//}
//
//void Node::addInputSocket(SocketDataCategory datatype)
//{
//	this->addInputSocket(datatype, NULL);
//}
//
//void Node::addInputSocket(SocketDataCategory datatype, bNodeSocket *bSocket)
//{
//	PostprocessInput *socket = new PostprocessInput(this, bSocket, datatype);
//	this->m_inputsockets.push_back(socket);
//}
//
//void Node::addOutputSocket(SocketDataCategory datatype)
//{
//	this->addOutputSocket(datatype, NULL);
//	
//}
//void Node::addOutputSocket(SocketDataCategory datatype, bNodeSocket *bSocket)
//{
//	PostprocessOutput *socket = new PostprocessOutput(this, bSocket, datatype);
//	this->m_outputsockets.push_back(socket);
//}
//
PostprocessOutput *PostprocessNode::getOutputSocket(unsigned int index) const
{
	assert(index < this->m_outputsockets.size());
    if (index < this->m_outputsockets.size() )
	    return this->m_outputsockets[index];
    return nullptr;
}

PostprocessOutput *PostprocessNode::getOutputSocketByName(const char *name) const
{
    foreach(PostprocessOutput *socket, m_outputsockets)
        if (socket->name() == name)
            return socket;

    return nullptr;
}

PostprocessOutput *PostprocessNode::getOutputSocketByName(ustring name) const
{
    foreach(PostprocessOutput *socket, m_outputsockets)
        if (socket->name() == name)
            return socket;

    return nullptr;
}

//
PostprocessInput *PostprocessNode::getInputSocket(unsigned int index) const
{
    assert(index < this->m_inputsockets.size());
    if (index < this->m_inputsockets.size() )
	    return this->m_inputsockets[index];
    return nullptr;
}

PostprocessInput *PostprocessNode::getInputSocketByName(const char *name) const
{
    foreach(PostprocessInput *socket, m_inputsockets) {
        if (socket->name() == name)
            return socket;
    }

    return nullptr;
}


PostprocessInput *PostprocessNode::getInputSocketByName(ustring name) const
{
    foreach(PostprocessInput *socket, m_inputsockets) {
        if (socket->name() == name)
            return socket;
    }

    return nullptr;
}


//
//bNodeSocket *Node::getEditorInputSocket(int editorPostprocessInputSocketIndex)
//{
//	bNodeSocket *bSock = (bNodeSocket *)this->getbNode()->inputs.first;
//	int index = 0;
//	while (bSock != NULL) {
//		if (index == editorPostprocessInputSocketIndex) {
//			return bSock;
//		}
//		index++;
//		bSock = bSock->next;
//	}
//	return NULL;
//}
//bNodeSocket *Node::getEditorOutputSocket(int editorPostprocessInputSocketIndex)
//{
//	bNodeSocket *bSock = (bNodeSocket *)this->getbNode()->outputs.first;
//	int index = 0;
//	while (bSock != NULL) {
//		if (index == editorPostprocessInputSocketIndex) {
//			return bSock;
//		}
//		index++;
//		bSock = bSock->next;
//	}
//	return NULL;
//}


void PostprocessNode::create_inputs_outputs()
{
    foreach(const SocketType& socket, type->inputs)
    {
        if (socket.flags & SocketType::LINKABLE)
        {
            m_inputsockets.push_back(new PostprocessInput(socket, this));
        }
    }

    foreach(const SocketType& socket, type->outputs) 
    {
        m_outputsockets.push_back(new PostprocessOutput(socket, this));
    }
}

//}} 


/*******************
 **** PostprocessInput ****
 *******************/

PostprocessInput::PostprocessInput(const SocketType& socket_type_, PostprocessNode* parent_)
    : m_refSocketType(socket_type_), m_pNode(parent_)
{
    m_datatype = convert_SocketType_to_SocketDataCategory(socket_type_.type);
}

float   PostprocessInput::getEditorValueFloat()
{
    if (m_pNode == nullptr)
        return 0.f;
    switch (m_refSocketType.type)
    {
    case SocketType::BOOLEAN:
        return (float)m_pNode->get_bool(m_refSocketType);
    case SocketType::FLOAT:
        return m_pNode->get_float(m_refSocketType);
    case SocketType::INT:
    case SocketType::ENUM:
        return (float) m_pNode->get_int(m_refSocketType);
    case SocketType::UINT:
        return (float)m_pNode->get_uint(m_refSocketType);

    case SocketType::COLOR:
    case SocketType::VECTOR:
    case SocketType::POINT:
    case SocketType::NORMAL:
    case SocketType::POINT2:
        return m_pNode->get_float(m_refSocketType);

    default:
        return 0.f;
    }
}

void    PostprocessInput::getEditorValueColor(float*value)
{
    if (value == nullptr)
        return;

    value[0] = 0.f;
    value[1] = 0.f;
    value[2] = 0.f;
    value[3] = 0.f;

    if (m_pNode == nullptr)
        return;
    switch (m_refSocketType.type)
    {
    case SocketType::BOOLEAN:
        value[0] = (float)m_pNode->get_bool(m_refSocketType);
        break;
    case SocketType::FLOAT:
        value[0] = m_pNode->get_float(m_refSocketType);
        break;
    case SocketType::INT:
    case SocketType::ENUM:
        value[0] = (float)m_pNode->get_int(m_refSocketType);
        break;
    case SocketType::UINT:
        value[0] = (float)m_pNode->get_uint(m_refSocketType);
        break;
    case SocketType::COLOR:
    case SocketType::VECTOR:
    case SocketType::POINT:
    case SocketType::NORMAL:
        {
            float3 v = m_pNode->get_float3(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
            value[2] = v.z;
        }
        break;
    case SocketType::POINT2:
        {
            float2 v = m_pNode->get_float2(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
        }
        break;
    case SocketType::COLOR4:
        {
            float4 v = m_pNode->get_float4(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
            value[2] = v.z;
            value[3] = v.w;
        }
        break;
    default:
        break;
    }
}
void    PostprocessInput::getEditorValueVector(float*value)
{
    if (value == nullptr)
        return;

    value[0] = 0.f;
    value[1] = 0.f;
    value[2] = 0.f;

    if (m_pNode == nullptr)
        return;
    switch (m_refSocketType.type)
    {
    case SocketType::BOOLEAN:
        value[0] = (float)m_pNode->get_bool(m_refSocketType);
        break;
    case SocketType::FLOAT:
        value[0] = m_pNode->get_float(m_refSocketType);
        break;
    case SocketType::INT:
    case SocketType::ENUM:
        value[0] = (float)m_pNode->get_int(m_refSocketType);
        break;
    case SocketType::UINT:
        value[0] = (float)m_pNode->get_uint(m_refSocketType);
        break;
    case SocketType::COLOR:
    case SocketType::VECTOR:
    case SocketType::POINT:
    case SocketType::NORMAL:
        {
            float3 v = m_pNode->get_float3(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
            value[2] = v.z;
        }
        break;
    case SocketType::POINT2:
        {
            float2 v = m_pNode->get_float2(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
        }
        break;
    case SocketType::COLOR4:
        {
            float3 v = m_pNode->get_float3(m_refSocketType);
            value[0] = v.x;
            value[1] = v.y;
            value[2] = v.z;
        }
        break;
    default:
        break;
    }
}


//PostprocessInput::PostprocessInput(Node *node, bNodeSocket *b_socket, SocketDataCategory datatype) :
//    m_node(node),
//    m_editorSocket(b_socket),
//    m_datatype(datatype),
//    m_link(NULL)
//{
//}
//
void PostprocessInput::setLink(PostprocessOutput *link)
{
    m_pLink = link;
}
//
//float PostprocessInput::getEditorValueFloat()
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get(&ptr, "default_value");
//}
//
//void PostprocessInput::getEditorValueColor(float *value)
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get_array(&ptr, "default_value", value);
//}
//
//void PostprocessInput::getEditorValueVector(float *value)
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get_array(&ptr, "default_value", value);
//}
//
//
///********************
// **** PostprocessOutput ****
// ********************/
//

PostprocessOutput::PostprocessOutput(const SocketType& socket_type_, PostprocessNode* parent_)
    : m_refSocketType(socket_type_), m_pNode(parent_)
{
    m_datatype = convert_SocketType_to_SocketDataCategory(socket_type_.type);
}

//PostprocessOutput::PostprocessOutput(Node *node, bNodeSocket *b_socket, SocketDataCategory datatype) :
//    m_node(node),
//    m_editorSocket(b_socket),
//    m_datatype(datatype)
//{
//}
//
//float PostprocessOutput::getEditorValueFloat()
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get(&ptr, "default_value");
//}
//
//void PostprocessOutput::getEditorValueColor(float *value)
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get_array(&ptr, "default_value", value);
//}
//
//void PostprocessOutput::getEditorValueVector(float *value)
//{
//	PointerRNA ptr;
//	RNA_pointer_create((ID *)getNode()->getbNodeTree(), &RNA_NodeSocket, getbNodeSocket(), &ptr);
//	return RNA_float_get_array(&ptr, "default_value", value);
//}

NODE_DEFINE(PostprocessGroupNode)
{
    NodeType* type = NodeType::add("pp_group", create, NodeType::POSTPROCESS);
    return type;
}
PostprocessGroupNode::PostprocessGroupNode()
    :PostprocessNode(node_type)
{}

void PostprocessGroupNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}

NODE_DEFINE(PostprocessGroupInputNode)
{
    NodeType* type = NodeType::add("pp_group_input", create, NodeType::POSTPROCESS);
    return type;
}
PostprocessGroupInputNode::PostprocessGroupInputNode()
    :PostprocessNode(node_type)
{}

void PostprocessGroupInputNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}



NODE_DEFINE(PostprocessGroupOutputNode)
{
    NodeType* type = NodeType::add("pp_group_output", create, NodeType::SHADER);
    return type;
}
PostprocessGroupOutputNode::PostprocessGroupOutputNode()
    :PostprocessNode(node_type)
{}

void PostprocessGroupOutputNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
}




CCL_NAMESPACE_END

