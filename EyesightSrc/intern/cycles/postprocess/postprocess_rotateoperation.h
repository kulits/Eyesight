
#ifndef _POSTPROCESS_RotateOperation_h_
#define _POSTPROCESS_RotateOperation_h_

#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class RotateOperation : public NodeOperation {
private:
	SocketReader *m_imageSocket;
	SocketReader *m_degreeSocket;
	float m_centerX;
	float m_centerY;
	float m_cosine;
	float m_sine;
	bool m_doDegree2RadConversion;
	bool m_isDegreeSet;
public:
	RotateOperation();
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	void initExecution();
	void deinitExecution();
	void setDoDegree2RadConversion(bool abool) { this->m_doDegree2RadConversion = abool; }
	
	void ensureDegree();
};

CCL_NAMESPACE_END
#endif
