

#ifndef _POSTPROCESS_DirectionalBlurNode_h_
#define _POSTPROCESS_DirectionalBlurNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DirectionalBlurNode
 * @ingroup Node
 */

class PostprocessDirectionalBlurNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDirectionalBlurNode);

private:

    int         iterations;
    bool        use_wrap;
    float       center_x;
    float       center_y;
    float       distance;
    float       angle_deg;
    float       spin_deg;
    float       zoom;

    float4      image;

};

CCL_NAMESPACE_END
#endif
