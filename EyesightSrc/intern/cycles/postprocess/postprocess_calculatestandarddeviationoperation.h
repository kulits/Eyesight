
#ifndef _POSTPROCESS_CalculateStandardDeviationOperation_h
#define _POSTPROCESS_CalculateStandardDeviationOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_calculatemeanoperation.h"

CCL_NAMESPACE_BEGIN

/**
 * @brief base class of CalculateStandardDeviation, implementing the simple CalculateStandardDeviation
 * @ingroup operation
 */
class CalculateStandardDeviationOperation : public CalculateMeanOperation {
protected:
	float m_standardDeviation;

public:
	CalculateStandardDeviationOperation();

	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);

	void *initializeTileData(rcti *rect);

};
CCL_NAMESPACE_END
#endif
