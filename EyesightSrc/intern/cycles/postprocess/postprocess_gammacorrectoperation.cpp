

#include "postprocess/postprocess_gammacorrectoperation.h"
//#include "BLI_math.h"

CCL_NAMESPACE_BEGIN


GammaCorrectOperation::GammaCorrectOperation() : NodeOperation()
{
	this->addInputSocket(COM_DT_COLOR);
	this->addOutputSocket(COM_DT_COLOR);
	this->m_inputProgram = NULL;
}
void GammaCorrectOperation::initExecution()
{
	this->m_inputProgram = this->getInputSocketReader(0);
}

void GammaCorrectOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float inputColor[4];
	this->m_inputProgram->readSampled(inputColor, x, y, sampler);
	if (inputColor[3] > 0.0f) {
		inputColor[0] /= inputColor[3];
		inputColor[1] /= inputColor[3];
		inputColor[2] /= inputColor[3];
	}

	/* check for negative to avoid nan's */
	output[0] = inputColor[0] > 0.0f ? inputColor[0] * inputColor[0] : 0.0f;
	output[1] = inputColor[1] > 0.0f ? inputColor[1] * inputColor[1] : 0.0f;
	output[2] = inputColor[2] > 0.0f ? inputColor[2] * inputColor[2] : 0.0f;
	output[3] = inputColor[3];

	if (inputColor[3] > 0.0f) {
		output[0] *= inputColor[3];
		output[1] *= inputColor[3];
		output[2] *= inputColor[3];
	}
}

void GammaCorrectOperation::deinitExecution()
{
	this->m_inputProgram = NULL;
}

GammaUncorrectOperation::GammaUncorrectOperation() : NodeOperation()
{
	this->addInputSocket(COM_DT_COLOR);
	this->addOutputSocket(COM_DT_COLOR);
	this->m_inputProgram = NULL;
}
void GammaUncorrectOperation::initExecution()
{
	this->m_inputProgram = this->getInputSocketReader(0);
}

void GammaUncorrectOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float inputColor[4];
	this->m_inputProgram->readSampled(inputColor, x, y, sampler);

	if (inputColor[3] > 0.0f) {
		inputColor[0] /= inputColor[3];
		inputColor[1] /= inputColor[3];
		inputColor[2] /= inputColor[3];
	}

	output[0] = inputColor[0] > 0.0f ? sqrtf(inputColor[0]) : 0.0f;
	output[1] = inputColor[1] > 0.0f ? sqrtf(inputColor[1]) : 0.0f;
	output[2] = inputColor[2] > 0.0f ? sqrtf(inputColor[2]) : 0.0f;
	output[3] = inputColor[3];

	if (inputColor[3] > 0.0f) {
		output[0] *= inputColor[3];
		output[1] *= inputColor[3];
		output[2] *= inputColor[3];
	}
}

void GammaUncorrectOperation::deinitExecution()
{
	this->m_inputProgram = NULL;
}

CCL_NAMESPACE_END

