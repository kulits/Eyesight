

#ifndef _POSTPROCESS_DistanceRGBMatteOperation_h
#define _POSTPROCESS_DistanceRGBMatteOperation_h
#include "postprocess/postprocess_mixoperation.h"

CCL_NAMESPACE_BEGIN



/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class DistanceRGBMatteOperation : public NodeOperation {
protected:
	NodeChroma m_settings;
	SocketReader *m_inputImageProgram;
	SocketReader *m_inputKeyProgram;

	virtual float calculateDistance(float key[4], float image[4]);

public:
	/**
	 * Default constructor
	 */
	DistanceRGBMatteOperation();
	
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
