

#ifndef _POSTPROCESS_SocketProxyNode_h_
#define _POSTPROCESS_SocketProxyNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief SocketProxyNode
 * @ingroup Node
 */
class SocketProxyNode : public PostprocessNode 
{
public:
//{{ robobeg : 2017-10-30
	//SocketProxyNode(bNode *editorNode, bNodeSocket *editorInput, bNodeSocket *editorOutput, bool use_conversion);
    POSTPROCESS_NODE_BASE_CLASS(SocketProxyNode)
    SocketProxyNode(SocketType::Type input, SocketType::Type output);
//}} robobeg : 2017-10-30
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
	
	bool getUseConversion() const { return m_use_conversion; }
	void setUseConversion(bool use_conversion) { m_use_conversion = use_conversion; }
	
private:

    union {
        bool    value_boolean;
        float   value_float;
        int     value_int;
        uint    value_uint;
        float3  value_color;
        float3  value_vector;
        float3  value_point;
        float3  value_normal;
        float2  value_point2;
        float4  value_color4;
    };

	/** If true, the proxy will convert input and output data to/from the proxy socket types. */
	bool m_use_conversion;
    static const int MAX_TYPE = 14;
    static bool register_types();
    static Node* create(const NodeType *type);
    static const NodeType *node_types[MAX_TYPE][MAX_TYPE];
    static bool initialized;
};


class SocketBufferNode : public PostprocessNode 
{
public:
//{{ robobeg : 2017-10-30
    POSTPROCESS_NODE_BASE_CLASS(SocketBufferNode)
	//SocketBufferNode(bNode *editorNode, bNodeSocket *editorInput, bNodeSocket *editorOutput);
    SocketBufferNode(SocketType::Type input, SocketType::Type output);
//}} robobeg : 2017-10-30
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    union {
        bool    value_boolean;
        float   value_float;
        int     value_int;
        uint    value_uint;
        float3  value_color;
        float3  value_vector;
        float3  value_point;
        float3  value_normal;
        float2  value_point2;
        float4  value_color4;
    };

    static const int MAX_TYPE = 14;
    static bool register_types();
    static Node* create(const NodeType *type);
    static const NodeType *node_types[MAX_TYPE][MAX_TYPE];
    static bool initialized;
};

CCL_NAMESPACE_END
#endif
