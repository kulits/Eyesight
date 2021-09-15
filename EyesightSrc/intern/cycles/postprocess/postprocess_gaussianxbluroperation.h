

#ifndef _POSTPROCESS_GaussianXBlurOperation_h
#define _POSTPROCESS_GaussianXBlurOperation_h
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_blurbaseoperation.h"

CCL_NAMESPACE_BEGIN


class GaussianXBlurOperation : public BlurBaseOperation {
private:
	float *m_gausstab;
#ifdef __SSE2__
	__m128 *m_gausstab_sse;
#endif
	int m_filtersize;
	void updateGauss();
public:
	GaussianXBlurOperation();

	/**
	 * @brief the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);

	//void executeOpenCL(PostprocessOpenCLDevice *device,
	//                   MemoryBuffer *outputMemoryBuffer, cl_mem clOutputBuffer,
	//                   MemoryBuffer **inputMemoryBuffers, list<cl_mem> *clMemToCleanUp,
	//                   list<cl_kernel> *clKernelsToCleanUp);

	/**
	 * @brief initialize the execution
	 */
	void initExecution();

	/**
	 * @brief Deinitialize the execution
	 */
	void deinitExecution();
	
	void *initializeTileData(rcti *rect);
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);

	//void checkOpenCL() {
	//	this->setOpenCL(m_data.sizex >= 128);
	//}
};

CCL_NAMESPACE_END

#endif
