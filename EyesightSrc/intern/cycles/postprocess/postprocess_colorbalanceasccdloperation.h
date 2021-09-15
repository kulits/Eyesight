
#ifndef _POSTPROCESS_ColorBalanceASCCDLOperation_h
#define _POSTPROCESS_ColorBalanceASCCDLOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN

/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class ColorBalanceASCCDLOperation : public NodeOperation {
protected:
	/**
	 * Prefetched reference to the inputProgram
	 */
	SocketReader *m_inputValueOperation;
	SocketReader *m_inputColorOperation;
	
	float3 m_offset;
	float3 m_power;
	float3 m_slope;

public:
	/**
	 * Default constructor
	 */
	ColorBalanceASCCDLOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();
	
    void setOffset(const float3& offset) { m_offset = offset;}
    void setPower(const float3& power) { m_power = power; }
    void setSlope(const float3& slope) { m_slope = slope; }
};
CCL_NAMESPACE_END
#endif
