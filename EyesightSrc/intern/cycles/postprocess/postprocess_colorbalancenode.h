

#ifndef _POSTPROCESS_ColorBalanceNode_h_
#define _POSTPROCESS_ColorBalanceNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief ColorBalanceNode
 * @ingroup Node
 */

enum ECorrectionMethodType
{
    CORRECTION_METHOD_LIFT_GAMMA_GAIN = 0,
    CORRECTION_METHOD_OFFSET_POWER_SLOPE = 1,
};

//struct NodeColorBalance
//{
//    /* ASC CDL parameters */
//    float3 slope;
//    float3 offset;
//    float3 power;
//    float  offset_basis;
//    /* LGG parameters */
//    float3 lift;
//    float3 gamma;
//    float3 gain;
//
//    NodeColorBalance();
//};


class PostprocessColorBalanceNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessColorBalanceNode);
	//ColorBalanceNode(bNode *editorNode);
	//void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;

private:

    ECorrectionMethodType   correction_method;
    float3                  lift;
    float3                  gamma;
    float3                  gain;
    float3                  offset;
    float3                  power;
    float3                  slope;
    float                   offset_basis;

    float                   fac;
    float4                  image;
};

CCL_NAMESPACE_END
#endif  /* COM_ColorBalanceNODE_H */
