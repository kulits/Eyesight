
#ifndef _POSTPROCESS_GlareFogGlowOperation_h
#define _POSTPROCESS_GlareFogGlowOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_glarebaseoperation.h"

CCL_NAMESPACE_BEGIN


class GlareFogGlowOperation : public GlareBaseOperation {
public:
	GlareFogGlowOperation() : GlareBaseOperation() {}
protected:
    virtual void generateGlare(float *data, MemoryBuffer *inputTile, const NodeGlare& settings);
};
CCL_NAMESPACE_END
#endif
