

#ifndef _POSTPROCESS_ScaleOperation_h_
#define _POSTPROCESS_ScaleOperation_h_

#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class BaseScaleOperation : public NodeOperation {
public:
	void setSampler(PixelSampler sampler) { this->m_sampler = (int) sampler; }
    void setVariableSize(bool variable_size) { m_variable_size = variable_size; };

protected:
	BaseScaleOperation();

	PixelSampler getEffectiveSampler(PixelSampler sampler) { return (m_sampler == -1) ? sampler : (PixelSampler) m_sampler;  }

	int m_sampler;
    bool m_variable_size;
};

class ScaleOperation : public BaseScaleOperation {
private:
	SocketReader *m_inputOperation;
	SocketReader *m_inputXOperation;
	SocketReader *m_inputYOperation;
	float m_centerX;
	float m_centerY;
public:
	ScaleOperation();
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

	void initExecution();
	void deinitExecution();
};

class ScaleAbsoluteOperation : public BaseScaleOperation {
	SocketReader *m_inputOperation;
	SocketReader *m_inputXOperation;
	SocketReader *m_inputYOperation;
	float m_centerX;
	float m_centerY;

public:
	ScaleAbsoluteOperation();
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

	void initExecution();
	void deinitExecution();
};

class ScaleFixedSizeOperation : public BaseScaleOperation {
	SocketReader *m_inputOperation;
	int m_newWidth;
	int m_newHeight;
	float m_relX;
	float m_relY;

	/* center is only used for aspect correction */
	float m_offsetX;
	float m_offsetY;
	bool m_is_aspect;
	bool m_is_crop;
	/* set from other properties on initialization,
	 * check if we need to apply offset */
	bool m_is_offset;
public:
	ScaleFixedSizeOperation();
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);

	void initExecution();
	void deinitExecution();
	void setNewWidth(int width) { this->m_newWidth = width; }
	void setNewHeight(int height) { this->m_newHeight = height; }
	void setIsAspect(bool is_aspect) { this->m_is_aspect = is_aspect; }
	void setIsCrop(bool is_crop) { this->m_is_crop = is_crop; }
	void setOffset(float x, float y) { this->m_offsetX = x; this->m_offsetY = y; }
};

CCL_NAMESPACE_END
#endif
