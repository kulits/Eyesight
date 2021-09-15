

#include "postprocess/postprocess_compositornode.h"
#include "postprocess/postprocess_compositoroperation.h"
#include "postprocess/postprocess_postprocess.h"


CCL_NAMESPACE_BEGIN



NODE_DEFINE(PostprocessCompositorNode)
{
    NodeType* type = NodeType::add("pp_compositor", create, NodeType::POSTPROCESS);

    SOCKET_BOOLEAN(use_alpha, "UseAlpha", false);;

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.0f, 0.0f, 0.0f, 0.0f));
    SOCKET_IN_FLOAT(alpha, "Alpha", 1.f);
    SOCKET_IN_FLOAT(z, "Z", 1.f);

    return type;
}



//{{ robobeg : 2017-10-30
//CompositorNode::CompositorNode(bNode *editorNode) : Node(editorNode)
PostprocessCompositorNode::PostprocessCompositorNode()
    : PostprocessNode(node_type)
//}} robobeg : 2017-10-30
{
    use_alpha = false;
	/* pass */
    image = make_float4(0.0f, 0.0f, 0.0f, 0.0f);
    alpha = 1.f;
    z = 1.f;

}

void PostprocessCompositorNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
//{{ robobeg : 2017-10-30
	//bNode *editorNode = this->getbNode();
	//bool is_active = (editorNode->flag & NODE_DO_OUTPUT_RECALC) ||
	//                 context.isRendering();
	//bool ignore_alpha = (editorNode->custom2 & CMP_NODE_OUTPUT_IGNORE_ALPHA) != 0;
    bool is_active = true;
    bool ignore_alpha = !use_alpha;
//}} robobeg : 2017-10-30

	PostprocessInput *imageSocket = this->getInputSocket(0);
	PostprocessInput *alphaSocket = this->getInputSocket(1);
	PostprocessInput *depthSocket = this->getInputSocket(2);

	CompositorOperation *compositorOperation = new CompositorOperation();
//{{ robobeg : 2017-10-30
	//compositorOperation->setSceneName(context.getScene()->id.name);
	//compositorOperation->setRenderData(context.getRenderData());
	compositorOperation->setViewName(context.getViewName());
//}} robobeg : 2017-10-30
//{{ robobeg : 2017-10-28
	//compositorOperation->setbNodeTree(context.getbNodeTree());
//}} robobeg : 2017-10-28
	/* alpha socket gives either 1 or a custom alpha value if "use alpha" is enabled */
	compositorOperation->setUseAlphaInput(ignore_alpha || alphaSocket->isLinked());
	compositorOperation->setActive(is_active);
	
	converter.addOperation(compositorOperation);
	converter.mapInputSocket(imageSocket, compositorOperation->getInputSocket(0));
	/* only use alpha link if "use alpha" is enabled */
	if (ignore_alpha)
		converter.addInputValue(compositorOperation->getInputSocket(1), 1.0f);
	else
		converter.mapInputSocket(alphaSocket, compositorOperation->getInputSocket(1));
	converter.mapInputSocket(depthSocket, compositorOperation->getInputSocket(2));
	
//{{ robobeg : 2017-10-27
	//converter.addPostprocessInputPreview(imageSocket);
//}} robobeg : 2017-10-27
}

CCL_NAMESPACE_END

