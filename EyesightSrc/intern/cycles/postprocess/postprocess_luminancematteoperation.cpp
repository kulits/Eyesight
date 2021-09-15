
#include "postprocess/postprocess_luminancematteoperation.h"
//#include "BLI_math.h"
#include "util/util_bli_math_base.h"

CCL_NAMESPACE_BEGIN


LuminanceMatteOperation::LuminanceMatteOperation() : NodeOperation()
{
	addInputSocket(COM_DT_COLOR);
	addOutputSocket(COM_DT_VALUE);

	this->m_inputImageProgram = NULL;
}

void LuminanceMatteOperation::initExecution()
{
	this->m_inputImageProgram = this->getInputSocketReader(0);
}

void LuminanceMatteOperation::deinitExecution()
{
	this->m_inputImageProgram = NULL;
}

void LuminanceMatteOperation::executePixelSampled(float output[4], float x, float y, PixelSampler sampler)
{
	float inColor[4];

	const float high = this->m_settings.t1;
	const float low = this->m_settings.t2;

	float alpha;

	this->m_inputImageProgram->readSampled(inColor, x, y, sampler);
	
	/* one line thread-friend algorithm:
	 * output[0] = max(inputValue[3], min(high, max(low, ((inColor[0] - low) / (high - low))));
	 */
		
	/* test range */
	if (inColor[0] > high) {
		alpha = 1.0f;
	}
	else if (inColor[0] < low) {
		alpha = 0.0f;
	}
	else { /*blend */
		alpha = (inColor[0] - low) / (high - low);
	}


	/* store matte(alpha) value in [0] to go with
	 * COM_SetAlphaOperation and the Value output
	 */

	/* don't make something that was more transparent less transparent */
	if (alpha < inColor[3]) {
		output[0] = alpha;
	}
	else {
		/* leave now it was before */
		output[0] = inColor[3];
	}
}


CCL_NAMESPACE_END

