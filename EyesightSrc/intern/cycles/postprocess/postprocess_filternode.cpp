

#include "postprocess/postprocess_filternode.h"
#include "postprocess/postprocess_convolutionfilteroperation.h"
#include "postprocess/postprocess_convolutionedgefilteroperation.h"
#include "postprocess/postprocess_postprocess.h"
//#include "bke_node.h"
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessFilterNode)
{
    NodeType* type = NodeType::add("pp_filter", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum filter_type_enum;
    filter_type_enum.insert("soften", CMP_FILT_SOFT);
    filter_type_enum.insert("sharpen", CMP_FILT_SHARP);
    filter_type_enum.insert("laplace", CMP_FILT_LAPLACE);
    filter_type_enum.insert("sobel", CMP_FILT_SOBEL);
    filter_type_enum.insert("prewitt", CMP_FILT_PREWITT);
    filter_type_enum.insert("kirsch", CMP_FILT_KIRSCH);
    filter_type_enum.insert("shadow", CMP_FILT_SHADOW);
    SOCKET_ENUM(filter_type, "FilterType", filter_type_enum, CMP_FILT_SOFT);

    SOCKET_IN_FLOAT(fac, "Fac", 1.f);
    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_FLOAT(image, "Image")

    return type;
}


PostprocessFilterNode::PostprocessFilterNode() : PostprocessNode(node_type)
{
	/* pass */
}

void PostprocessFilterNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	PostprocessInput *inputSocket = this->getInputSocket(0);
	PostprocessInput *inputImageSocket = this->getInputSocket(1);
	PostprocessOutput *outputSocket = this->getOutputSocket(0);
	ConvolutionFilterOperation *operation = NULL;
	
    switch (filter_type) {
		case CMP_FILT_SOFT:
			operation = new ConvolutionFilterOperation();
			operation->set3x3Filter(1 / 16.0f, 2 / 16.0f, 1 / 16.0f, 2 / 16.0f, 4 / 16.0f, 2 / 16.0f, 1 / 16.0f, 2 / 16.0f, 1 / 16.0f);
			break;
		case CMP_FILT_SHARP:
			operation = new ConvolutionFilterOperation();
			operation->set3x3Filter(-1, -1, -1, -1, 9, -1, -1, -1, -1);
			break;
		case CMP_FILT_LAPLACE:
			operation = new ConvolutionEdgeFilterOperation();
			operation->set3x3Filter(-1 / 8.0f, -1 / 8.0f, -1 / 8.0f, -1 / 8.0f, 1.0f, -1 / 8.0f, -1 / 8.0f, -1 / 8.0f, -1 / 8.0f);
			break;
		case CMP_FILT_SOBEL:
			operation = new ConvolutionEdgeFilterOperation();
			operation->set3x3Filter(1, 2, 1, 0, 0, 0, -1, -2, -1);
			break;
		case CMP_FILT_PREWITT:
			operation = new ConvolutionEdgeFilterOperation();
			operation->set3x3Filter(1, 1, 1, 0, 0, 0, -1, -1, -1);
			break;
		case CMP_FILT_KIRSCH:
			operation = new ConvolutionEdgeFilterOperation();
			operation->set3x3Filter(5, 5, 5, -3, -3, -3, -2, -2, -2);
			break;
		case CMP_FILT_SHADOW:
			operation = new ConvolutionFilterOperation();
			operation->set3x3Filter(1, 2, 1, 0, 1, 0, -1, -2, -1);
			break;
		default:
			operation = new ConvolutionFilterOperation();
			operation->set3x3Filter(0, 0, 0, 0, 1, 0, 0, 0, 0);
			break;
	}
	converter.addOperation(operation);
	
	converter.mapInputSocket(inputImageSocket, operation->getInputSocket(0));
	converter.mapInputSocket(inputSocket, operation->getInputSocket(1));
	converter.mapOutputSocket(outputSocket, operation->getOutputSocket());
//{{ robobeg : 2017-10-27	
	//converter.addPreview(operation->getOutputSocket(0));
//}} robobeg : 2017-10-27	
}

CCL_NAMESPACE_END

