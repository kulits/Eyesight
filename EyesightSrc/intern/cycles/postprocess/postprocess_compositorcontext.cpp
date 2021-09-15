

#include "postprocess/postprocess_compositorcontext.h"
#include "postprocess/postprocess_defines.h"
#include <stdio.h>
CCL_NAMESPACE_BEGIN


CompositorContext::CompositorContext(Postprocess& postprocess)
: m_postprocess(postprocess)
{
//{{ robobeg : 2017-10-31
	//this->m_scene = NULL;
//}} robobeg : 2017-10-31
//{{ robobeg : 2017-10-26
	//this->m_rd = NULL;
//}} robobeg : 2017-10-26
	this->m_quality = COM_QUALITY_HIGH;
	this->m_hasActivePostprocessOpenCLDevices = false;
//{{ robobeg : 2017-10-27
	//this->m_fastCalculation = false;
    this->m_iChunkSize = 256;
//}} robobeg : 2017-10-27
	this->m_viewSettings = NULL;
	this->m_displaySettings = NULL;

    this->m_iResolutionX = 0;
    this->m_iResolutionY = 0;
    this->m_iBufferX = 1;
    this->m_iBufferY = 1;

    this->m_fFocalDistance = 0.f;

}

//{{ robobeg : 2017-10-26
//const int CompositorContext::getFramenumber() const
//{
//	if (this->m_rd) {
//		return this->m_rd->cfra;
//	}
//	else {
//		return -1; /* this should never happen */
//	}
//}
//}} robobeg : 2017-10-26

CCL_NAMESPACE_END

