
#ifndef __POSTPROCESS_MAPVALUENODE_H__
#define __POSTPROCESS_MAPVALUENODE_H__

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief MapValueNode
 * @ingroup Node
 */



class PostprocessMapValueNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMapValueNode)

	//MapValueNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    float               offset;
    float               size;
    bool                use_min;
    float               min;
    bool                use_max;
    float               max;

    float               value;
};

CCL_NAMESPACE_END

#endif  /* __POSTPROCESS_MAPVALUENODE_H__ */