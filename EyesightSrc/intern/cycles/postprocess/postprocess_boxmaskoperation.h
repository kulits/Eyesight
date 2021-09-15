

#ifndef _POSTPROCESS_BoxMaskOperation_h
#define _POSTPROCESS_BoxMaskOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class BoxMaskOperation : public NodeOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputMask;
	SocketReader *m_inputValue;
	
	float m_sine;
	float m_cosine;
	float m_aspectRatio;
	//int m_maskType;
	
	NodeMask m_data;
public:
	BoxMaskOperation();
	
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
	
	void setData(const NodeMask& data) { this->m_data = data; }

	//void setMaskType(int maskType) { this->m_maskType = maskType; }

};
CCL_NAMESPACE_END
#endif
