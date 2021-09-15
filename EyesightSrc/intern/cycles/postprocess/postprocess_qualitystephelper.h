

#ifndef _POSTPROCESS_QualityStepHelper_h
#define _POSTPROCESS_QualityStepHelper_h
#include "postprocess/postprocess_defines.h"

CCL_NAMESPACE_BEGIN


typedef enum QualityHelper {
	COM_QH_INCREASE,
	COM_QH_MULTIPLY
} QualityHelper;

class QualityStepHelper  {
private:
	CompositorQuality m_quality;
	int m_step;
	int m_offsetadd;

protected:
	/**
	 * Initialize the execution
	 */
	void initExecution(QualityHelper helper);

	inline int getStep() const { return this->m_step; }
	inline int getOffsetAdd() const { return this->m_offsetadd; }

public:
	QualityStepHelper();


	void setQuality(CompositorQuality quality) { this->m_quality = quality; }
};
CCL_NAMESPACE_END
#endif
