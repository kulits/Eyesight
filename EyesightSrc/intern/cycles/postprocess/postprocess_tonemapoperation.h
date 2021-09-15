
#ifndef _POSTPROCESS_TonemapOperation_h
#define _POSTPROCESS_TonemapOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief temporarily storage during execution of Tonemap
 * @ingroup operation
 */

 /* qdn: tonemap node */
struct NodeTonemap
{
    float key, offset, gamma;
    float f, m, a, c;
    int type;
};

typedef struct AvgLogLum {
	float al;
	float auto_key;
	float lav;
	float cav[4];
	float igm;
} AvgLogLum;

/**
 * @brief base class of tonemap, implementing the simple tonemap
 * @ingroup operation
 */
class TonemapOperation : public NodeOperation {
protected:
	/**
	 * @brief Cached reference to the reader
	 */
	SocketReader *m_imageReader;
	
	/**
	 * @brief settings of the Tonemap
	 */
	NodeTonemap  m_data;
	
	/**
	 * @brief temporarily cache of the execution storage
	 */
	AvgLogLum *m_cachedInstance;

public:
	TonemapOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	void *initializeTileData(rcti *rect);
	void deinitializeTileData(rcti *rect, void *data);
	
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();
	
	void setData(const NodeTonemap& data) { this->m_data = data; }
	
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
};

/**
 * @brief class of tonemap, implementing the photoreceptor tonemap
 * most parts have already been done in TonemapOperation
 * @ingroup operation
 */

class PhotoreceptorTonemapOperation : public TonemapOperation {
public:
	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);
};

CCL_NAMESPACE_END
#endif
