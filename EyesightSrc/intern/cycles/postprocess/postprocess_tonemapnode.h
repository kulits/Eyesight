

#ifndef _POSTPROCESS_TonemapNode_h_
#define _POSTPROCESS_TonemapNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

enum ETonemapType
{
    TONEMAP_TYPE_RH_SIMPLE = 0,
    TONEMAP_TYPE_RD_PHOTORECEPTOR = 1,
};

/**
 * @brief TonemapNode
 * @ingroup Node
 */
class PostprocessTonemapNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessTonemapNode)

private:

    ETonemapType        tonemap_type;
    float               key;
    float               offset;
    float               gamma;
    float               intensity;
    float               contrast;
    float               adaptation;
    float               correction;

    float4              image;
};

CCL_NAMESPACE_END
#endif
