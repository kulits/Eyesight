

#include "postprocess/postprocess_pixelateoperation.h"

CCL_NAMESPACE_BEGIN


PixelateOperation::PixelateOperation(SocketDataCategory datatype) : NodeOperation()
{
	this->addInputSocket(datatype);
	this->addOutputSocket(datatype);
	this->setResolutionInputSocketIndex(0);
	this->m_inputOperation = NULL;
}

void PixelateOperation::initExecution()
{
	this->m_inputOperation = this->getInputSocketReader(0);
}

void PixelateOperation::deinitExecution()
{
	this->m_inputOperation = NULL;
}

void PixelateOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float nx = round(x);
	float ny = round(y);
	this->m_inputOperation->readSampled(output, nx, ny, sampler);
}


CCL_NAMESPACE_END

