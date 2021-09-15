

#ifndef _POSTPROCESS_GlareNode_h_
#define _POSTPROCESS_GlareNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief GlareNode
 * @ingroup Node
 */

enum EGlareType
{
    GLARE_TYPE_SIMPLE_STAR = 0,
    GLARE_TYPE_FOG_GLOW = 1,
    GLARE_TYPE_STREAKS = 2,
    GLARE_TYPE_GHOSTS = 3,
    GLARE_TYPE_NUMS
};

enum EGlareQuality
{
    GLARE_QUALITY_HIGH = 0,
    GLARE_QUALITY_MEDIUM = 1,
    GLARE_QUALITY_LOW = 2,
    GLARE_QUALITY_NUMS = 2,
};

class PostprocessGlareNode : public PostprocessNode 
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessGlareNode);

	//GlareNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    EGlareType      glare_type;
    EGlareQuality   quality;
    int             iterations;
    float           color_modulation;
    float           mix;
    float           threshold;
    int             streaks;
    float           angle_offset_deg;
    float           fade;
    bool            use_rotate_45;
    int             size;

    float4          image;
};

CCL_NAMESPACE_END
#endif
