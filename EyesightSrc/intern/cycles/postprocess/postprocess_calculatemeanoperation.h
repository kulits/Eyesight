
#ifndef _POSTPROCESS_CalculateMeanOperation_h
#define _POSTPROCESS_CalculateMeanOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief base class of CalculateMean, implementing the simple CalculateMean
 * @ingroup operation
 */
class CalculateMeanOperation : public NodeOperation {
protected:
	/**
	 * @brief Cached reference to the reader
	 */
	SocketReader *m_imageReader;
	
	bool m_iscalculated;
	float m_result;
	int m_setting;

public:
	CalculateMeanOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	void *initializeTileData(rcti *rect);
	
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();
	
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void setSetting(int setting) { this->m_setting = setting; }
	
protected:
	void calculateMean(MemoryBuffer *tile);
};
CCL_NAMESPACE_END
#endif
