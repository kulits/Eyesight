

#ifndef __COM_DIRECTIONALBLUROPERATION_H__
#define __COM_DIRECTIONALBLUROPERATION_H__
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_qualitystephelper.h"

CCL_NAMESPACE_BEGIN


struct NodeDBlurData
{
    float center_x, center_y, distance, angle, spin, zoom;
    short iter;
    char wrap;

    NodeDBlurData()
    {
        memset(this, 0, sizeof(NodeDBlurData));
    }
};


class DirectionalBlurOperation : public NodeOperation, public QualityStepHelper {
private:
	SocketReader *m_inputProgram;
	NodeDBlurData m_data;

	float m_center_x_pix, m_center_y_pix;
	float m_tx, m_ty;
	float m_sc, m_rot;

public:
	DirectionalBlurOperation();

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
	
	void setData(const NodeDBlurData& data) { this->m_data = data; }

	//void executeOpenCL(PostprocessOpenCLDevice *device,
	//                   MemoryBuffer *outputMemoryBuffer, cl_mem clOutputBuffer,
	//                   MemoryBuffer **inputMemoryBuffers, list<cl_mem> *clMemToCleanUp,
	//                   list<cl_kernel> *clKernelsToCleanUp);
	
};
CCL_NAMESPACE_END
#endif
