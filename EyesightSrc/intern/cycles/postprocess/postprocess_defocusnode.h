

#ifndef _POSTPROCESS_DefocusNode_h_
#define _POSTPROCESS_DefocusNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DefocusNode
 * @ingroup Node
 */
class PostprocessDefocusNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDefocusNode);

private:

    int                 bokeh;
    float               angle_deg;
    bool                use_gamma_correction;
    float               f_stop;
    float               blur_max;
    float               threshold;
    bool                use_preview;
    bool                use_zbuffer;
    float               z_scale;

    float4              image;
    float               z;
};

CCL_NAMESPACE_END
#endif
