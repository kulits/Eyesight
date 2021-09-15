

#include "postprocess/postprocess_glarenode.h"
#include "postprocess/postprocess_glarethresholdoperation.h"
#include "postprocess/postprocess_glaresimplestaroperation.h"
#include "postprocess/postprocess_glarestreaksoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_mixoperation.h"
#include "postprocess/postprocess_fastgaussianbluroperation.h"
#include "postprocess/postprocess_glareghostoperation.h"
#include "postprocess/postprocess_glarefogglowoperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessGlareNode)
{
    NodeType* type = NodeType::add("pp_glare", create, NodeType::POSTPROCESS);

    static NodeEnum glare_type_enum;
    glare_type_enum.insert("simple_star", GLARE_TYPE_SIMPLE_STAR);
    glare_type_enum.insert("fog_glow", GLARE_TYPE_FOG_GLOW);
    glare_type_enum.insert("streaks", GLARE_TYPE_STREAKS);
    glare_type_enum.insert("ghosts", GLARE_TYPE_GHOSTS);
    SOCKET_ENUM(glare_type, "GlareType", glare_type_enum, GLARE_TYPE_STREAKS);

    static NodeEnum glare_quality_enum;
    glare_quality_enum.insert("high", GLARE_QUALITY_HIGH);
    glare_quality_enum.insert("medium", GLARE_QUALITY_MEDIUM);
    glare_quality_enum.insert("low", GLARE_QUALITY_LOW);
    SOCKET_ENUM(quality, "Quality", glare_quality_enum, GLARE_QUALITY_MEDIUM);

    SOCKET_INT(iterations, "Iterations", 3);
    SOCKET_FLOAT(color_modulation, "ColorModulation", 0.25f);
    SOCKET_FLOAT(mix, "Mix", 0.f);
    SOCKET_FLOAT(threshold, "Threshold", 1.f);
    SOCKET_INT(streaks, "Streaks", 4);
    SOCKET_FLOAT(angle_offset_deg, "AngleOffsetDeg", 0.f);
    SOCKET_FLOAT(fade, "Fade", 0.9f);
    SOCKET_BOOLEAN(use_rotate_45, "UseRotate45", true);
    SOCKET_INT(size, "Size", 8);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessGlareNode::PostprocessGlareNode() 
    : PostprocessNode(node_type)
{
    glare_type = GLARE_TYPE_STREAKS;
    quality = GLARE_QUALITY_MEDIUM;
    iterations = 3;
    color_modulation = 0.25f;
    mix = 0.f;
    threshold = 1.f;
    streaks = 4;
    angle_offset_deg = 0.f;
    fade = 0.9f;
    use_rotate_45 = true;
    size = 8;

    image = make_float4(1, 1, 1, 1);

}

void PostprocessGlareNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	GlareBaseOperation *glareoperation = NULL;
    switch (glare_type) 
    {
    case GLARE_TYPE_SIMPLE_STAR: // simple star
		glareoperation = new GlareSimpleStarOperation();
		break;
    case GLARE_TYPE_FOG_GLOW: // fog glow
        glareoperation = new GlareFogGlowOperation();
        break;
    case GLARE_TYPE_STREAKS: // streaks
        glareoperation = new GlareStreaksOperation();
        break;
    case GLARE_TYPE_GHOSTS:
    default:
        glareoperation = new GlareGhostOperation();
        break;
	}

    NodeGlare settings;

    settings.quality = (int)quality;
    settings.type = (int)glare_type;
    settings.iter = iterations;
    settings.colmod = color_modulation;
    settings.mix = mix;
    settings.threshold = threshold;
    settings.star_45 = use_rotate_45;
    settings.streaks = streaks;
    settings.angle_ofs = angle_offset_deg * (M_PI_F / 180.f);
    settings.fade = fade;
    settings.size = size;


    glareoperation->setGlareSettings(settings);
	
	GlareThresholdOperation *thresholdOperation = new GlareThresholdOperation();
    thresholdOperation->setGlareSettings(settings);
	
	SetValueOperation *mixvalueoperation = new SetValueOperation();
	mixvalueoperation->setValue(0.5f + mix * 0.5f);
	
	MixGlareOperation *mixoperation = new MixGlareOperation();
	mixoperation->setResolutionInputSocketIndex(1);
	mixoperation->getInputSocket(2)->setResizeMode(COM_SC_FIT);
	
	converter.addOperation(glareoperation);
	converter.addOperation(thresholdOperation);
	converter.addOperation(mixvalueoperation);
	converter.addOperation(mixoperation);

	converter.mapInputSocket(getInputSocket(0), thresholdOperation->getInputSocket(0));
	converter.addLink(thresholdOperation->getOutputSocket(), glareoperation->getInputSocket(0));
	
	converter.addLink(mixvalueoperation->getOutputSocket(), mixoperation->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(0), mixoperation->getInputSocket(1));
	converter.addLink(glareoperation->getOutputSocket(), mixoperation->getInputSocket(2));
	converter.mapOutputSocket(getOutputSocket(), mixoperation->getOutputSocket());

}

CCL_NAMESPACE_END

