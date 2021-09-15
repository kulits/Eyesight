

#include "postprocess/postprocess_directionalblurnode.h"
//#include "dna_node_types.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_directionalbluroperation.h"
#include "util/util_bli_math_rotation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessDirectionalBlurNode)
{
    NodeType* type = NodeType::add("pp_dblur", create, NodeType::POSTPROCESS);


    SOCKET_INT(iterations, "Iterations", 1);
    SOCKET_BOOLEAN(use_wrap, "UseWrap", false);
    SOCKET_FLOAT(center_x, "CenterX", 0.5f);
    SOCKET_FLOAT(center_y, "CenterY", 0.5f);
    SOCKET_FLOAT(distance, "Distance", 0.f);
    SOCKET_FLOAT(angle_deg, "AngleDeg", 0.f);
    SOCKET_FLOAT(spin_deg, "SpinDeg", 0.f);
    SOCKET_FLOAT(zoom, "Zoom", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}


PostprocessDirectionalBlurNode::PostprocessDirectionalBlurNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessDirectionalBlurNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    NodeDBlurData data;

    data.iter = iterations;
    data.wrap = use_wrap;
    data.center_x = center_x;
    data.center_y = center_y;
    data.distance = distance;
    data.angle = DEG2RADF(angle_deg);
    data.spin = DEG2RADF(spin_deg);
    data.zoom = zoom;

	DirectionalBlurOperation *operation = new DirectionalBlurOperation();
	operation->setQuality(context.getQuality());
	operation->setData(data);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket());
}

CCL_NAMESPACE_END

