#ifndef __MOVIE_FORMAT_H__
#define __MOVIE_FORMAT_H__

#include <map>
#include <string>
#include <algorithm>
#include "graph/node.h"
#include "util/util_types.h"
#include "util/util_vector.h"


CCL_NAMESPACE_BEGIN

typedef std::map<ustring, std::string>
    AVOptionMap;

class  MovieFormat : public Node
{
public:
    NODE_DECLARE

    ustring         ext;
    ustring         container;
    ustring         encoder;
    ustring         fourcc;
    ustring         pixelformat;
    ustring         filter;
    ustring         convert;
    float           qualityscale;

    bool            use_autosplit;

    int             width;
    int             height;
    int             fps;
    float           fps_base;

    vector<std::string> 
                    exts;
    vector<std::pair<ustring, std::string>>
                    avoptions;


    MovieFormat();
    MovieFormat(const MovieFormat& rhs_);
    MovieFormat(MovieFormat&& rhs_);

    MovieFormat& operator = (const MovieFormat& rhs_);
    MovieFormat& operator = (MovieFormat&& rhs_);

    bool            Is2ndPassRequired() const { return filter.empty() == false || convert.empty() == false; }
};

CCL_NAMESPACE_END


#endif  __MOVIE_FORMAT_H__