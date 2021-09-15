

#ifndef _POSTPROCESS_DistanceYCCMatteOperation_h
#define _POSTPROCESS_DistanceYCCMatteOperation_h
#include "postprocess/postprocess_mixoperation.h"
#include "postprocess/postprocess_distancergbmatteoperation.h"


CCL_NAMESPACE_BEGIN


/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class DistanceYCCMatteOperation : public DistanceRGBMatteOperation {
protected:
	virtual float calculateDistance(float key[4], float image[4]);

public:
	/**
	 * Default constructor
	 */
	DistanceYCCMatteOperation();

};
CCL_NAMESPACE_END
#endif
