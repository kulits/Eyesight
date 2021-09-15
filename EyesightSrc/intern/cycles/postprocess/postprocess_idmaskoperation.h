

#ifndef _POSTPROCESS_IDMaskOperation_h
#define _POSTPROCESS_IDMaskOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN



class IDMaskOperation : public NodeOperation {
private:
	float m_objectIndex;
public:
	IDMaskOperation();

	void *initializeTileData(rcti *rect);
	void executePixel(float output[4], int x, int y, void *data);

	void setObjectIndex(float objectIndex) { this->m_objectIndex = objectIndex; }

};
CCL_NAMESPACE_END
#endif
