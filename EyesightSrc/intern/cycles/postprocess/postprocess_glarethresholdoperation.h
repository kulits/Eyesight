

#ifndef _POSTPROCESS_GlareScaleOperation_h
#define _POSTPROCESS_GlareScaleOperation_h
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_glarebaseoperation.h"

CCL_NAMESPACE_BEGIN


class GlareThresholdOperation : public NodeOperation 
{
private:
	/**
	 * @brief Cached reference to the inputProgram
	 */
	SocketReader *m_inputProgram;

	/**
	 * @brief settings of the glare node.
	 */
	NodeGlare   m_settings;

public:
	GlareThresholdOperation();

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

	void setGlareSettings(const NodeGlare& settings) 
    {
		this->m_settings = settings;
	}
	
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
};
CCL_NAMESPACE_END
#endif
