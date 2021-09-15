

#ifndef _POSTPROCESS_SocketProxyOperation_h_
#define _POSTPROCESS_SocketProxyOperation_h_

#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN


class SocketProxyOperation : public NodeOperation {
public:
	SocketProxyOperation(SocketDataCategory type, bool use_conversion);
	
	bool isProxyOperation() const { return true; }
	bool useDatatypeConversion() const { return m_use_conversion; }
	
	bool getUseConversion() const { return m_use_conversion; }
	void setUseConversion(bool use_conversion) { m_use_conversion = use_conversion; }
	
private:
	bool m_use_conversion;
};

CCL_NAMESPACE_END
#endif
