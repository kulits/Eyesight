
#ifndef __COLLADA_ERRORHANDLER_H__
#define __COLLADA_ERRORHANDLER_H__

#include <string>
#include <map>
#include <vector>
#include <algorithm> // sort()

#include "COLLADASaxFWLIErrorHandler.h"

CCL_NAMESPACE_BEGIN

/** \brief Handler class for parser errors
 */
class ErrorHandler : public COLLADASaxFWL::IErrorHandler
{
public:
	/** Constructor. */
	ErrorHandler();

	/** Destructor. */
	virtual ~ErrorHandler();
	/** handle any error thrown by the parser. */
	bool virtual handleError(const COLLADASaxFWL::IError* error);
	/** True if there was an error during parsing. */
	bool hasError() { return mError; }
private:
	/** Disable default copy ctor. */
	ErrorHandler(const ErrorHandler& pre);
	/** Disable default assignment operator. */
	const ErrorHandler& operator= ( const ErrorHandler& pre );
	/** Hold error status. */
	bool mError;
};

CCL_NAMESPACE_END

#endif  __COLLADA_ERRORHANDLER_H__