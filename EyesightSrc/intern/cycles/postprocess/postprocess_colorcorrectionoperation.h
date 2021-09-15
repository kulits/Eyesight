

#ifndef _POSTPROCESS_ColorCorrectionOperation_h
#define _POSTPROCESS_ColorCorrectionOperation_h
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_colorcorrectionnode.h"

CCL_NAMESPACE_BEGIN

struct NodeColorCorrection {
    ColorCorrectionData master;
    ColorCorrectionData shadows;
    ColorCorrectionData midtones;
    ColorCorrectionData highlights;
    float startmidtones;
    float endmidtones;
};


class ColorCorrectionOperation : public NodeOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputImage;
	SocketReader *m_inputMask;
	NodeColorCorrection m_data;
	
	bool m_redChannelEnabled;
	bool m_greenChannelEnabled;
	bool m_blueChannelEnabled;

public:
	ColorCorrectionOperation();
	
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
	
	void setData(const NodeColorCorrection& data) { this->m_data = data; }
	void setRedChannelEnabled(bool enabled) { this->m_redChannelEnabled = enabled; }
	void setGreenChannelEnabled(bool enabled) { this->m_greenChannelEnabled = enabled; }
	void setBlueChannelEnabled(bool enabled) { this->m_blueChannelEnabled = enabled; }
};
CCL_NAMESPACE_END
#endif
