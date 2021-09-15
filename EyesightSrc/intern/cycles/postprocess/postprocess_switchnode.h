

#ifndef _POSTPROCESS_SwitchNode_h_
#define _POSTPROCESS_SwitchNode_h_

#include "postprocess/postprocess_node.h"
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief SwitchNode
 * @ingroup Node
 */
class PostprocessSwitchNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessSwitchNode);

private:

    bool                check;

    float4              off;
    float4              on;
};
CCL_NAMESPACE_END
#endif
