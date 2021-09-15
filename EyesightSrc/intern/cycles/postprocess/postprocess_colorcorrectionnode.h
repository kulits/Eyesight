

#ifndef _POSTPROCESS_ColorCorrectionNode_h_
#define _POSTPROCESS_ColorCorrectionNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorCorrectionNode
 * @ingroup Node
 */

struct ColorCorrectionData {
    float saturation;
    float contrast;
    float gamma;
    float gain;
    float lift;
};



class PostprocessColorCorrectionNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorCorrectionNode);

private:

    bool            red;
    bool            green;
    bool            blue;

    float           midtones_start;
    float           midtones_end;
    ColorCorrectionData master;
    ColorCorrectionData shadows;
    ColorCorrectionData midtones;
    ColorCorrectionData highlights;

    float4          image;
    float           mask;

};

CCL_NAMESPACE_END
#endif
