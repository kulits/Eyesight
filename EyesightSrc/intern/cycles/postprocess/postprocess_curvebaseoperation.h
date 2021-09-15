

#ifndef _POSTPROCESS_CurveBaseOperation_h
#define _POSTPROCESS_CurveBaseOperation_h

#include "postprocess/postprocess_nodeoperation.h"
#include "util/util_bli_color_types.h"

CCL_NAMESPACE_BEGIN


class CurveBaseOperation : public NodeOperation 
{
protected:
	/**
	 * Cached reference to the inputProgram
	 */
	//CurveMapping *m_curveMapping;

    array<float4> m_curveMapping;

public:

	CurveBaseOperation();
	~CurveBaseOperation();
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	void deinitExecution();
	
	//void setCurveMapping(CurveMapping *mapping);
    void setCurveMapping(const array<float4>& curves);
};
CCL_NAMESPACE_END
#endif
