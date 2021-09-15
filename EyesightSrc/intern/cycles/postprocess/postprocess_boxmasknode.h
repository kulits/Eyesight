
#ifndef _POSTPROCESS_BoxMaskNode_h_
#define _POSTPROCESS_BoxMaskNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

class PostprocessBoxMaskNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessBoxMaskNode);

private:

    EMastkType  mask_type;
    float       x;
    float       y;
    float       width;
    float       height;
    float       rotation_deg;

    float       mask;
    float       value;
};

CCL_NAMESPACE_END
#endif
