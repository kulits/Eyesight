

#ifndef __COM_FILTERNODE_H__
#define __COM_FILTERNODE_H__

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief FilterNode
 * @ingroup Node
 */
class PostprocessFilterNode : public PostprocessNode 
{
public:
    POSTPROCESS_NODE_CLASS(PostprocessFilterNode);

private:

    EFilterType     filter_type;

    float           fac;
    float4          image;

};

CCL_NAMESPACE_END
#endif  /* __COM_FILTERNODE_H__ */
