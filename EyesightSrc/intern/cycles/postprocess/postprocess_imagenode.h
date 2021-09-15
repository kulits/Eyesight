

#include "postprocess/postprocess_defines.h"
#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"
//#include "DNA_image_types.h"
//extern "C" {
//#  include "RE_engine.h"
//}
#include <string>

CCL_NAMESPACE_BEGIN


/**
 * @brief ImageNode
 * @ingroup Node
 */
class PostprocessImageNode : public PostprocessNode {
public:
    POSTPROCESS_NODE_CLASS(PostprocessImageNode);

	//NodeOperation *doMultilayerCheck(NodeConverter &converter, RenderLayer *rl, Image *image, ImageUser *user,
	//                                 int framenumber, int outputsocketIndex, int passtype, int view, DataType datatype) const;

    ustring get_filename() const { return filename; }
    void    set_filename(ustring ustr) { filename = ustr; }

private:

    ustring filename;
    bool use_straight_alpha_output;

};

CCL_NAMESPACE_END