

#include "postprocess/postprocess_alphaovernode.h"

#include "postprocess/postprocess_mixoperation.h"
#include "postprocess/postprocess_alphaoverkeyoperation.h"
#include "postprocess/postprocess_alphaovermixedoperation.h"
#include "postprocess/postprocess_alphaoverpremultiplyoperation.h"

#include "postprocess/postprocess_setvalueoperation.h"
//#include "DNA_material_types.h" // the ramp types
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessAlphaOverNode)
{
    NodeType* type = NodeType::add("pp_alphaover", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_premultiply, "UsePremultiply", false);
    SOCKET_FLOAT(premul, "Premul", 0.f);


    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(image1, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_COLOR4(image2, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessAlphaOverNode::PostprocessAlphaOverNode() : PostprocessNode(node_type)
{
    use_premultiply = false;
    premul = 0.f;

    fac = 1.f;
    image1 = make_float4(1, 1, 1, 1);
    image2 = make_float4(1, 1, 1, 1);
}


void PostprocessAlphaOverNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *color1Socket = this->getInputSocket(1);
	PostprocessInput *color2Socket = this->getInputSocket(2);
	
	MixBaseOperation *convertProg;

    if (premul != 0.0f) 
    {
		AlphaOverMixedOperation *mixOperation  = new AlphaOverMixedOperation();
        mixOperation->setX(premul);
		convertProg = mixOperation;
	
	}
    else if (use_premultiply) 
    {
		convertProg = new AlphaOverKeyOperation();
	}
	else 
    {
		convertProg = new AlphaOverPremultiplyOperation();
	}
	
	convertProg->setUseValueAlphaMultiply(false);
	if (color1Socket->isLinked()) {
		convertProg->setResolutionInputSocketIndex(1);
	}
	else if (color2Socket->isLinked()) {
		convertProg->setResolutionInputSocketIndex(2);
	}
	else {
		convertProg->setResolutionInputSocketIndex(0);
	}
	
	converter.addOperation(convertProg);
	converter.mapInputSocket(getInputSocket(0), convertProg->getInputSocket(0));
	converter.mapInputSocket(getInputSocket(1), convertProg->getInputSocket(1));
	converter.mapInputSocket(getInputSocket(2), convertProg->getInputSocket(2));
	converter.mapOutputSocket(getOutputSocket(0), convertProg->getOutputSocket(0));
}

CCL_NAMESPACE_END

