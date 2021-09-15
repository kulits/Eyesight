

#ifndef _POSTPROCESS_ConvolutionEdgeFilterOperation_h_
#define _POSTPROCESS_ConvolutionEdgeFilterOperation_h_

#include "postprocess/postprocess_convolutionfilteroperation.h"

CCL_NAMESPACE_BEGIN


class ConvolutionEdgeFilterOperation : public ConvolutionFilterOperation {
public:
	ConvolutionEdgeFilterOperation();
	void executePixel(float output[4], int x, int y, void *data);
};

CCL_NAMESPACE_END
#endif
