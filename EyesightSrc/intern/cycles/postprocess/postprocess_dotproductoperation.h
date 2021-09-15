

#ifndef _POSTPROCESS_DotproductOperation_h_
#define _POSTPROCESS_DotproductOperation_h_

#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class DotproductOperation : public NodeOperation {
private:
	SocketReader *m_input1Operation;
	SocketReader *m_input2Operation;
public:
	DotproductOperation();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	
	void initExecution();
	void deinitExecution();

};

CCL_NAMESPACE_END
#endif
