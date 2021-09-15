
#ifndef _POSTPROCESS_AlphaOverPremultiplyOperation_h
#define _POSTPROCESS_AlphaOverPremultiplyOperation_h
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN
/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class AlphaOverPremultiplyOperation : public MixBaseOperation {
public:
	/**
	 * Default constructor
	 */
	AlphaOverPremultiplyOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

};

CCL_NAMESPACE_END

#endif
