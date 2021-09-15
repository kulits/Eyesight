

#ifndef _POSTPROCESS_DistanceMatteNode_h_
#define _POSTPROCESS_DistanceMatteNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


enum EDistanceMatteColorSpace
{
    CMP_NODE_DISTANCE_MATTE_CS_RGB = 1,
    CMP_NODE_DISTANCE_MATTE_CS_YCC = 2,
};

/**
 * @brief DistanceMatteNode
 * @ingroup Node
 */
class PostprocessDistanceMatteNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessDistanceMatteNode);

private:

    EDistanceMatteColorSpace
                        channel;
    float               tolerance;
    float               falloff;

    float4              image;
    float4              key_color;

};

CCL_NAMESPACE_END
#endif  /* COM_DistanceMatteNODE_H */
