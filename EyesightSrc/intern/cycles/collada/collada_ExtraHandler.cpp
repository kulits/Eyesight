
#include <stddef.h>
//#include "util/util_bli_string.h"
#include "util/util_bli_utildefines.h"
#include "app/eyesight_version.h"
#include "collada/collada_ExtraHandler.h"
#include "collada/collada_DocumentImporter.h"
#include "COLLADASaxFWLLoader.h"
#include "COLLADASaxFWLFileLoader.h"


CCL_NAMESPACE_BEGIN

//ExtraHandler::ExtraHandler(DocumentImporter *dimp, AnimationImporter *aimp) : currentExtraTags(0)
ColladaExtraHandler::ColladaExtraHandler(ColladaDocumentImporter *dimp)
{
	this->dimp = dimp;
	//this->aimp = aimp;

    this->currentObject = nullptr;
    this->currentExtraTags = nullptr;
    this->currentExtraTag = nullptr;
    this->bAddToSidTree = false;

}

ColladaExtraHandler::~ColladaExtraHandler() {
}

bool ColladaExtraHandler::elementBegin(const char *elementName, const char **attributes)
{
	// \todo attribute handling for profile tags
	//addToSidTree(attributes[0], attributes[1]);
//{{ robobeg: 2018-05-09
    //currentElement = std::string(elementName);
    if (this->currentExtraTags == nullptr || elementName == nullptr || elementName[0] == 0 )
        return false;
    ustring ustrElementName(elementName);
    this->currentExtraTag = this->currentExtraTags->addTag(ustrElementName);
    this->bAddToSidTree = false;
    if (this->currentExtraTag == nullptr)
        return false;
    if (attributes != nullptr )
    {
        int i = 0;
        while (attributes[i] != nullptr)
        {
            bool bSid = strcmp(attributes[i], "sid") == 0;
            i++;
            if (attributes[i] == nullptr)
                continue;
            if (bSid == true)
            {
                if (this->bAddToSidTree == false)
                {
                    COLLADASaxFWL::Loader* pLoader = static_cast<COLLADASaxFWL::Loader*>(this->dimp->getLoader());
                    const_cast<COLLADASaxFWL::FileLoader*>(pLoader->getFileLoader())->addToSidTree(0, attributes[i], &this->currentExtraTag->mAnimatable);
                    this->bAddToSidTree = true;
                    break;
                }
            }
            i++;
        }
    }

	return true;
}

bool ColladaExtraHandler::elementEnd(const char *elementName)
{
    if (this->currentExtraTag != nullptr)
    {
        if (this->bAddToSidTree == true)
        {
            COLLADASaxFWL::Loader* pLoader = static_cast<COLLADASaxFWL::Loader*>(this->dimp->getLoader());
            const_cast<COLLADASaxFWL::FileLoader*>(pLoader->getFileLoader())->moveUpInSidTree();
            this->bAddToSidTree = false;
        }

        this->currentExtraTag = nullptr;
        return true;
    }
	return true;
}

bool ColladaExtraHandler::textData(const char *text, size_t textLength)
{
    if (this->currentExtraTag == nullptr)
        return false;

    this->currentExtraTag->strData.assign(text, textLength);
    return true;

	////char buf[1024];
	//
	//if (currentElement.length() == 0 || currentExtraTags == nullptr) return false;
	//
	////BLI_strncpy(buf, text, textLength + 1);

 //   std::string strBuf;
 //   strBuf.assign(text, textLength);

 //   currentExtraTags->addTag(currentElement, std::move(strBuf));
	//return true;
}

bool ColladaExtraHandler::parseElement(
        const char *profileName,
        const unsigned long& elementHash,
        const COLLADAFW::UniqueId& uniqueId)
{
	/* implement for backwards compatibility, new version added object parameter */
	return parseElement(profileName, elementHash, uniqueId, NULL);
}

bool ColladaExtraHandler::parseElement(
    const char *profileName,
    const unsigned long& elementHash,
    const COLLADAFW::UniqueId& uniqueId,
    COLLADAFW::Object* object)
{
    this->currentUid = uniqueId;
    this->currentObject = nullptr;
    this->currentExtraTags = nullptr;
    this->currentExtraTag = nullptr;
    this->bAddToSidTree = false;

    //if (BLI_strcaseeq(profileName, "blender")) 
    if (strcasecmp(profileName, EYESIGHT_DAE_PROFILE) == 0)
    {
		//printf("In parseElement for supported profile %s for id %s\n", profileName, uniqueId.toAscii().c_str());
        this->currentUid = uniqueId;
        this->currentObject = object;
        this->currentExtraTags = dimp->getExtraTags(uniqueId);
		//if (!et) {
		//	et = new ExtraTags(std::string(profileName));
		//	dimp->addExtraTags(uniqueId, et);
		//}
		return true;
	}

    else if (strcasecmp(profileName, "FCOLLADA") == 0)
    {
        //printf("In parseElement for supported profile %s for id %s\n", profileName, uniqueId.toAscii().c_str());
        this->currentUid = uniqueId;
        this->currentObject = object;
        this->currentExtraTags = dimp->getExtraTags(uniqueId);
        //if (!et) {
        //	et = new ExtraTags(std::string(profileName));
        //	dimp->addExtraTags(uniqueId, et);

        //}
        return true;
    }


	//printf("In parseElement for unsupported profile %s for id %s\n", profileName, uniqueId.toAscii().c_str());
	return false;
}

CCL_NAMESPACE_END