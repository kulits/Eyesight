

#include "postprocess/postprocess_defines.h"
#include "postprocess/postprocess_renderlayersnode.h"
#include "postprocess/postprocess_renderlayersprog.h"
//#include "postprocess/postprocess_translateoperation.h"
//#include "postprocess/postprocess_rotateoperation.h"
//#include "postprocess/postprocess_scaleoperation.h"
//#include "postprocess/postprocess_setvalueoperation.h"

#include "kernel/kernel_types.h"
#include "render/film.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessRenderLayersNode)
{
    NodeType* type = NodeType::add("pp_r_layers", create, NodeType::POSTPROCESS);

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(alpha, "Alpha");
    SOCKET_OUT_FLOAT(depth, "Depth");
    SOCKET_OUT_FLOAT(mist, "Mist");
    SOCKET_OUT_NORMAL(normal, "Normal");
    SOCKET_OUT_VECTOR(uv, "UV");
    SOCKET_OUT_VECTOR(vector, "Vector");
    SOCKET_OUT_COLOR4(shadow, "Shadow");
    SOCKET_OUT_COLOR4(ao, "AO");
    SOCKET_OUT_COLOR4(diffdir, "DiffDir");
    SOCKET_OUT_COLOR4(diffind, "DiffInd");
    SOCKET_OUT_COLOR4(diffcol, "DiffCol");
    SOCKET_OUT_COLOR4(glossdir, "GlossDir");
    SOCKET_OUT_COLOR4(glossind, "GlossInd");
    SOCKET_OUT_COLOR4(glosscol, "GlossCol");
    SOCKET_OUT_COLOR4(transdir, "TransDir");
    SOCKET_OUT_COLOR4(transind, "TransInd");
    SOCKET_OUT_COLOR4(transcol, "TransCol");
    SOCKET_OUT_COLOR4(subsurfacedir, "SubsurfaceDir");
    SOCKET_OUT_COLOR4(subsurfaceind, "SubsurfaceInd");
    SOCKET_OUT_COLOR4(subsurfacecol, "SubsurfaceCol");
    SOCKET_OUT_COLOR4(emit, "Emit");
    SOCKET_OUT_COLOR4(env, "Env");
#ifdef WITH_CYCLES_DEBUG
    SOCKET_OUT_FLOAT(dbgbvhtraversednodes, "DebugBVHTraversedNodes");
    SOCKET_OUT_FLOAT(dbgbvhtraversednodes, "DebugBVHTraversedInstances");
    SOCKET_OUT_FLOAT(dbgbvhtraversednodes, "DebugBVHIntersections");
    SOCKET_OUT_FLOAT(dbgbvhtraversednodes, "DebugRayBounces");
#endif WITH_CYCLES_DEBUG

    return type;

}
PostprocessRenderLayersNode::PostprocessRenderLayersNode() 
    : PostprocessNode(node_type)
{
    /* pass */
}



void PostprocessRenderLayersNode::testSocketLink(NodeConverter &converter, const CompositorContext &context,
                                      PostprocessOutput *output, RenderLayersProg *operation,
//{{ robobeg : 2017-10-30
                                      //Scene *scene, 
//}} robobeg : 2017-10-30
                                      int layerId
//{{ robobeg : 2017-10-30
                                      //, bool is_preview
//}} robobeg : 2017-10-30             
                                      ) const
{
//{{ robobeg : 2017-10-30
	//operation->setScene(scene);
//}} robobeg : 2017-10-30
	operation->setLayerId(layerId);
//{{ robobeg : 2017-10-30
	//operation->setRenderData(context.getRenderData());
//}} robobeg : 2017-10-30
	operation->setViewName(context.getViewName());

	converter.mapOutputSocket(output, operation->getOutputSocket());
	converter.addOperation(operation);
	
//{{ robobeg : 2017-10-27
	//if (is_preview) /* only for image socket */
	//	converter.addPreview(operation->getOutputSocket());
//}} robobeg : 2017-10-27
}

void PostprocessRenderLayersNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
    //{{ robobeg : 2017-10-30    
    //Scene *scene = (Scene *)this->getbNode()->id;
    //short layerId = this->getbNode()->custom1;
    //Render *re = (scene) ? RE_GetRender(scene->id.name) : NULL;
    //int numberOfOutputs = this->getNumberOfOutputSockets();
    //
    //if (re) {
    //	RenderResult *rr = RE_AcquireResultRead(re);
    //	if (rr) {
    //		SceneRenderLayer *srl = (SceneRenderLayer *)BLI_findlink(&scene->r.layers, layerId);
    //		if (srl) {
    //			RenderLayer *rl = RE_GetRenderLayer(rr, srl->name);
    //			if (rl) {
    //				for (int i = 0; i < numberOfOutputs; i++) {
    //					PostprocessOutput *output = this->getOutputSocket(i);
    //					NodeImageLayer *storage = (NodeImageLayer*) output->getbNodeSocket()->storage;
    //					RenderPass *rpass = (RenderPass*) BLI_findstring(&rl->passes, storage->pass_name, offsetof(RenderPass, name));
    //					if (rpass) {
    //						if (STREQ(rpass->name, RE_PASSNAME_COMBINED) && STREQ(output->getbNodeSocket()->name, "Alpha")) {
    //							testSocketLink(converter, context, output, new RenderLayersAlphaProg(rpass->name, COM_DT_VALUE, rpass->channels), scene, layerId, false);
    //						}
    //						else if (STREQ(rpass->name, RE_PASSNAME_Z)) {
    //							testSocketLink(converter, context, output, new RenderLayersDepthProg(rpass->name, COM_DT_VALUE, rpass->channels), scene, layerId, false);
    //						}
    //						else {
    //							SocketDataCategory type = ((rpass->channels == 4)? COM_DT_COLOR : ((rpass->channels == 3)? COM_DT_VECTOR : COM_DT_VALUE));
    //							testSocketLink(converter, context, output, new RenderLayersProg(rpass->name, type, rpass->channels), scene, layerId, STREQ(output->getbNodeSocket()->name, "Image"));
    //						}
    //					}
    //				}
    //			}
    //		}
    //	}
    //	RE_ReleaseResult(re);
    //}
    short layerId = 0;
    int numberOfOutputs = this->getNumberOfOutputSockets();
    for (int i = 0; i < numberOfOutputs; i++)
    {
        PostprocessOutput *output = this->getOutputSocket(i);
        Pass pass;
        if (STREQ(output->name().c_str(), "Image") == true
            || STREQ(output->name().c_str(), "Alpha") == true)
        {
            postprocess_query_render_layer_pass_info(pass, nullptr, nullptr, "Combined");
        }
        else
        {
            postprocess_query_render_layer_pass_info(pass, nullptr, nullptr, output->name().c_str());
        }
        switch (pass.type)
        {
        case PASS_COMBINED:
            if (STREQ(output->name().c_str(), "Alpha") == true)
                testSocketLink(converter, context, output, new RenderLayersAlphaProg("Combined", COM_DT_VALUE, pass.components), layerId);
            else
                testSocketLink(converter, context, output, new RenderLayersProg("Combined", COM_DT_COLOR, pass.components), layerId);
            break;
        case PASS_DEPTH:
        case PASS_MIST:
            testSocketLink(converter, context, output, new RenderLayersDepthProg(output->name().c_str(), COM_DT_VALUE, pass.components), layerId);
            break;
        case PASS_NONE:
            break;
        default:
            testSocketLink(converter, context, output, new RenderLayersProg(output->name().c_str()
                , output->getSocketDataCategory(), pass.components), layerId);
            break;
        }
    }

//}} robobeg : 2017-10-30    
}

CCL_NAMESPACE_END

