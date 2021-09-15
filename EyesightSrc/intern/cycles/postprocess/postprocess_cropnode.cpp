

#include "postprocess/postprocess_cropnode.h"
#include "postprocess/postprocess_cropoperation.h"
CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessCropNode)
{
    NodeType* type = NodeType::add("pp_crop", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_crop_size, "UseCropSize", false);
    SOCKET_BOOLEAN(relative, "Relative", false);

    SOCKET_INT(min_x, "MinX", 0.f);
    SOCKET_INT(max_x, "MaxX", 0.f);
    SOCKET_INT(min_y, "MinY", 0.f);
    SOCKET_INT(max_y, "MaxY", 0.f);

    SOCKET_FLOAT(rel_min_x, "RelMinX", 0.f);
    SOCKET_FLOAT(rel_max_x, "RelMaxX", 0.f);
    SOCKET_FLOAT(rel_min_y, "RelMinY", 0.f);
    SOCKET_FLOAT(rel_max_y, "RelMaxY", 0.f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");

    return type;
}

PostprocessCropNode::PostprocessCropNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessCropNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
    NodeTwoXYs cropSettings;

    cropSettings.x1 = min_x;
    cropSettings.x2 = max_x;
    cropSettings.y1 = min_y;
    cropSettings.y2 = max_y;
    cropSettings.fac_x1 = rel_min_x;
    cropSettings.fac_x2 = rel_max_x;
    cropSettings.fac_y1 = rel_min_y;
    cropSettings.fac_y2 = rel_max_y;

	CropBaseOperation *operation;
    if (use_crop_size) {
		operation = new CropImageOperation();
	}
	else {
		operation = new CropOperation();
	}
	operation->setCropSettings(cropSettings);
	operation->setRelative(relative);
	converter.addOperation(operation);
	
	converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
	converter.mapOutputSocket(getOutputSocket(), operation->getOutputSocket());
}

CCL_NAMESPACE_END

