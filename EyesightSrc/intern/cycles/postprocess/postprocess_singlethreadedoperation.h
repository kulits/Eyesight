

#ifndef _POSTPROCESS_SingleThreadedOperation_h
#define _POSTPROCESS_SingleThreadedOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class SingleThreadedOperation : public NodeOperation {
private:
	MemoryBuffer *m_cachedInstance;
	
protected:
	inline bool isCached() {
		return this->m_cachedInstance != NULL;
	}

public:
	SingleThreadedOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();

	void *initializeTileData(rcti *rect);

	virtual MemoryBuffer *createMemoryBuffer(rcti *rect) = 0;
	
	int isSingleThreaded() { return true; }
};
CCL_NAMESPACE_END
#endif
