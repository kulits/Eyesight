

#ifndef _POSTPROCESS_WriteBufferOperation_h_
#define _POSTPROCESS_WriteBufferOperation_h_

#include "postprocess/postprocess_defines.h"
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_memoryproxy.h"
#include "postprocess/postprocess_socketreader.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief NodeOperation to write to a tile
 * @ingroup Operation
 */
class WriteBufferOperation : public NodeOperation {
	MemoryProxy *m_memoryProxy;
	bool m_single_value; /* single value stored in buffer */
	NodeOperation *m_input;
public:
	WriteBufferOperation(SocketDataCategory datatype);
	~WriteBufferOperation();
	MemoryProxy *getMemoryProxy() { return this->m_memoryProxy; }
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	const bool isWriteBufferOperation() const { return true; }
	bool isSingleValue() const { return m_single_value; }
	
	void executeRegion(rcti *rect, unsigned int tileNumber);
	void initExecution();
	void deinitExecution();
//#ifdef COM_OPENCL_ENABLED
//	void executeOpenCLRegion(PostprocessOpenCLDevice *device, rcti *rect, unsigned int chunkNumber, MemoryBuffer **memoryBuffers, MemoryBuffer *outputBuffer);
//#endif COM_OPENCL_ENABLED
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	void readResolutionFromInputSocket();
	inline NodeOperation *getInput() {
		return m_input;
	}

};
CCL_NAMESPACE_END
#endif
