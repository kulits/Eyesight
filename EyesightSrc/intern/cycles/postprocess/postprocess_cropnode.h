

#ifndef _POSTPROCESS_CropNode_h_
#define _POSTPROCESS_CropNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief CropNode
 * @ingroup Node
 */
class PostprocessCropNode : public PostprocessNode {
public:

    POSTPROCESS_NODE_CLASS(PostprocessCropNode)

private:

    bool                use_crop_size;
    bool                relative;

    int                 min_x;
    int                 max_x;
    int                 min_y;
    int                 max_y;
    float               rel_min_x;
    float               rel_max_x;
    float               rel_min_y;
    float               rel_max_y;

    float4              image;
};

CCL_NAMESPACE_END
#endif


