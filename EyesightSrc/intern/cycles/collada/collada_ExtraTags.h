
#ifndef __COLLADA_EXTRATAGS_H__
#define __COLLADA_EXTRATAGS_H__

#include <string>
#include <map>
#include <vector>
//{{ robobeg: 2018-05-90
#include "COLLADAFWAnimatableFloat.h"
#include "COLLADAFWColor.h"
//}} robobeg: 2018-05-90

#include "util/util_param.h"

CCL_NAMESPACE_BEGIN

/** \brief Class for saving \<extra\> tags for a specific UniqueId.
 */
class ExtraTags
{
public:

    struct ExtraTag
    {
        std::string                 strData;
        COLLADAFW::Animatable       mAnimatable;
    };
    typedef std::map<ustring, ExtraTag>
        ExtraTagMap;

	/** Constructor. */
	//ExtraTags(const std::string profile);
    ExtraTags();

//{{ robobeg : 2017-11-08
    ExtraTags(ExtraTags&& rhs_)
        : tags(std::move(rhs_.tags))
    {
    }

    ExtraTags& operator = (ExtraTags&& rhs_)
    {
        if (this != &rhs_)
        {
            //profile.swap(rhs_.profile);
            tags.swap(rhs_.tags);
        }
        return *this;
    }

    //bool operator < (const ExtraTags& rhs_) const;

    bool empty() const { return tags.empty(); }
//}} robobeg : 2017-11-08

	/** Destructor. */
	virtual ~ExtraTags();

	/** Handle the beginning of an element. */
//{{ Robobeg: 2018-05-09
    //bool addTag(const std::string& tag, const std::string& data);
    //bool addTag(const std::string& tag, std::string&& data);
    ExtraTag* addTag(ustring tag);
//}} Robobeg: 2018-05-09
	
//{{ robobeg : 2017-11-21
    const ExtraTag* setData(ustring tag, bool *data) const;
//}} robobeg : 2017-11-21

	/** Set given short pointer to value of tag, if it exists. */
    const ExtraTag* setData(ustring tag, short *data) const;
	
	/** Set given int pointer to value of tag, if it exists. */
    const ExtraTag* setData(ustring tag, int *data) const;
	
	/** Set given float pointer to value of tag, if it exists. */
    const ExtraTag* setData(ustring tag, float *data) const;
	
	/** Set given char pointer to value of tag, if it exists. */
    //const ExtraTag* setData(ustring tag, char *data) const;
//{{ robobeg : 2017-11-28
	//std::string setData(std::string tag, std::string &data);
    const ExtraTag* setData(ustring tag, std::string * data, bool bTrim = true) const;
//}} robobeg : 2017-11-28

//{{ 20180125, azureheaven, Extra Material Infomations
	//bool setAllTagNames(std::vector<std::string> & tag_names);
//}} 20180125, azureheaven, Extra Material Infomations

	/** Return true if the extra tags is for specified profile. */
	//bool isProfile(std::string profile);

//{{ robobeg: 2018-05-09
    //const std::map<std::string, std::string>& getTags() const { return tags; }
    const ExtraTagMap& getTags() const { return tags; }
//}} robobeg: 2018-05-09

private:
	
	/** The profile for which the tags are. */
	//std::string profile;
	
	/** Map of tag and text pairs. */
//{{ robobeg: 2018-05-09
	//std::map<std::string, std::string> tags;
    ExtraTagMap                         tags;
//}} robobeg: 2018-05-09

};


CCL_NAMESPACE_END

#endif /* __COLLADA_EXTRATAGS_H__ */