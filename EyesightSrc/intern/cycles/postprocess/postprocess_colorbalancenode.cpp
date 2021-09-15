

#include "postprocess/postprocess_colorbalancenode.h"
#include "postprocess/postprocess_colorbalancelggoperation.h"
#include "postprocess/postprocess_colorbalanceasccdloperation.h"
#include "postprocess/postprocess_postprocess.h"
//#include "BKE_node.h"
#include "postprocess/postprocess_mixoperation.h"
CCL_NAMESPACE_BEGIN


//NodeColorBalance::NodeColorBalance()
//{
//    slope = power = gain = gamma = lift = make_float3(1, 1, 1);
//    offset = make_float3(0, 0, 0);
//    offset_basis = 0.f;
//}

NODE_DEFINE(PostprocessColorBalanceNode)
{
    NodeType* type = NodeType::add("pp_colorbalance", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum correction_method_enum;
    correction_method_enum.insert("lift_gamma_gain", CORRECTION_METHOD_LIFT_GAMMA_GAIN);
    correction_method_enum.insert("offset_power_slope", CORRECTION_METHOD_OFFSET_POWER_SLOPE);
    SOCKET_ENUM(correction_method, "CorrectionMethod", correction_method_enum, CORRECTION_METHOD_LIFT_GAMMA_GAIN);

    SOCKET_VECTOR(lift, "Lift", make_float3(1, 1, 1));
    SOCKET_VECTOR(gamma, "Gamma", make_float3(1, 1, 1));
    SOCKET_VECTOR(gain, "Gain", make_float3(1, 1, 1));
    SOCKET_VECTOR(offset, "Offset", make_float3(0, 0, 0));
    SOCKET_VECTOR(power, "Power", make_float3(1, 1, 1));
    SOCKET_VECTOR(slope, "Slope", make_float3(1, 1, 1));
    SOCKET_FLOAT(offset_basis, "Basis", 0.f);

    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessColorBalanceNode::PostprocessColorBalanceNode() : PostprocessNode(node_type)
{
}

void PostprocessColorBalanceNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{

	
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputImageSocket = this->getInputSocket(1);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	
	NodeOperation *operation;
    if (correction_method == CORRECTION_METHOD_LIFT_GAMMA_GAIN) 
    {
		ColorBalanceLGGOperation *operationLGG = new ColorBalanceLGGOperation();

		float3 lift_lgg, gamma_inv;
		for (int c = 0; c < 3; c++) 
        {
			lift_lgg[c] = 2.0f - lift[c];
			gamma_inv[c] = (gamma[c] != 0.0f) ? 1.0f / gamma[c] : 1000000.0f;
		}

		operationLGG->setGain(gain);
		operationLGG->setLift(lift_lgg);
		operationLGG->setGammaInv(gamma_inv);
		operation = operationLGG;
	}
	else 
    {
		ColorBalanceASCCDLOperation *operationCDL = new ColorBalanceASCCDLOperation();

        float3 offset_ = offset + make_float3(offset_basis, offset_basis, offset_basis);

        operationCDL->setOffset(offset_);
		operationCDL->setPower(power);
		operationCDL->setSlope(slope);
		operation = operationCDL;
	}
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputSocket, operation->getInputSocket(0));
	converter.mapInputSocket(inputImageSocket, operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket(0));
}

CCL_NAMESPACE_END

