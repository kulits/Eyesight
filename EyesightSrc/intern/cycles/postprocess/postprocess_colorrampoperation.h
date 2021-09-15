

#ifndef _POSTPROCESS_ColorRampOperation_h
#define _POSTPROCESS_ColorRampOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN

class ColorRampOperation : public NodeOperation {
private:

    array<float4> m_ramp;
    bool          m_interpolate;

	/**
	 * Cached reference to the inputProgram
	 */
    SocketReader *m_inputFacProgram;
    
public:
	ColorRampOperation();
	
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

    void setRamp(const array<float4>& ramp, bool bInterpolate);

};
CCL_NAMESPACE_END
#endif
