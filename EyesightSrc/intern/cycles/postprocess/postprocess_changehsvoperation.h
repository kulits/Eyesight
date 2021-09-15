
#ifndef _POSTPROCESS_ChangeHSVOperation_h
#define _POSTPROCESS_ChangeHSVOperation_h
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN


/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class ChangeHSVOperation : public NodeOperation {
private:
	SocketReader *m_inputOperation;
	SocketReader *m_hueOperation;
	SocketReader *m_saturationOperation;
	SocketReader *m_valueOperation;

public:
	/**
	 * Default constructor
	 */
	ChangeHSVOperation();
	
	void initExecution();
	void deinitExecution();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

};
CCL_NAMESPACE_END
#endif
