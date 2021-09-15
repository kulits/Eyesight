

#include "postprocess/postprocess_calculatestandarddeviationoperation.h"
#include "util/util_bli_math_color.h"
#include "util/util_bli_utildefines.h"

//extern "C" {
//#include "IMB_colormanagement.h"
//}
CCL_NAMESPACE_BEGIN


CalculateStandardDeviationOperation::CalculateStandardDeviationOperation() : CalculateMeanOperation()
{
	/* pass */
}

void CalculateStandardDeviationOperation::executePixel(float output[4],
                                                       int /*x*/, int /*y*/,
                                                       void * /*data*/)
{
	output[0] = this->m_standardDeviation;
}

void *CalculateStandardDeviationOperation::initializeTileData(rcti *rect)
{
	lockMutex();
	if (!this->m_iscalculated) {
		MemoryBuffer *tile = (MemoryBuffer *)this->m_imageReader->initializeTileData(rect);
		CalculateMeanOperation::calculateMean(tile);
		this->m_standardDeviation = 0.0f;
		float *buffer = tile->getBuffer();
		int size = tile->getWidth() * tile->getHeight();
		int pixels = 0;
		float sum = 0.0f;
		float mean = this->m_result;
		for (int i = 0, offset = 0; i < size; i++, offset += 4) {
			if (buffer[offset + 3] > 0) {
				pixels++;
		
				switch (this->m_setting) {
					case 1:  /* rgb combined */
					{
						//float value = IMB_colormanagement_get_luminance(&buffer[offset]);
                        float value = rgb_to_grayscale(&buffer[offset]);
						sum += (value - mean) * (value - mean);
						break;
					}
					case 2:  /* red */
					{
						float value = buffer[offset];
						sum += value;
						sum += (value - mean) * (value - mean);
						break;
					}
					case 3:  /* green */
					{
						float value = buffer[offset + 1];
						sum += value;
						sum += (value - mean) * (value - mean);
						break;
					}
					case 4:  /* blue */
					{
						float value = buffer[offset + 2];
						sum += value;
						sum += (value - mean) * (value - mean);
						break;
					}
					case 5:  /* luminance */
					{
						float yuv[3];
						rgb_to_yuv(buffer[offset], buffer[offset + 1], buffer[offset + 2], &yuv[0], &yuv[1], &yuv[2]);
						sum += (yuv[0] - mean) * (yuv[0] - mean);
						break;
					}
				}
			}
		}
		this->m_standardDeviation = sqrt(sum / (float)(pixels - 1));
		this->m_iscalculated = true;
	}
	unlockMutex();
	return NULL;
}

CCL_NAMESPACE_END

