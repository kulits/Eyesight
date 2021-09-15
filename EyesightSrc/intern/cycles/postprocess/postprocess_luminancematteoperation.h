

#ifndef _POSTPROCESS_LuminanceMatteOperation_h
#define _POSTPROCESS_LuminanceMatteOperation_h
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN


/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class LuminanceMatteOperation : public NodeOperation {
private:
	NodeChroma m_settings;
	SocketReader *m_inputImageProgram;
public:
	/**
	 * Default constructor
	 */
	LuminanceMatteOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	
	void initExecution();
	void deinitExecution();
	
	void setSettings(const NodeChroma& nodeChroma) { this->m_settings = nodeChroma; }
};
CCL_NAMESPACE_END
#endif
