

#include <stddef.h>
#include <stdlib.h>
//#include "util/util_bli_string.h"

#include <iostream>
#include <string>
#include <boost/algorithm/string.hpp>

#include "collada/collada_ExtraTags.h"
#include "util/util_string.h"

CCL_NAMESPACE_BEGIN

//ExtraTags::ExtraTags(std::string profile)
ExtraTags::ExtraTags()
{
	//this->profile = profile;
//{{ robobeg: 2018-05-09
	//this->tags = std::map<std::string, std::string>();
//}} robobeg: 2018-05-09
}

ExtraTags::~ExtraTags()
{
}

//bool ExtraTags::operator < (const ExtraTags& rhs_) const
//{
//    size_t size1 = tags.size();
//    size_t size2 = rhs_.tags.size();
//
//    if (size1 < size2)
//        return true;
//    else if (size1 > size2)
//        return false;
//
//    auto iter1 = tags.begin();
//    auto iter2 = rhs_.tags.begin();
//    for (; iter1 != tags.end(); iter1++, iter2++)
//    {
//        size_t length1 = iter1->first.size();
//        size_t length2 = iter2->first.size();
//        if (length1 < length2)
//            return true;
//        else if (length1 > length2)
//            return false;
//        int iCompare = iter1->first.compare(iter2->first);
//        if (iCompare < 0)
//            return true;
//        else if (iCompare > 0)
//            return false;
//
//        length1 = iter1->second.size();
//        length2 = iter2->second.size();
//        if (length1 < length2)
//            return true;
//        else if (length1 > length2)
//            return false;
//        int iCompare = iter1->second.compare(iter2->second);
//        if (iCompare < 0)
//            return true;
//        else if (iCompare > 0)
//            return false;
//    }
//    return false;
//}

//bool ExtraTags::isProfile(std::string profile)
//{
//	return this->profile == profile;
//}

ExtraTags::ExtraTag* ExtraTags::addTag(ustring tag)
{
    auto iter = tags.emplace(tag, ExtraTag());
    if (iter.second == false)
        return nullptr;
    return &iter.first->second;
}



//{{ robobeg : 2017-11-21
const ExtraTags::ExtraTag* ExtraTags::setData(ustring tag, bool *data) const
{
    ExtraTagMap::const_iterator iter = tags.find(tag);
    if (iter == tags.end()) 
        return nullptr;

    const ExtraTags::ExtraTag* pTag = &iter->second;
    *data = string_iequals(string_strip(pTag->strData), "true") || ((float) atof(pTag->strData.c_str()) >= 0.5f );
    return pTag;
}
//}} robobeg : 2017-11-21


const ExtraTags::ExtraTag* ExtraTags::setData(ustring tag, short *data) const
{
    ExtraTagMap::const_iterator iter = tags.find(tag);
    if (iter == tags.end()) 
        return nullptr;
    const ExtraTags::ExtraTag* pTag = &iter->second;
    *data = (short)atoi(pTag->strData.c_str());
    return pTag;
}

const ExtraTags::ExtraTag* ExtraTags::setData(ustring tag, int *data) const
{
    ExtraTagMap::const_iterator iter = tags.find(tag);
    if (iter == tags.end())
        return nullptr;
    const ExtraTags::ExtraTag* pTag = &iter->second;
    *data = atoi(pTag->strData.c_str());
    return pTag;
}

const ExtraTags::ExtraTag* ExtraTags::setData(ustring tag, float *data) const
{
    ExtraTagMap::const_iterator iter = tags.find(tag);
    if (iter == tags.end())
        return nullptr;
    const ExtraTags::ExtraTag* pTag = &iter->second;
    *data = (float)atof(pTag->strData.c_str());
    return pTag;
}

//bool ExtraTags::setData(ustring tag, char *data) const
//{
//	bool ok = false;
//	int tmp = asInt(tag, &ok);
//	if (ok)
//		*data = (char)tmp;
//	return ok;
//}

//{{ robobeg : 2017-11-28
//std::string ExtraTags::setData(std::string tag, std::string &data)
//{
//	bool ok = false;
//	std::string tmp = asString(tag, &ok);
//	return (ok) ? tmp : data;
//}
const ExtraTags::ExtraTag* ExtraTags::setData(ustring tag, std::string *data, bool bTrim) const
{
    ExtraTagMap::const_iterator iter = tags.find(tag);
    if (iter == tags.end())
        return nullptr;
    const ExtraTags::ExtraTag* pTag = &iter->second;
    *data = pTag->strData;
    if (bTrim == true)
        boost::algorithm::trim(*data);
    return pTag;
}
//}} robobeg : 2017-11-28

////{{ 20180125, azureheaven, Extra Material Infomations
//bool ExtraTags::setAllTagNames(std::vector<std::string> & tag_names)
//{
//	std::vector<std::string> tag_temp;
//
//	auto iter = tags.begin();
//	for (; iter != tags.end(); iter++)
//	{
//		tag_temp.push_back(iter->first);
//	}
//
//	tag_names.swap(tag_temp);
//	int a = 1;
//	return true;
//}
////}} 20180125, azureheaven, Extra Material Infomations

CCL_NAMESPACE_END