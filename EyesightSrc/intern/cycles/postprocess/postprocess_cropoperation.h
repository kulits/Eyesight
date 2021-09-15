

#ifndef _POSTPROCESS_CropOperation_h_
#define _POSTPROCESS_CropOperation_h_

#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN

struct NodeTwoXYs 
{
    short x1, x2, y1, y2;
    float fac_x1, fac_x2, fac_y1, fac_y2;

    NodeTwoXYs()
    {
        x1 = x2 = y1 = y2 = 0;
        fac_x1 = fac_x2 = fac_y1 = fac_y2 = 0.f;
    }
};


class CropBaseOperation : public NodeOperation {
protected:
	SocketReader *m_inputOperation;
	NodeTwoXYs m_settings;
	bool m_relative;
	int m_xmax;
	int m_xmin;
	int m_ymax;
	int m_ymin;
	
	void updateArea();
public:
	CropBaseOperation();
	void initExecution();
	void deinitExecution();
	void setCropSettings(const NodeTwoXYs& settings) { this->m_settings = settings; }
	void setRelative(bool rel) { this->m_relative = rel; }
};

class CropOperation : public CropBaseOperation {
private:
public:
	CropOperation();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};

class CropImageOperation : public CropBaseOperation {
private:
public:
	CropImageOperation();
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

};
CCL_NAMESPACE_END
#endif
