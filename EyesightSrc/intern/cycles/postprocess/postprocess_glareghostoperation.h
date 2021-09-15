

#ifndef _POSTPROCESS_GlareGhostOperation_h
#define _POSTPROCESS_GlareGhostOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_glarebaseoperation.h"

CCL_NAMESPACE_BEGIN


class GlareGhostOperation : public GlareBaseOperation {
public:
	GlareGhostOperation() : GlareBaseOperation() {}
protected:
    virtual void generateGlare(float *data, MemoryBuffer *inputTile, const NodeGlare& settings);
};
CCL_NAMESPACE_END
#endif
