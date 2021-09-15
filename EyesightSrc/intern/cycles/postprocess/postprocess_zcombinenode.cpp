

#include "postprocess/postprocess_zcombinenode.h"

#include "postprocess/postprocess_zcombineoperation.h"

#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_mathbaseoperation.h"
#include "postprocess/postprocess_antialiasoperation.h"
#include "postprocess/postprocess_mixoperation.h"

//#include "DNA_material_types.h" // the ramp types

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessZCombineNode)
{
    NodeType* type = NodeType::add("pp_zcombine", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_alpha, "UseAlpha", false);
    SOCKET_BOOLEAN(use_antialias_z, "UseAntialiasZ", true);

    SOCKET_IN_COLOR4(image1, "Image1", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(z1, "Z1", 1.f);
    SOCKET_IN_COLOR4(image2, "Image2", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(z2, "Z2", 1.f);

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(z, "Z");

    return type;
}

PostprocessZCombineNode::PostprocessZCombineNode() : PostprocessNode(node_type)
{
}


void PostprocessZCombineNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	//if ((context.getRenderData()->scemode & R_FULL_SAMPLE) || this->getbNode()->custom2) 
    if ( !use_antialias_z )
    {
		ZCombineOperation *operation = NULL;
		//if (this->getbNode()->custom1) 
        if ( use_alpha )
        {
			operation = new ZCombineAlphaOperation();
		}
		else {
			operation = new ZCombineOperation();
		}
		converter.addOperation(operation);
		
		converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), operation->getInputSocket(1));
		converter.mapInputSocket(getInputSocket(2), operation->getInputSocket(2));
		converter.mapInputSocket(getInputSocket(3), operation->getInputSocket(3));
		converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
		
		MathMinimumOperation *zoperation = new MathMinimumOperation();
		converter.addOperation(zoperation);
		
		converter.mapInputSocket(getInputSocket(1), zoperation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(3), zoperation->getInputSocket(1));
		converter.mapOutputSocket(getOutputSocket(1), zoperation->getOutputSocket());
	}
	else {
		/* XXX custom1 is "use_alpha", what on earth is this supposed to do here?!? */
		// not full anti alias, use masking for Z combine. be aware it uses anti aliasing.
		// step 1 create mask
		NodeOperation *maskoperation;
		//if (this->getbNode()->custom1) 
        if ( use_alpha )
        {
			maskoperation = new MathGreaterThanOperation();
			converter.addOperation(maskoperation);
			
			converter.mapInputSocket(getInputSocket(1), maskoperation->getInputSocket(0));
			converter.mapInputSocket(getInputSocket(3), maskoperation->getInputSocket(1));
		}
		else {
			maskoperation = new MathLessThanOperation();
			converter.addOperation(maskoperation);
			
			converter.mapInputSocket(getInputSocket(1), maskoperation->getInputSocket(0));
			converter.mapInputSocket(getInputSocket(3), maskoperation->getInputSocket(1));
		}

		// step 2 anti alias mask bit of an expensive operation, but does the trick
		AntiAliasOperation *antialiasoperation = new AntiAliasOperation();
		converter.addOperation(antialiasoperation);
		
		converter.addLink(maskoperation->getOutputSocket(), antialiasoperation->getInputSocket(0));

		// use mask to blend between the input colors.
		//ZCombineMaskOperation *zcombineoperation = this->getbNode()->custom1 ? new ZCombineMaskAlphaOperation() : new ZCombineMaskOperation();
        ZCombineMaskOperation *zcombineoperation = use_alpha ? new ZCombineMaskAlphaOperation() : new ZCombineMaskOperation();
		converter.addOperation(zcombineoperation);
		
		converter.addLink(antialiasoperation->getOutputSocket(), zcombineoperation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(0), zcombineoperation->getInputSocket(1));
		converter.mapInputSocket(getInputSocket(2), zcombineoperation->getInputSocket(2));
		converter.mapOutputSocket(getOutputSocket(0), zcombineoperation->getOutputSocket());

		MathMinimumOperation *zoperation = new MathMinimumOperation();
		converter.addOperation(zoperation);
		
		converter.mapInputSocket(getInputSocket(1), zoperation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(3), zoperation->getInputSocket(1));
		converter.mapOutputSocket(getOutputSocket(1), zoperation->getOutputSocket());
	}
}

CCL_NAMESPACE_END

