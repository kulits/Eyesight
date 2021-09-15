

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_renderlayersprog.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief RenderLayersNode
 * @ingroup Node
 */
class PostprocessRenderLayersNode : public PostprocessNode 
{
public:

//{{ robobeg : 2017-10-30
	//RenderLayersNode(bNode *editorNode);

    POSTPROCESS_NODE_CLASS(PostprocessRenderLayersNode)
        //void convertToOperations(NodeConverter &converter, const CompositorContext &context) const;
//}} robobeg : 2017-10-30
	
private:
	void testSocketLink(NodeConverter &converter,
	                    const CompositorContext &context,
	                    PostprocessOutput *output,
	                    RenderLayersProg *operation,
                     // //Scene *scene,
	                    int layerId
	                    //, bool is_preview
                        ) const;
};

CCL_NAMESPACE_END