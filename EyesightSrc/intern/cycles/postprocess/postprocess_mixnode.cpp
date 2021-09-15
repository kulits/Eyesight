

#include "postprocess/postprocess_mixnode.h"

#include "postprocess/postprocess_mixoperation.h"

#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_setvalueoperation.h"
//#include "DNA_material_types.h" // the ramp types

CCL_NAMESPACE_BEGIN




NODE_DEFINE(PostprocessMixNode)
{
    NodeType* type = NodeType::add("pp_mix", create, NodeType::POSTPROCESS);

    static NodeEnum type_enum;

    type_enum.insert("mix", POSTPROCESS_MIX_BLEND);
    type_enum.insert("add", POSTPROCESS_MIX_ADD);
    type_enum.insert("multiply", POSTPROCESS_MIX_MUL);
    type_enum.insert("screen", POSTPROCESS_MIX_SCREEN);
    type_enum.insert("overlay", POSTPROCESS_MIX_OVERLAY);
    type_enum.insert("subtract", POSTPROCESS_MIX_SUB);
    type_enum.insert("divide", POSTPROCESS_MIX_DIV);
    type_enum.insert("difference", POSTPROCESS_MIX_DIFF);
    type_enum.insert("darken", POSTPROCESS_MIX_DARK);
    type_enum.insert("lighten", POSTPROCESS_MIX_LIGHT);
    type_enum.insert("dodge", POSTPROCESS_MIX_DODGE);
    type_enum.insert("burn", POSTPROCESS_MIX_BURN);
    type_enum.insert("hue", POSTPROCESS_MIX_HUE);
    type_enum.insert("saturation", POSTPROCESS_MIX_SAT);
    type_enum.insert("value", POSTPROCESS_MIX_VAL);
    type_enum.insert("color", POSTPROCESS_MIX_COLOR);
    type_enum.insert("soft_light", POSTPROCESS_MIX_SOFT);
    type_enum.insert("linear_light", POSTPROCESS_MIX_LINEAR);
    SOCKET_ENUM(blend_type, "BlendType", type_enum, POSTPROCESS_MIX_BLEND);
    SOCKET_BOOLEAN(use_alpha, "UseAlpha", false);
    SOCKET_BOOLEAN(use_clamp, "UseClamp", false);
    SOCKET_IN_FLOAT(fac, "Fac", 1.0f);

    SOCKET_IN_COLOR4(image1, "Image1", make_float4(1.0f, 1.0f, 1.0f, 1.0f));
    SOCKET_IN_COLOR4(image2, "Image2", make_float4(1.0f, 1.0f, 1.0f, 1.0f));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}



PostprocessMixNode::PostprocessMixNode()
    : PostprocessNode(node_type)
{
	/* pass */
    blend_type = POSTPROCESS_MIX_BLEND;
    use_alpha = false;
    use_clamp = false;
    image1 = make_float4(1.0f, 1.0f, 1.0f, 1.0f);
    image2 = make_float4(1.0f, 1.0f, 1.0f, 1.0f);
    fac = 1.f;
}

void PostprocessMixNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *valueSocket = this->getInputSocket(0);
	PostprocessInput *color1Socket = this->getInputSocket(1);
	PostprocessInput *color2Socket = this->getInputSocket(2);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);

	//bNode *editorNode = this->getbNode();
	//bool useAlphaPremultiply = (this->getbNode()->custom2 & 1) != 0;
	//bool useClamp = (this->getbNode()->custom2 & 2) != 0;
	
    MixBaseOperation *convertProg = nullptr;
	//switch (editorNode->custom1) 
    switch (blend_type)
    {
		case POSTPROCESS_MIX_ADD:
			convertProg = new MixAddOperation();
			break;
		case POSTPROCESS_MIX_MUL:
			convertProg = new MixMultiplyOperation();
			break;
		case POSTPROCESS_MIX_LIGHT:
			convertProg = new MixLightenOperation();
			break;
		case POSTPROCESS_MIX_BURN:
			convertProg = new MixBurnOperation();
			break;
		case POSTPROCESS_MIX_HUE:
			convertProg = new MixHueOperation();
			break;
		case POSTPROCESS_MIX_COLOR:
			convertProg = new MixColorOperation();
			break;
		case POSTPROCESS_MIX_SOFT:
			convertProg = new MixSoftLightOperation();
			break;
		case POSTPROCESS_MIX_SCREEN:
			convertProg = new MixScreenOperation();
			break;
		case POSTPROCESS_MIX_LINEAR:
			convertProg = new MixLinearLightOperation();
			break;
		case POSTPROCESS_MIX_DIFF:
			convertProg = new MixDifferenceOperation();
			break;
		case POSTPROCESS_MIX_SAT:
			convertProg = new MixSaturationOperation();
			break;
		case POSTPROCESS_MIX_DIV:
			convertProg = new MixDivideOperation();
			break;
		case POSTPROCESS_MIX_SUB:
			convertProg = new MixSubtractOperation();
			break;
		case POSTPROCESS_MIX_DARK:
			convertProg = new MixDarkenOperation();
			break;
		case POSTPROCESS_MIX_OVERLAY:
			convertProg = new MixOverlayOperation();
			break;
		case POSTPROCESS_MIX_VAL:
			convertProg = new MixValueOperation();
			break;
		case POSTPROCESS_MIX_DODGE:
			convertProg = new MixDodgeOperation();
			break;

		case POSTPROCESS_MIX_BLEND:
		default:
			convertProg = new MixBlendOperation();
			break;
	}
    convertProg->setUseValueAlphaMultiply(use_alpha);
    convertProg->setUseClamp(use_clamp);
	converter.addOperation(convertProg);
	
	converter.mapInputSocket(valueSocket, convertProg->getInputSocket(0));
	converter.mapInputSocket(color1Socket, convertProg->getInputSocket(1));
	converter.mapInputSocket(color2Socket, convertProg->getInputSocket(2));
	converter.mapOutputSocket(outputSocket, convertProg->getOutputSocket(0));
//{{ robobeg : 2017-10-27	
	//converter.addPreview(convertProg->getOutputSocket(0));
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

