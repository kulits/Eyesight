

#include "postprocess/postprocess_distanceyccmatteoperation.h"
#include "util/util_bli_math_vector.h"

CCL_NAMESPACE_BEGIN


DistanceYCCMatteOperation::DistanceYCCMatteOperation() : DistanceRGBMatteOperation()
{
	/* pass */
}

float DistanceYCCMatteOperation::calculateDistance(float key[4], float image[4])
{
	/* only measure the second 2 values */
	return len_v2v2(key + 1, image + 1);
}


CCL_NAMESPACE_END

