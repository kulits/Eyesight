

#include "postprocess/postprocess_blurbaseoperation.h"
#include "util/util_aligned_malloc.h"

//#include "BLI_math.h"
#include "util/util_bli_math_base.h"
//#include "MEM_guardedalloc.h"
#include "util/util_guarded_allocator.h"

//extern "C" {
//#  include "RE_pipeline.h"
//}
CCL_NAMESPACE_BEGIN


BlurBaseOperation::BlurBaseOperation(SocketDataCategory data_type) : NodeOperation()
{
	/* data_type is almost always COM_DT_COLOR except for alpha-blur */
	this->addInputSocket(data_type);
	this->addInputSocket(COM_DT_VALUE);
	this->addOutputSocket(data_type);
	this->setComplex(true);
	this->m_inputProgram = NULL;
	//memset(&m_data, 0, sizeof(NodeBlurData));
	this->m_size = 1.0f;
	this->m_sizeavailable = false;
	this->m_extend_bounds = false;
}
void BlurBaseOperation::initExecution()
{
	this->m_inputProgram = this->getInputSocketReader(0);
	this->m_inputSize = this->getInputSocketReader(1);
	this->m_data.image_in_width = this->getWidth();
	this->m_data.image_in_height = this->getHeight();
	if (this->m_data.relative)
    {
		switch (this->m_data.aspect) 
        {
			case CMP_NODE_BLUR_ASPECT_NONE:
				this->m_data.sizex = (int)(this->m_data.percentx * 0.01f * this->m_data.image_in_width);
				this->m_data.sizey = (int)(this->m_data.percenty * 0.01f * this->m_data.image_in_height);
				break;
			case CMP_NODE_BLUR_ASPECT_Y:
				this->m_data.sizex = (int)(this->m_data.percentx * 0.01f * this->m_data.image_in_width);
				this->m_data.sizey = (int)(this->m_data.percenty * 0.01f * this->m_data.image_in_width);
				break;
			case CMP_NODE_BLUR_ASPECT_X:
				this->m_data.sizex = (int)(this->m_data.percentx * 0.01f * this->m_data.image_in_height);
				this->m_data.sizey = (int)(this->m_data.percenty * 0.01f * this->m_data.image_in_height);
				break;
		}
	}

	QualityStepHelper::initExecution(COM_QH_MULTIPLY);

}

/* ****************** MASKS and LUTS **************** */

static float filt_quadratic(float x)
{
    if (x <  0.0f) x = -x;
    if (x < 0.5f) return 0.75f - (x * x);
    if (x < 1.5f) return 0.50f * (x - 1.5f) * (x - 1.5f);
    return 0.0f;
}


static float filt_cubic(float x)
{
    float x2 = x * x;

    if (x <  0.0f) x = -x;

    if (x < 1.0f) return 0.5f * x * x2 - x2 + 2.0f / 3.0f;
    if (x < 2.0f) return (2.0f - x) * (2.0f - x) * (2.0f - x) / 6.0f;
    return 0.0f;
}


static float filt_catrom(float x)
{
    float x2 = x * x;

    if (x <  0.0f) x = -x;
    if (x < 1.0f) return  1.5f * x2 * x - 2.5f * x2 + 1.0f;
    if (x < 2.0f) return -0.5f * x2 * x + 2.5f * x2 - 4.0f * x + 2.0f;
    return 0.0f;
}

static float filt_mitchell(float x) /* Mitchell & Netravali's two-param cubic */
{
    float b = 1.0f / 3.0f, c = 1.0f / 3.0f;
    float p0 = (6.0f - 2.0f * b) / 6.0f;
    float p2 = (-18.0f + 12.0f * b + 6.0f * c) / 6.0f;
    float p3 = (12.0f - 9.0f * b - 6.0f * c) / 6.0f;
    float q0 = (8.0f * b + 24.0f * c) / 6.0f;
    float q1 = (-12.0f * b - 48.0f * c) / 6.0f;
    float q2 = (6.0f * b + 30.0f * c) / 6.0f;
    float q3 = (-b - 6.0f * c) / 6.0f;

    if (x < -2.0f) return 0.0f;
    if (x < -1.0f) return (q0 - x * (q1 - x * (q2 - x * q3)));
    if (x < 0.0f) return (p0 + x * x * (p2 - x * p3));
    if (x < 1.0f) return (p0 + x * x * (p2 + x * p3));
    if (x < 2.0f) return (q0 + x * (q1 + x * (q2 + x * q3)));
    return 0.0f;
}

/* x ranges from -1 to 1 */
float RE_filter_value(int type, float x)
{
    float gaussfac = 1.6f;

    x = ABS(x);

    switch (type) {
    case R_FILTER_BOX:
        if (x > 1.0f) return 0.0f;
        return 1.0f;

    case R_FILTER_TENT:
        if (x > 1.0f) return 0.0f;
        return 1.0f - x;

    case R_FILTER_GAUSS:
    {
        const float two_gaussfac2 = 2.0f * gaussfac * gaussfac;
        x *= 3.0f * gaussfac;
        return 1.0f / sqrtf((float)M_PI * two_gaussfac2) * expf(-x*x / two_gaussfac2);
    }

    case R_FILTER_MITCH:
        return filt_mitchell(x * gaussfac);

    case R_FILTER_QUAD:
        return filt_quadratic(x * gaussfac);

    case R_FILTER_CUBIC:
        return filt_cubic(x * gaussfac);

    case R_FILTER_CATROM:
        return filt_catrom(x * gaussfac);
    }
    return 0.0f;
}

float *BlurBaseOperation::make_gausstab(float rad, int size)
{
	float *gausstab, sum, val;
	int i, n;

	n = 2 * size + 1;

    gausstab = (float *)util_malloc(sizeof(float) * n, __func__);

	sum = 0.0f;
	float fac = (rad > 0.0f ? 1.0f / rad : 0.0f);
	for (i = -size; i <= size; i++) {
		val = RE_filter_value(this->m_data.filtertype, (float)i * fac);
		sum += val;
		gausstab[i + size] = val;
	}

	sum = 1.0f / sum;
	for (i = 0; i < n; i++)
		gausstab[i] *= sum;

	return gausstab;
}

#ifdef __SSE2__
__m128 *BlurBaseOperation::convert_gausstab_sse(const float *gausstab, int size)
{
	int n = 2 * size + 1;
    __m128 *gausstab_sse = (__m128 *) util_aligned_malloc(sizeof(__m128) * n, 16 , "gausstab sse");
	for (int i = 0; i < n; ++i) {
		gausstab_sse[i] = _mm_set1_ps(gausstab[i]);
	}
	return gausstab_sse;
}
#endif

/* normalized distance from the current (inverted so 1.0 is close and 0.0 is far)
 * 'ease' is applied after, looks nicer */
float *BlurBaseOperation::make_dist_fac_inverse(float rad, int size, int falloff)
{
	float *dist_fac_invert, val;
	int i, n;

	n = 2 * size + 1;

    dist_fac_invert = (float *)util_malloc(sizeof(float) * n, __func__);

	float fac = (rad > 0.0f ? 1.0f / rad : 0.0f);
	for (i = -size; i <= size; i++) {
		val = 1.0f - fabsf((float)i * fac);

		/* keep in sync with rna_enum_proportional_falloff_curve_only_items */
		switch (falloff) {
			case PROP_SMOOTH:
				/* ease - gives less hard lines for dilate/erode feather */
				val = (3.0f * val * val - 2.0f * val * val * val);
				break;
			case PROP_SPHERE:
				val = sqrtf(2.0f * val - val * val);
				break;
			case PROP_ROOT:
				val = sqrtf(val);
				break;
			case PROP_SHARP:
				val = val * val;
				break;
			case PROP_INVSQUARE:
				val = val * (2.0f - val);
				break;
			case PROP_LIN:
				/* fall-through */
#ifndef NDEBUG
			case -1:
				/* uninitialized! */
				BLI_assert(0);
				break;
#endif
			default:
				/* nothing */
				break;
		}
		dist_fac_invert[i + size] = val;
	}

	return dist_fac_invert;
}

void BlurBaseOperation::deinitExecution()
{
	this->m_inputProgram = NULL;
	this->m_inputSize = NULL;
}

void BlurBaseOperation::setData(const NodeBlurData& data)
{
    m_data = data;
}

void BlurBaseOperation::updateSize()
{
	if (!this->m_sizeavailable) {
		float result[4];
		this->getInputSocketReader(1)->readSampled(result, 0, 0, COM_PS_NEAREST);
		this->m_size = result[0];
		this->m_sizeavailable = true;
	}
}

void BlurBaseOperation::determineResolution(unsigned int resolution[2],
                                            unsigned int preferredResolution[2])
{
	NodeOperation::determineResolution(resolution,
	                                   preferredResolution);
	if (this->m_extend_bounds) {
		resolution[0] += 2 * this->m_size * m_data.sizex;
		resolution[1] += 2 * this->m_size * m_data.sizey;
	}
}

CCL_NAMESPACE_END

