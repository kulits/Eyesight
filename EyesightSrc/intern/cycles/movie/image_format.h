#ifndef __IMAGE_FORMAT_H__
#define __IMAGE_FORMAT_H__

#include <map>
#include <string>
#include <algorithm>
#include "graph/node.h"
#include "util/util_types.h"
#include "util/util_image.h"
#include "util/util_vector.h"


CCL_NAMESPACE_BEGIN

struct ImageAttribute
{
    ustring         name;
    TypeDesc::BASETYPE
                    type;
    ustring         value;
    static NodeEnum type_enum;

    ImageAttribute()
        : name()
        , type(TypeDesc::UNKNOWN)
        , value()
    {
    }
};


class  ImageFormat : public Node
{
public:
    NODE_DECLARE

    EImageFormat    format;
    int             nchannels;
    TypeDesc::BASETYPE
                    channel_type;
    vector<ImageAttribute>
                    attributes;


    ImageFormat();
    ImageFormat(const ImageFormat& rhs_);
    ImageFormat(ImageFormat&& rhs_);

    ImageFormat& operator = (const ImageFormat& rhs_);
    ImageFormat& operator = (ImageFormat&& rhs_);

};

CCL_NAMESPACE_END


#endif  __MOVIE_FORMAT_H__