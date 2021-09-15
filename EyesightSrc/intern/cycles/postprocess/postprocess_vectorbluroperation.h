

#ifndef _POSTPROCESS_VectorBlurOperation_h
#define _POSTPROCESS_VectorBlurOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_qualitystephelper.h"

CCL_NAMESPACE_BEGIN


class MemoryBuffer;

class VectorBlurOperation : public NodeOperation, public QualityStepHelper {
private:
	/**
	 * @brief Cached reference to the inputProgram
	 */
	SocketReader *m_inputImageProgram;
	SocketReader *m_inputSpeedProgram;
	SocketReader *m_inputZProgram;
	
	/**
	 * @brief settings of the glare node.
	 */
	NodeBlurData m_settings;
	
//{{ robobeg : 2017-10-27
	//float *m_cachedInstance;
    MemoryBuffer* m_cachedInstance;
//}} robobeg : 2017-10-27

public:
	VectorBlurOperation();
	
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

	void setVectorBlurSettings(const NodeBlurData& settings) { this->m_settings = settings; }
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
protected:
	
	void generateVectorBlur(float *data, MemoryBuffer *inputImage, MemoryBuffer *inputSpeed, MemoryBuffer *inputZ);
	
	
};
CCL_NAMESPACE_END
#endif
