

#ifndef _POSTPROCESS_SetColorOperation_h
#define _POSTPROCESS_SetColorOperation_h
#include "postprocess/postprocess_nodeoperation.h"


CCL_NAMESPACE_BEGIN


/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class SetColorOperation : public NodeOperation {
private:
	float m_color[4];

public:
	/**
	 * Default constructor
	 */
	SetColorOperation();

	const float getChannel1() { return this->m_color[0]; }
	void setChannel1(float value) { this->m_color[0] = value; }
	const float getChannel2() { return this->m_color[1]; }
	void setChannel2(float value) { this->m_color[1] = value; }
	const float getChannel3() { return this->m_color[2]; }
	void setChannel3(float value) { this->m_color[2] = value; }
	const float getChannel4() { return this->m_color[3]; }
	void setChannel4(const float value) { this->m_color[3] = value; }
	void setChannels(const float value[4])
	{
		copy_v4_v4(this->m_color, value);
	}

	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	bool isSetOperation() const { return true; }

};
CCL_NAMESPACE_END
#endif
