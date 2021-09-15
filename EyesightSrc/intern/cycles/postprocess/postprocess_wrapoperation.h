

#ifndef _POSTPROCESS_WrapOperation_h_
#define _POSTPROCESS_WrapOperation_h_

#include "postprocess/postprocess_readbufferoperation.h"

CCL_NAMESPACE_BEGIN


class WrapOperation : public ReadBufferOperation {
private:
	int m_wrappingType;
public:
    WrapOperation(SocketDataCategory datetype);
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

	void setWrapping(int wrapping_type);
	float getWrappedOriginalXPos(float x);
	float getWrappedOriginalYPos(float y);

	void setFactorXY(float factorX, float factorY);
};

CCL_NAMESPACE_END
#endif
