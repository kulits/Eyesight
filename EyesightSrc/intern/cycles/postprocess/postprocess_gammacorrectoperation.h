
#ifndef _POSTPROCESS_GammaCorrectOperation_h
#define _POSTPROCESS_GammaCorrectOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN



class GammaCorrectOperation : public NodeOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputProgram;

public:
	GammaCorrectOperation();
	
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
};

class GammaUncorrectOperation : public NodeOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputProgram;

public:
	GammaUncorrectOperation();
	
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
};

CCL_NAMESPACE_END
#endif
