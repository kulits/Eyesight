
#ifndef _POSTPROCESS_AlphaOverMixedOperation_h_
#define _POSTPROCESS_AlphaOverMixedOperation_h_
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN
/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class AlphaOverMixedOperation : public MixBaseOperation {
private:
	float m_x;
public:
	/**
	 * Default constructor
	 */
	AlphaOverMixedOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	
	void setX(float x) { this->m_x = x; }
};

CCL_NAMESPACE_END

#endif
