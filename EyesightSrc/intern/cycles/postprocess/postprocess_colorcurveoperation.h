

#ifndef _POSTPROCESS_ColorCurveOperation_h
#define _POSTPROCESS_ColorCurveOperation_h
#include "postprocess/postprocess_nodeoperation.h"
#include "util/util_bli_color_types.h"
#include "postprocess/postprocess_curvebaseoperation.h"

CCL_NAMESPACE_BEGIN

class ColorCurveOperation : public CurveBaseOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputFacProgram;
	SocketReader *m_inputImageProgram;
	SocketReader *m_inputBlackProgram;
	SocketReader *m_inputWhiteProgram;
public:
	ColorCurveOperation();
	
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
};

class ConstantLevelColorCurveOperation : public CurveBaseOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputFacProgram;
	SocketReader *m_inputImageProgram;
	float m_black[3];
	float m_white[3];
    float m_ibw[3];
	
public:
	ConstantLevelColorCurveOperation();
	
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
	
	void setBlackLevel(float black[3]) { copy_v3_v3(this->m_black, black); }
	void setWhiteLevel(float white[3]) { copy_v3_v3(this->m_white, white); }
};

CCL_NAMESPACE_END
#endif
