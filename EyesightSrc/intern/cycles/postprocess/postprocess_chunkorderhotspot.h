

#ifndef _POSTPROCESS_ChunkOrderHotSpot_h_
#define _POSTPROCESS_ChunkOrderHotSpot_h_

//#ifdef WITH_CXX_GUARDEDALLOC
//#include "MEM_guardedalloc.h"
//#endif

CCL_NAMESPACE_BEGIN

class ChunkOrderHotspot {
private:
	int m_x;
	int m_y;
	float m_addition;

public:
	ChunkOrderHotspot(int x, int y, float addition);
	double determineDistance(int x, int y);


//#ifdef WITH_CXX_GUARDEDALLOC
//	MEM_CXX_CLASS_ALLOC_FUNCS("COM:ChunkOrderHotspot")
//#endif
};

CCL_NAMESPACE_END
#endif
