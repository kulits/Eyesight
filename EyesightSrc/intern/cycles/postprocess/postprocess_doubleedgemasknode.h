

#ifndef _POSTPROCESS_DoubleEdgeMaskNode_h_
#define _POSTPROCESS_DoubleEdgeMaskNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DoubleEdgeMaskNode
 * @ingroup Node
 */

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

class PostprocessDoubleEdgeMaskNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDoubleEdgeMaskNode);

private:

    EInnerEdgeMode  inner_mode;
    EBufEdgeMode    edge_mode;

    float           inner_mask;
    float           outer_mask;
};

CCL_NAMESPACE_END
#endif
