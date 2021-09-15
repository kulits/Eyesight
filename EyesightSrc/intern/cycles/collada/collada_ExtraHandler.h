

#ifndef __COLLADA_EXTRAHANDLER_H__
#define __COLLADA_EXTRAHANDLER_H__

#include <string>
#include <map>
#include <vector>
#include <algorithm> // sort()

#include "COLLADASaxFWLIExtraDataCallbackHandler.h"
#include "COLLADASaxFWLFilePartLoader.h"
#include "COLLADASWInstanceController.h"

//#include "collada_AnimationImporter.h"
#include "collada/collada_ExtraTags.h"

CCL_NAMESPACE_BEGIN

/** \brief Handler class for \<extra\> data, through which different
 * profiles can be handled
 */

class ColladaDocumentImporter;

class ColladaExtraHandler : public COLLADASaxFWL::IExtraDataCallbackHandler
{
public:
	/** Constructor. */
	//ColladaExtraHandler(ColladaDocumentImporter *dimp, AnimationImporter *aimp);
    ColladaExtraHandler(ColladaDocumentImporter *dimp);

	/** Destructor. */
	virtual ~ColladaExtraHandler();

	/** Handle the beginning of an element. */
	bool elementBegin( const char* elementName, const char** attributes);
	
	/** Handle the end of an element. */
	bool elementEnd(const char* elementName );
	
	/** Receive the data in text format. */
	bool textData(const char* text, size_t textLength);

	/** Method to ask, if the current callback handler want to read the data of the given extra element. */
	bool parseElement ( 
		const char* profileName, 
		const unsigned long& elementHash, 
		const COLLADAFW::UniqueId& uniqueId,
		COLLADAFW::Object* object);

	/** For backwards compatibility with older OpenCollada, new version added object parameter */
	bool parseElement ( 
		const char* profileName, 
		const unsigned long& elementHash, 
		const COLLADAFW::UniqueId& uniqueId);
private:
	/** Disable default copy constructor. */
	ColladaExtraHandler(const ColladaExtraHandler& pre);
	/** Disable default assignment operator. */
	const ColladaExtraHandler& operator= ( const ColladaExtraHandler& pre );
	
	/** Handle to DocumentImporter for interface to extra element data saving. */
    ColladaDocumentImporter* dimp;
	//AnimationImporter* aimp;
	/** Holds Id of element for which <extra> XML elements are handled. */
	COLLADAFW::UniqueId currentUid;
    COLLADAFW::Object*  currentObject;
	ExtraTags* currentExtraTags;
//{{ Robobeg: 2018-05-09
    //std::string currentElement;
    ExtraTags::ExtraTag* currentExtraTag;
    bool      bAddToSidTree;
//}} Robobeg: 2018-05-09
};

CCL_NAMESPACE_END

#endif  