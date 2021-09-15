

#ifndef _POSTPROCESS_SocketReader_h
#define _POSTPROCESS_SocketReader_h
//#include "BLI_rect.h"
#include "util/util_bli_rect.h"
#include "postprocess/postprocess_defines.h"

//#ifdef WITH_CXX_GUARDEDALLOC
//#include "MEM_guardedalloc.h"
//#endif

CCL_NAMESPACE_BEGIN



class MemoryBuffer;
/**
 * @brief Helper class for reading socket data.
 * Only use this class for dispatching (un-ary and n-ary) executions.
 * @ingroup Execution
 */
class SocketReader {
private:
protected:
	/**
	 * @brief Holds the width of the output of this operation.
	 */
	unsigned int m_width;

	/**
	 * @brief Holds the height of the output of this operation.
	 */
	unsigned int m_height;


	/**
	 * @brief calculate a single pixel
	 * @note this method is called for non-complex
	 * @param result is a float[4] array to store the result
	 * @param x the x-coordinate of the pixel to calculate in image space
	 * @param y the y-coordinate of the pixel to calculate in image space
	 * @param inputBuffers chunks that can be read by their ReadBufferOperation.
	 */
	virtual void executePixelSampled(float /*output*/[4],
	                                 float /*x*/,
	                                 float /*y*/,
	                                 PixelSampler /*sampler*/) { }

	/**
	 * @brief calculate a single pixel
	 * @note this method is called for complex
	 * @param result is a float[4] array to store the result
	 * @param x the x-coordinate of the pixel to calculate in image space
	 * @param y the y-coordinate of the pixel to calculate in image space
	 * @param inputBuffers chunks that can be read by their ReadBufferOperation.
	 * @param chunkData chunk specific data a during execution time.
	 */
	virtual void executePixel(float output[4], int x, int y, void * /*chunkData*/) {
		executePixelSampled(output, x, y, COM_PS_NEAREST);
	}

	/**
	 * @brief calculate a single pixel using an EWA filter
	 * @note this method is called for complex
	 * @param result is a float[4] array to store the result
	 * @param x the x-coordinate of the pixel to calculate in image space
	 * @param y the y-coordinate of the pixel to calculate in image space
	 * @param dx
	 * @param dy
	 * @param inputBuffers chunks that can be read by their ReadBufferOperation.
	 */
	virtual void executePixelFiltered(float /*output*/[4],
	                                  float /*x*/, float /*y*/,
	                                  float /*dx*/[2], float /*dy*/[2]) {}

public:
	inline void readSampled(float result[4], float x, float y, PixelSampler sampler) {
		executePixelSampled(result, x, y, sampler);
	}
	inline void read(float result[4], int x, int y, void *chunkData) {
		executePixel(result, x, y, chunkData);
	}
	inline void readFiltered(float result[4], float x, float y, float dx[2], float dy[2]) {
		executePixelFiltered(result, x, y, dx, dy);
	}

	virtual void *initializeTileData(rcti * /*rect*/) { return 0; }
	virtual void deinitializeTileData(rcti * /*rect*/, void * /*data*/) {}

	virtual ~SocketReader() {}

	virtual MemoryBuffer *getInputMemoryBuffer(MemoryBuffer ** /*memoryBuffers*/) { return 0; }

	inline const unsigned int getWidth() const { return this->m_width; }
	inline const unsigned int getHeight() const { return this->m_height; }

//#ifdef WITH_CXX_GUARDEDALLOC
//	MEM_CXX_CLASS_ALLOC_FUNCS("COM:SocketReader")
//#endif
};

CCL_NAMESPACE_END
#endif /* _COM_SocketReader_h */
