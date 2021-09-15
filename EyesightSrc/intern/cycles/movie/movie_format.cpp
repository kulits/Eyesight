    #include "movie/movie_format.h"

#include "util/util_image.h"
#include "movie/movie_writeavi.h"

CCL_NAMESPACE_BEGIN

NODE_DEFINE(MovieFormat)
{
    NodeType* type = NodeType::add("movie_format", create);

    SOCKET_STRING(container, "Container", ustring("mp4"));
    SOCKET_STRING(encoder, "Encoder", ustring("mpeg4"));
    SOCKET_STRING(fourcc, "Fourcc", ustring());
    SOCKET_STRING(pixelformat, "PixelFormat", ustring());
    SOCKET_STRING(filter, "Filter", ustring());
    SOCKET_STRING(convert, "Convert", ustring());
    SOCKET_FLOAT(qualityscale, "QualityScale", -1.f);
    SOCKET_BOOLEAN(use_autosplit, "UseAutosplit", false);

    SOCKET_INT(width, "Width", 0);
    SOCKET_INT(height, "Height", 0);
    SOCKET_INT(fps, "Fps", 0);
    SOCKET_FLOAT(fps_base, "FpsBase", 1.f );

    return type;
}

MovieFormat::MovieFormat()
    : Node(node_type)
{
}

MovieFormat::MovieFormat(const MovieFormat& rhs_)
	: Node(rhs_)
{
    ext = rhs_.ext;
    container = rhs_.container;
    encoder = rhs_.encoder;
    fourcc = rhs_.fourcc;
    pixelformat = rhs_.pixelformat;
    filter = rhs_.filter;
    convert = rhs_.convert;
    qualityscale = rhs_.qualityscale;
    use_autosplit = rhs_.use_autosplit;
    exts = rhs_.exts;
    avoptions = rhs_.avoptions;

    width = rhs_.width;
    height = rhs_.height;
    fps = rhs_.fps;
    fps_base = rhs_.fps_base;
}


MovieFormat::MovieFormat(MovieFormat&& rhs_)
	: Node(std::move(rhs_))
{
    ext = rhs_.ext;
    container = rhs_.container;
    encoder = rhs_.encoder;
    fourcc = rhs_.fourcc;
    pixelformat = rhs_.pixelformat;
    filter = rhs_.filter;
    convert = rhs_.convert;
    qualityscale = rhs_.qualityscale;
    use_autosplit = rhs_.use_autosplit;
    exts.swap(rhs_.exts);
    avoptions.swap(rhs_.avoptions);

    width = rhs_.width;
    height = rhs_.height;
    fps = rhs_.fps;
    fps_base = rhs_.fps_base;
}

MovieFormat& MovieFormat::operator = (const MovieFormat& rhs_)
{
    if (this != &rhs_)
    {
        ext = rhs_.ext;
        container = rhs_.container;
        encoder = rhs_.encoder;
        fourcc = rhs_.fourcc;
        pixelformat = rhs_.pixelformat;
        filter = rhs_.filter;
        convert = rhs_.convert;
        qualityscale = rhs_.qualityscale;
        use_autosplit = rhs_.use_autosplit;
        exts = rhs_.exts;
        avoptions = rhs_.avoptions;

        width = rhs_.width;
        height = rhs_.height;
        fps = rhs_.fps;
        fps_base = rhs_.fps_base;

    }
    return *this;
}



MovieFormat& MovieFormat::operator = (MovieFormat&& rhs_)
{
    if (this != &rhs_)
    {
        ext = rhs_.ext;
        container = rhs_.container;
        encoder = rhs_.encoder;
        fourcc = rhs_.fourcc;
        pixelformat = rhs_.pixelformat;
        filter = rhs_.filter;
        convert = rhs_.convert;
        qualityscale = rhs_.qualityscale;
        use_autosplit = rhs_.use_autosplit;
        exts.swap(rhs_.exts);
        avoptions.swap(rhs_.avoptions);

        width = rhs_.width;
        height = rhs_.height;
        fps = rhs_.fps;
        fps_base = rhs_.fps_base;
        
    }
    return *this;
}

CCL_NAMESPACE_END