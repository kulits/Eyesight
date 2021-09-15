
#ifndef _POSTPROCESS_OutputFileNode_h_
#define _POSTPROCESS_OutputFileNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief OutputFileNode
 * @ingroup Node
 */
class PostprocessOutputFileNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessOutputFileNode);

private:

    float4      image;
};

CCL_NAMESPACE_END
#endif
