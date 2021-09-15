

#include "postprocess/postprocess_mapvalueoperation.h"

CCL_NAMESPACE_BEGIN


MapValueOperation::MapValueOperation() : NodeOperation()
{
	this->addInputSocket(COM_DT_VALUE);
	this->addOutputSocket(COM_DT_VALUE);
	this->m_inputOperation = NULL;
}

void MapValueOperation::initExecution()
{
	this->m_inputOperation = this->getInputSocketReader(0);
}

void MapValueOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float src[4];
	this->m_inputOperation->readSampled(src, x, y, sampler);
	//TexMapping *texmap = this->m_settings;
	//float value = (src[0] + texmap->loc[0]) * texmap->size[0];
    float value = (src[0] + offset) * size;
	if (use_min)
		if (value < min)
			value = min;
    if (use_max)
        if (value > max)
            value = max;
	
	output[0] = value;
}

void MapValueOperation::deinitExecution()
{
	this->m_inputOperation = NULL;
}

CCL_NAMESPACE_END

