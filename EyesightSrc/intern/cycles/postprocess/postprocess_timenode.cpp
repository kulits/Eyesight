

#include "postprocess/postprocess_timenode.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_postprocess.h"
//extern "C" {
//#  include "BKE_colortools.h"
//}
#include "util/util_bli_utildefines.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessTimeNode)
{
    NodeType* type = NodeType::add("pp_time", create, NodeType::POSTPROCESS);


    SOCKET_OUT_COLOR4(fac, "Fac");

    return type;
}



PostprocessTimeNode::PostprocessTimeNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessTimeNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	SetValueOperation *operation = new SetValueOperation();

	/* stack order output: fac */
	float fac = 0.0f;
	//const int framenumber = context.getFramenumber();

	//if (framenumber < node->custom1) {
	//	fac = 0.0f;
	//}
	//else if (framenumber > node->custom2) {
	//	fac = 1.0f;
	//}
	//else if (node->custom1 < node->custom2) {
	//	fac = (context.getFramenumber() - node->custom1) / (float)(node->custom2 - node->custom1);
	//}

	//curvemapping_initialize((CurveMapping *)node->storage);
	//fac = curvemapping_evaluateF((CurveMapping *)node->storage, 0, fac);
	//operation->setValue(CLAMPIS(fac, 0.0f, 1.0f));
    operation->setValue(0.f);
	converter.addOperation(operation);
	
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

