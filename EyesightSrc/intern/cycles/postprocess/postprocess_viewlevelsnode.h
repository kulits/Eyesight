

#ifndef _POSTPROCESS_ViewLevelsNode_h_
#define _POSTPROCESS_ViewLevelsNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief ViewLevelsNode
 * @ingroup Node
 */

enum EViewLevelsChannelType
{
    VIEWLEVELS_CHANNEL_COMBINED_RGB = 1,
    VIEWLEVELS_CHANNEL_RED = 2,
    VIEWLEVELS_CHANNEL_GREEN = 3,
    VIEWLEVELS_CHANNEL_BLUE = 4,
    VIEWLEVELS_CHANNEL_LUMINANCE = 5,
};

class PostprocessViewLevelsNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessViewLevelsNode);

private:

    EViewLevelsChannelType  channel;
    float4                  image;

};

CCL_NAMESPACE_END
#endif
