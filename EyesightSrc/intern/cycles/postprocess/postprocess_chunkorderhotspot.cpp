
#include "postprocess/postprocess_chunkorderhotspot.h"
#include <math.h>
CCL_NAMESPACE_BEGIN


ChunkOrderHotspot::ChunkOrderHotspot(int x, int y, float addition)
{
	this->m_x = x;
	this->m_y = y;
	this->m_addition = addition;
}

double ChunkOrderHotspot::determineDistance(int x, int y)
{
	int dx = x - this->m_x;
	int dy = y - this->m_y;
	double result = sqrt((double)(dx * dx + dy * dy));
	result += (double)this->m_addition;
	return result;
}

CCL_NAMESPACE_END

