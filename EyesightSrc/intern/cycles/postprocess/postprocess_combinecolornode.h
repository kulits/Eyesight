

#ifndef _POSTPROCESS_CombineColorNode_h_
#define _POSTPROCESS_CombineColorNode_h_

#include "postprocess/postprocess_node.h"

CCL_NAMESPACE_BEGIN


class PostprocessCombineColorNode : public PostprocessNode
{
public:
    POSTPROCESS_NODE_BASE_CLASS(PostprocessCombineColorNode);

    PostprocessCombineColorNode(const NodeType *type);
	
protected:

	virtual NodeOperation *getColorConverter(const CompositorContext &context) const = 0;
};

class PostprocessCombineRGBANode : public PostprocessCombineColorNode {
public:
    POSTPROCESS_NODE_CLASS(PostprocessCombineRGBANode);
	
	NodeOperation *getColorConverter(const CompositorContext &context) const;

private:
    float   r;
    float   g;
    float   b;
    float   a;
};

class PostprocessCombineHSVANode : public PostprocessCombineColorNode {
public:
    POSTPROCESS_NODE_CLASS(PostprocessCombineHSVANode);
	
	NodeOperation *getColorConverter(const CompositorContext &context) const;

private:
    float   h;
    float   s;
    float   v;
    float   a;
};

class PostprocessCombineYCCANode : public PostprocessCombineColorNode {
public:
    POSTPROCESS_NODE_CLASS(PostprocessCombineYCCANode);
	
	NodeOperation *getColorConverter(const CompositorContext &context) const;

private:

    EYCCModeType        mode;

    float   y;
    float   cb;
    float   cr;
    float   a;
};

class PostprocessCombineYUVANode : public PostprocessCombineColorNode {
public:
    POSTPROCESS_NODE_CLASS(PostprocessCombineYUVANode);
	
	NodeOperation *getColorConverter(const CompositorContext &context) const;

private:
    float   y;
    float   u;
    float   v;
    float   a;
};

CCL_NAMESPACE_END
#endif
