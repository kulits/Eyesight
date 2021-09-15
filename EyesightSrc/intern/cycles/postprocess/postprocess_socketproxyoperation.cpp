

#include "postprocess/postprocess_socketproxyoperation.h"

CCL_NAMESPACE_BEGIN


SocketProxyOperation::SocketProxyOperation(SocketDataCategory type, bool use_conversion) :
    NodeOperation(),
    m_use_conversion(use_conversion)
{
	this->addInputSocket(type);
	this->addOutputSocket(type);
}

CCL_NAMESPACE_END

