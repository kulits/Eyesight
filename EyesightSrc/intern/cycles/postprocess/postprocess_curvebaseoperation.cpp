
#include "postprocess/postprocess_curvebaseoperation.h"

//#ifdef __cplusplus
//extern "C" {
//#endif
//#  include "BKE_colortools.h"
//#ifdef __cplusplus
//}
//#endif
CCL_NAMESPACE_BEGIN


CurveBaseOperation::CurveBaseOperation() : NodeOperation()
{
	//this->m_curveMapping = NULL;
}

CurveBaseOperation::~CurveBaseOperation()
{
	//if (this->m_curveMapping) {
	//	curvemapping_free(this->m_curveMapping);
	//	this->m_curveMapping = NULL;
	//}
}

void CurveBaseOperation::initExecution()
{
	//curvemapping_initialize(this->m_curveMapping);
}

void CurveBaseOperation::deinitExecution()
{
	//if (this->m_curveMapping) {
	//	curvemapping_free(this->m_curveMapping);
	//	this->m_curveMapping = NULL;
	//}
}

//void CurveBaseOperation::setCurveMapping(CurveMapping *mapping)
void CurveBaseOperation::setCurveMapping(const array<float4>& curves)
{
	/* duplicate the curve to avoid glitches while drawing, see bug [#32374] */
	//if (this->m_curveMapping) {
	//	curvemapping_free(this->m_curveMapping);
	//}
	//this->m_curveMapping = curvemapping_copy(mapping);
    m_curveMapping = curves;
}

CCL_NAMESPACE_END

