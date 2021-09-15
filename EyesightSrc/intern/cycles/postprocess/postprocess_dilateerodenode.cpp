

#include "postprocess/postprocess_dilateerodenode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_dilateerodeoperation.h"
#include "postprocess/postprocess_antialiasoperation.h"
#include "postprocess/postprocess_gaussianalphaxbluroperation.h"
#include "postprocess/postprocess_gaussianalphaybluroperation.h"
#include "util/util_bli_math_base.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessDilateErodeNode)
{
    NodeType* type = NodeType::add("pp_dilateerode", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum mode_enum;
    mode_enum.insert("step", CMP_NODE_DILATEERODE_STEP);
    mode_enum.insert("threshold", CMP_NODE_DILATEERODE_DISTANCE_THRESH);
    mode_enum.insert("distance", CMP_NODE_DILATEERODE_DISTANCE);
    mode_enum.insert("feather", CMP_NODE_DILATEERODE_DISTANCE_FEATHER);
    SOCKET_ENUM(mode, "Mode", mode_enum, CMP_NODE_DILATEERODE_STEP);

    SOCKET_INT(distance, "Distance", 0);
    SOCKET_FLOAT(edge, "Edge", 0.f);

    static NodeEnum falloff_enum;
    falloff_enum.insert("smooth", PROP_SMOOTH);
    falloff_enum.insert("sphere", PROP_SPHERE);
    falloff_enum.insert("root", PROP_ROOT);
    falloff_enum.insert("inverse_square", PROP_INVSQUARE);
    falloff_enum.insert("sharp", PROP_SHARP);
    falloff_enum.insert("linear", PROP_LIN);
    SOCKET_ENUM(falloff, "Falloff", falloff_enum, PROP_SMOOTH);

    SOCKET_IN_FLOAT(mask, "Mask", 0.f);

    SOCKET_OUT_FLOAT(mask, "Mask");

    return type;
}


PostprocessDilateErodeNode::PostprocessDilateErodeNode() : PostprocessNode(node_type)
{
	/* initialize node data */
	NodeBlurData *data = &m_alpha_blur;
	//memset(data, 0, sizeof(NodeBlurData));
	data->filtertype = R_FILTER_GAUSS;

    if (distance > 0) {
        data->sizex = data->sizey = distance;
	}
	else {
        data->sizex = data->sizey = -distance;
	}
}

void PostprocessDilateErodeNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	
    switch (mode)
    {
    case CMP_NODE_DILATEERODE_DISTANCE_THRESH:
        {
            DilateErodeThresholdOperation *operation = new DilateErodeThresholdOperation();
            operation->setDistance(distance);
            operation->setInset(edge);
            converter.addOperation(operation);

            converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));

            if (edge < 2.0f) {
                AntiAliasOperation *antiAlias = new AntiAliasOperation();
                converter.addOperation(antiAlias);

                converter.addLink(operation->getOutputSocket(), antiAlias->getInputSocket(0));
                converter.mapOutputSocket(getOutputSocket(0), antiAlias->getOutputSocket(0));
            }
            else {
                converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
            }
        }
        break;
    case CMP_NODE_DILATEERODE_DISTANCE:
        {
            if (distance > 0) {
                DilateDistanceOperation *operation = new DilateDistanceOperation();
                operation->setDistance(distance);
                converter.addOperation(operation);

                converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
                converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
            }
            else {
                ErodeDistanceOperation *operation = new ErodeDistanceOperation();
                operation->setDistance(-distance);
                converter.addOperation(operation);

                converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
                converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
            }
        }
        break;
    case CMP_NODE_DILATEERODE_DISTANCE_FEATHER:
        {
            /* this uses a modified gaussian blur function otherwise its far too slow */
            CompositorQuality quality = context.getQuality();

            GaussianAlphaXBlurOperation *operationx = new GaussianAlphaXBlurOperation();
            operationx->setData(m_alpha_blur);
            operationx->setQuality(quality);
            operationx->setFalloff(PROP_SMOOTH);
            converter.addOperation(operationx);

            converter.mapInputSocket(getInputSocket(0), operationx->getInputSocket(0));
            // converter.mapInputSocket(getInputSocket(1), operationx->getInputSocket(1)); // no size input yet

            GaussianAlphaYBlurOperation *operationy = new GaussianAlphaYBlurOperation();
            operationy->setData(m_alpha_blur);
            operationy->setQuality(quality);
            operationy->setFalloff(PROP_SMOOTH);
            converter.addOperation(operationy);

            converter.addLink(operationx->getOutputSocket(), operationy->getInputSocket(0));
            // converter.mapInputSocket(getInputSocket(1), operationy->getInputSocket(1)); // no size input yet
            converter.mapOutputSocket(getOutputSocket(0), operationy->getOutputSocket());
            //{{ robobeg : 2017-10-27		
            //converter.addPreview(operationy->getOutputSocket());
            //}} robobeg : 2017-10-27		

            /* TODO? */
            /* see gaussian blue node for original usage */
    #if 0
            if (!connectedSizeSocket) {
                operationx->setSize(size);
                operationy->setSize(size);
            }
    #else
            operationx->setSize(1.0f);
            operationy->setSize(1.0f);
    #endif
            operationx->setSubtract(distance < 0);
            operationy->setSubtract(distance < 0);

            operationx->setFalloff(falloff);
            operationy->setFalloff(falloff);
        }
        break;
    default:
        {
            if (distance > 0) 
            {
                DilateStepOperation *operation = new DilateStepOperation();
                operation->setIterations(distance);
                converter.addOperation(operation);

                converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
                converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
            }
            else {
                ErodeStepOperation *operation = new ErodeStepOperation();
                operation->setIterations(-distance);
                converter.addOperation(operation);

                converter.mapInputSocket(getInputSocket(0), operation->getInputSocket(0));
                converter.mapOutputSocket(getOutputSocket(0), operation->getOutputSocket(0));
            }
        }
    }
}

CCL_NAMESPACE_END

