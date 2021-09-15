

#ifndef _POSTPROCESS_SetValueOperation_h
#define _POSTPROCESS_SetValueOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN

/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class SetValueOperation : public NodeOperation {

private:
	float m_value;

public:
	/**
	 * Default constructor
	 */
	SetValueOperation();
	
	const float getValue() { return this->m_value; }
	void setValue(float value) { this->m_value = value; }
	
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	
	bool isSetOperation() const { return true; }
};
CCL_NAMESPACE_END
#endif
