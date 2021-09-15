
#ifndef _POSTPROCESS_ColorBalanceLGGOperation_h
#define _POSTPROCESS_ColorBalanceLGGOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class ColorBalanceLGGOperation : public NodeOperation {
protected:
	/**
	 * Prefetched reference to the inputProgram
	 */
	SocketReader *m_inputValueOperation;
	SocketReader *m_inputColorOperation;
	
	float3 m_gain;
	float3 m_lift;
	float3 m_gamma_inv;

public:
	/**
	 * Default constructor
	 */
	ColorBalanceLGGOperation();
	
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
	
	void setGain(const float3& gain) { m_gain = gain; }
	void setLift(const float3& lift) { m_lift = lift; }
	void setGammaInv(const float3& gamma_inv) { m_gamma_inv = gamma_inv; }
};
CCL_NAMESPACE_END
#endif
