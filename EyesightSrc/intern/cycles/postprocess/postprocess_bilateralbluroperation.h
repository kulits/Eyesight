
#ifndef __COM_BILATERALBLUROPERATION_H__
#define __COM_BILATERALBLUROPERATION_H__
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_qualitystephelper.h"

CCL_NAMESPACE_BEGIN

struct NodeBilateralBlurData
{
    float sigma_color, sigma_space;
    short iter;
};


class BilateralBlurOperation : public NodeOperation, public QualityStepHelper {
private:
	SocketReader *m_inputColorProgram;
	SocketReader *m_inputDeterminatorProgram;
	NodeBilateralBlurData m_data;
	float m_space;

public:
	BilateralBlurOperation();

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
	
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	
	void setData(const NodeBilateralBlurData& data) { this->m_data = data; }
};

CCL_NAMESPACE_END

#endif
