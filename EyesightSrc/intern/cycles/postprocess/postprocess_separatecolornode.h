

#ifndef _POSTPROCESS_SeparateColorNode_h_
#define _POSTPROCESS_SeparateColorNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


class PostprocessSeparateColorNode : public PostprocessNode 
{
public:
    POSTPROCESS_NODE_BASE_CLASS(PostprocessSeparateColorNode);

    PostprocessSeparateColorNode(const NodeType *type);
	
protected:

	virtual NodeOperation *getColorConverter(const CompositorContext &context) const = 0;

    float4      image;
};


class PostprocessSeparateRGBANode : public PostprocessSeparateColorNode
{
public:
    POSTPROCESS_NODE_CLASS(PostprocessSeparateRGBANode);
	
	NodeOperation *getColorConverter(const CompositorContext &context) const;
};

class PostprocessSeparateHSVANode : public PostprocessSeparateColorNode
{
public:
    POSTPROCESS_NODE_CLASS(PostprocessSeparateHSVANode);

    NodeOperation *getColorConverter(const CompositorContext &context) const;
};



class PostprocessSeparateYUVANode : public PostprocessSeparateColorNode
{
public:
    POSTPROCESS_NODE_CLASS(PostprocessSeparateYUVANode);

    NodeOperation *getColorConverter(const CompositorContext &context) const;
};

class PostprocessSeparateYCCANode : public PostprocessSeparateColorNode
{
public:
    POSTPROCESS_NODE_CLASS(PostprocessSeparateYCCANode);

    NodeOperation *getColorConverter(const CompositorContext &context) const;

private:

    EYCCModeType        mode;
};

CCL_NAMESPACE_END
#endif
