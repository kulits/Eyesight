

#include "postprocess/postprocess_bokehimagenode.h"
#include "postprocess/postprocess_bokehimageoperation.h"
#include "postprocess/postprocess_postprocess.h"
#include "util/util_bli_math_rotation.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessBokehImageNode)
{
    NodeType* type = NodeType::add("pp_bokeimage", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(angle_deg, "AngleDeg", 0.f);
    SOCKET_INT(flaps, "Flaps", 5);
    SOCKET_FLOAT(rounding, "Rounding", 0.f);
    SOCKET_FLOAT(catadioptric, "Catadioptric", 0.f);
    SOCKET_FLOAT(shift, "Shift", 0.f);

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessBokehImageNode::PostprocessBokehImageNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessBokehImageNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
    NodeBokehImage data;
    data.angle = DEG2RADF(angle_deg);
    data.flaps = flaps;
    data.rounding = rounding;
    data.catadioptric = catadioptric;
    data.lensshift = shift;

	BokehImageOperation *operation = new BokehImageOperation();

    operation->setData(data);
	
	converter.addOperation(operation);
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
	
//{{ robobeg : 2017-10-27
	//converter.addPreview(operation->getOutputSocket(0));
//}} robobeg : 2017-10-27
}

CCL_NAMESPACE_END

