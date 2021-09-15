

#include "postprocess/postprocess_colorcurveoperation.h"

//#ifdef __cplusplus
//extern "C" {
//#endif
//#  include "BKE_colortools.h"
//#ifdef __cplusplus
//}
////#include "MEM_guardedalloc.h"
//#endif

#include "util/util_types.h"
#include "util/util_math.h"

CCL_NAMESPACE_BEGIN


static inline float4 _rgb_ramp_lookup(const float4* data,
float f,
bool interpolate,
bool extrapolate,
int table_size)
{
    if ((f < 0.0f || f > 1.0f) && extrapolate) {
        float4 t0, dy;
        if (f < 0.0f) {
            t0 = data[0];
            dy = t0 - data[1];
            f = -f;
        }
        else {
            t0 = data[table_size - 1];
            dy = t0 - data[table_size - 2];
            f = f - 1.0f;
        }
        return t0 + dy * f * (table_size - 1);
    }

    f = saturate(f)*(table_size - 1);

    /* clamp int as well in case of NaN */
    int i = clamp(float_to_int(f), 0, table_size - 1);
    float t = f - (float)i;

    float4 a = data[i];

    if (interpolate && t > 0.0f)
        a = (1.0f - t)*a + t*data[i + 1];

    return a;
}






static void _evaluate_curve3(
    const array<float4>& curves, float fac, float output[3], const float image[3], const float black[3], const float iwb[3])
{
    uint table_size = curves.size();
    float relpos[3];

    relpos[0] = (image[0] - black[0]) * iwb[0];
    relpos[1] = (image[1] - black[1]) * iwb[1];
    relpos[2] = (image[2] - black[2]) * iwb[2];

    float r = _rgb_ramp_lookup(curves.data(), relpos[0], true, true, table_size).x;
    float g = _rgb_ramp_lookup(curves.data(), relpos[1], true, true, table_size).y;
    float b = _rgb_ramp_lookup(curves.data(), relpos[2], true, true, table_size).z;

    output[0] = (1.0f - fac) * image[0] + fac * r;
    output[1] = (1.0f - fac) * image[1] + fac * r;
    output[2] = (1.0f - fac) * image[2] + fac * r;
}


ColorCurveOperation::ColorCurveOperation() : CurveBaseOperation()
{
	this->addInputSocket(COM_DT_VALUE);
	this->addInputSocket(COM_DT_COLOR);
	this->addInputSocket(COM_DT_COLOR);
	this->addInputSocket(COM_DT_COLOR);
	this->addOutputSocket(COM_DT_COLOR);

	this->m_inputFacProgram = NULL;
	this->m_inputImageProgram = NULL;
	this->m_inputBlackProgram = NULL;
	this->m_inputWhiteProgram = NULL;

	this->setResolutionInputSocketIndex(1);
}

void ColorCurveOperation::initExecution()
{
	CurveBaseOperation::initExecution();
	this->m_inputFacProgram = this->getInputSocketReader(0);
	this->m_inputImageProgram = this->getInputSocketReader(1);
	this->m_inputBlackProgram = this->getInputSocketReader(2);
	this->m_inputWhiteProgram = this->getInputSocketReader(3);

	//curvemapping_premultiply(this->m_curveMapping, 0);

}

void ColorCurveOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	//CurveMapping *cumap = this->m_curveMapping;
	
	float fac[4];
	float image[4];

	/* local versions of cumap->black, cumap->white, cumap->bwmul */
	float black[4];
	float white[4];
	//float bwmul[3];
    float ibw[3];

	this->m_inputBlackProgram->readSampled(black, x, y, sampler);
	this->m_inputWhiteProgram->readSampled(white, x, y, sampler);

	/* get our own local bwmul value,
	 * since we can't be threadsafe and use cumap->bwmul & friends */
    //_curvemapping_set_black_white_ex(black, white, bwmul);

	this->m_inputFacProgram->readSampled(fac, x, y, sampler);
	this->m_inputImageProgram->readSampled(image, x, y, sampler);


    ibw[0] = 1.f / (white[0] - black[0]);
    ibw[1] = 1.f / (white[1] - black[1]);
    ibw[2] = 1.f / (white[2] - black[2]);

	if (*fac >= 1.0f) 
    {
		//curvemapping_evaluate_premulRGBF_ex(cumap, output, image,
		//                                    black, bwmul);
        _evaluate_curve3(m_curveMapping, fac[0], output, image, black, ibw);
	}
	else if (*fac <= 0.0f)
    {
		copy_v3_v3(output, image);
	}
	else
    {
		//float col[4];
		//curvemapping_evaluate_premulRGBF_ex(cumap, col, image,
		//                                    black, bwmul);
		//interp_v3_v3v3(output, image, col, *fac);
        _evaluate_curve3(m_curveMapping, fac[0], output, image, black, ibw);
	}
	output[3] = image[3];
}

void ColorCurveOperation::deinitExecution()
{
	CurveBaseOperation::deinitExecution();
	this->m_inputFacProgram = NULL;
	this->m_inputImageProgram = NULL;
	this->m_inputBlackProgram = NULL;
	this->m_inputWhiteProgram = NULL;
}


// Constant level curve mapping

ConstantLevelColorCurveOperation::ConstantLevelColorCurveOperation() : CurveBaseOperation()
{
	this->addInputSocket(COM_DT_VALUE);
	this->addInputSocket(COM_DT_COLOR);
	this->addOutputSocket(COM_DT_COLOR);

	this->m_inputFacProgram = NULL;
	this->m_inputImageProgram = NULL;

	this->setResolutionInputSocketIndex(1);

    m_black[0] = m_black[1] = m_black[2] = 0.f;
    m_white[0] = m_white[1] = m_white[2] = 1.f;
    m_ibw[0] = m_ibw[1] = m_ibw[2] = 1.f;
}
void ConstantLevelColorCurveOperation::initExecution()
{
	CurveBaseOperation::initExecution();
	this->m_inputFacProgram = this->getInputSocketReader(0);
	this->m_inputImageProgram = this->getInputSocketReader(1);

	//curvemapping_premultiply(this->m_curveMapping, 0);

	//curvemapping_set_black_white(this->m_curveMapping, this->m_black, this->m_white);

    m_ibw[0] = 1.f / (m_white[0] - m_black[0]);
    m_ibw[1] = 1.f / (m_white[1] - m_black[1]);
    m_ibw[2] = 1.f / (m_white[2] - m_black[2]);

}

void ConstantLevelColorCurveOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float fac[4];
	float image[4];

	this->m_inputFacProgram->readSampled(fac, x, y, sampler);
	this->m_inputImageProgram->readSampled(image, x, y, sampler);

	if (*fac >= 1.0f) 
    {
		//curvemapping_evaluate_premulRGBF(this->m_curveMapping, output, image);
        _evaluate_curve3(m_curveMapping, fac[0], output, image, m_black, m_ibw);
	}
	else if (*fac <= 0.0f) {
		copy_v3_v3(output, image);
	}
	else {
		//float col[4];
		//curvemapping_evaluate_premulRGBF(this->m_curveMapping, col, image);
        _evaluate_curve3(m_curveMapping, fac[0], output, image, m_black, m_ibw);
		//interp_v3_v3v3(output, image, col, *fac);
	}
	output[3] = image[3];
}

void ConstantLevelColorCurveOperation::deinitExecution()
{
	CurveBaseOperation::deinitExecution();
	this->m_inputFacProgram = NULL;
	this->m_inputImageProgram = NULL;
}

CCL_NAMESPACE_END

