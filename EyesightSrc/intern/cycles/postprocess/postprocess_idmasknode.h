

#ifndef _POSTPROCESS_IDMaskNode_h_
#define _POSTPROCESS_IDMaskNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief IDMaskNode
 * @ingroup Node
 */

class PostprocessIDMaskNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessIDMaskNode);

private:

    int         index;
    bool        use_antialiasing;

    float       id_value;
};

CCL_NAMESPACE_END
#endif
