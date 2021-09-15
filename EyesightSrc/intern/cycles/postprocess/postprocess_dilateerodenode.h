

#ifndef _POSTPROCESS_DilateErodeNode_h_
#define _POSTPROCESS_DilateErodeNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief DilateErodeNode
 * @ingroup Node
 */

enum EDialateErodeMode
{
    CMP_NODE_DILATEERODE_STEP = 0,
    CMP_NODE_DILATEERODE_DISTANCE_THRESH = 1,
    CMP_NODE_DILATEERODE_DISTANCE = 2,
    CMP_NODE_DILATEERODE_DISTANCE_FEATHER = 3,
};


class PostprocessDilateErodeNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDilateErodeNode);

private:

    EDialateErodeMode   mode;
    int                 distance;
    float               edge;
    int                 falloff;

    float               mask;

    NodeBlurData        m_alpha_blur; /* only used for blurring alpha, since the dilate/erode node doesnt have this */

};

CCL_NAMESPACE_END
#endif
