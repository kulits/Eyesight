#ifndef __POSTPROCESS_IMAGE_H__
#define __POSTPROCESS_IMAGE_H__

#include "postprocess/postprocess_node.h"

#include "device/device_memory.h"
#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

struct PostprocessImageBase
{
    std::string     filename;
    bool            linear;

    PostprocessImageBase();
    virtual ~PostprocessImageBase();
    PostprocessImageBase(const PostprocessImageBase&) = delete;
    PostprocessImageBase(PostprocessImageBase&&) = delete;

    PostprocessImageBase& operator = (const PostprocessImageBase&) = delete;
    PostprocessImageBase& operator = (PostprocessImageBase&&) = delete;

    virtual int     get_width() const = 0;
    virtual int     get_height() const = 0;
    virtual int     get_depth() const = 0;
    virtual void    sample(float out[4], float x, float y, PixelSampler sampler) const = 0;
};

template<typename DeviceType>
struct PostprocessImage : public PostprocessImageBase
{
    vector<DeviceType> tex_img;
    int width;
    int height;
    int depth;

    PostprocessImage()
        : PostprocessImageBase()
        , width(0), height(0), depth(0) {}
    virtual ~PostprocessImage() {}

    PostprocessImage(const PostprocessImage&) = delete;
    PostprocessImage(PostprocessImage&&) = delete;

    PostprocessImage& operator = (const PostprocessImage&) = delete;
    PostprocessImage& operator = (PostprocessImage&&) = delete;

    virtual int     get_width() const     { return width; }
    virtual int     get_height() const  { return height; }
    virtual int     get_depth() const   { return depth; }

    virtual void    sample(float out[4], float x, float y, PixelSampler sampler) const;
};




CCL_NAMESPACE_END
#endif // #ifndef __POSTPROCESS_IMAGE_H__