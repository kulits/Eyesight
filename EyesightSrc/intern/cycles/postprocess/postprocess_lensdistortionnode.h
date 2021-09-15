
#ifndef _POSTPROCESS_LensDistortionNode_h_
#define _POSTPROCESS_LensDistortionNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief LensDistortionNode
 * @ingroup Node
 */
class PostprocessLensDistortionNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessLensDistortionNode);

private:

    bool                use_projector;
    bool                use_jitter;
    bool                use_fit;

    float4              image;
    float               distort;
    float               dispersion;

};




CCL_NAMESPACE_END
#endif
