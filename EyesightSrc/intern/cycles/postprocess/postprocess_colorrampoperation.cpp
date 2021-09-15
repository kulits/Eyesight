

#include "postprocess/postprocess_colorrampoperation.h"
#include "util/util_bli_math_color.h"

CCL_NAMESPACE_BEGIN


ColorRampOperation::ColorRampOperation() : NodeOperation()
{
	this->addInputSocket(COM_DT_VALUE);
	this->addOutputSocket(COM_DT_COLOR);

    this->m_inputFacProgram = NULL;
    this->m_interpolate = true;
}

void ColorRampOperation::initExecution()
{
    this->m_inputFacProgram = this->getInputSocketReader(0);
}


void ColorRampOperation::setRamp(const array<float4>& ramp, bool bInterpolate)
{
    this->m_ramp = ramp;
    this->m_interpolate = bInterpolate;
}

static float4 rgba_ramp_lookup(const float4 *ramp,
    float f,
    bool interpolate,
    int table_size)
{
    f = clamp(f, 0.0f, 1.0f) * (table_size - 1);

    /* clamp int as well in case of NaN */
    int i = clamp(float_to_int(f), 0, table_size - 1);
    float t = f - (float)i;

    float4 result = ramp[i];

    if (interpolate && t > 0.0f) {
        result = (1.0f - t) * result + t * ramp[i + 1];
    }

    return result;
}



void ColorRampOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float fac[4];

    this->m_inputFacProgram->readSampled(fac, x, y, sampler);

    if (fac[0] >= 1.f)
    {
        const float4& one = m_ramp.back();
        output[0] = one.x;
        output[1] = one.y;
        output[2] = one.z;
        output[3] = one.w;
    }
    else if (fac[0] <= 0.f)
    {
        const float4& zero = m_ramp.front();
        output[0] = zero.x;
        output[1] = zero.y;
        output[2] = zero.z;
        output[3] = zero.w;
    }
    else
    {
        float4 result = rgba_ramp_lookup(m_ramp.data(), fac[0], m_interpolate, m_ramp.size());
        output[0] = result.x;
        output[1] = result.y;
        output[2] = result.z;
        output[3] = result.w;
    }

}

void ColorRampOperation::deinitExecution()
{
    this->m_inputFacProgram = NULL;
}

CCL_NAMESPACE_END

