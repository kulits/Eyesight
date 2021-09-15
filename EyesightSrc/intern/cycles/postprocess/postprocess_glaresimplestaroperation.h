

#ifndef _POSTPROCESS_GlareSimpleStarOperation_h
#define _POSTPROCESS_GlareSimpleStarOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_glarebaseoperation.h"

CCL_NAMESPACE_BEGIN


class GlareSimpleStarOperation : public GlareBaseOperation {
public:
	GlareSimpleStarOperation() : GlareBaseOperation() {}
protected:
    virtual void generateGlare(float *data, MemoryBuffer *inputTile, const NodeGlare& settings);
};
CCL_NAMESPACE_END
#endif
