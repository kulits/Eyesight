#include "movie/image_format.h"

#include "util/util_image.h"

CCL_NAMESPACE_BEGIN

static NodeEnum type_enum_init()
{
    NodeEnum enm;

    enm.insert("uchar", TypeDesc::UCHAR);
    enm.insert("uint8", TypeDesc::UINT8);
    enm.insert("char", TypeDesc::CHAR);
    enm.insert("int8", TypeDesc::INT8);

    enm.insert("ushort", TypeDesc::USHORT);
    enm.insert("uint16", TypeDesc::UINT16);
    enm.insert("short", TypeDesc::SHORT);
    enm.insert("int16", TypeDesc::INT16);

    enm.insert("uint", TypeDesc::UINT);
    enm.insert("uint32", TypeDesc::UINT32);
    enm.insert("int", TypeDesc::INT);
    enm.insert("int32", TypeDesc::INT32);

    enm.insert("ulonglong", TypeDesc::ULONGLONG);
    enm.insert("uint64", TypeDesc::UINT64);
    enm.insert("longlong", TypeDesc::LONGLONG);
    enm.insert("int64", TypeDesc::INT64);

    enm.insert("half", TypeDesc::HALF);
    enm.insert("float", TypeDesc::FLOAT);
    enm.insert("double", TypeDesc::DOUBLE);

    enm.insert("string", TypeDesc::STRING);
    return enm;
}

/*static*/ NodeEnum ImageAttribute::type_enum = type_enum_init();


NODE_DEFINE(ImageFormat)
{
    NodeType* type = NodeType::add("image_format", create);

    SOCKET_INT(nchannels, "NChannels", 4);

    static NodeEnum channel_type_enum;
    channel_type_enum.insert("uchar", TypeDesc::UCHAR);
    channel_type_enum.insert("uint8", TypeDesc::UINT8);
    channel_type_enum.insert("ushort", TypeDesc::USHORT);
    channel_type_enum.insert("uint16", TypeDesc::UINT16);
    channel_type_enum.insert("uint", TypeDesc::UINT);
    channel_type_enum.insert("uint32", TypeDesc::UINT32);
    channel_type_enum.insert("float", TypeDesc::FLOAT);
    SOCKET_ENUM(channel_type, "Format", channel_type_enum, TypeDesc::UINT8);

    return type;
}

ImageFormat::ImageFormat()
    : Node(node_type)
{
    format = IMAGE_FORMAT_UNDEFINED;
}

ImageFormat::ImageFormat(const ImageFormat& rhs_)
    : Node(rhs_)
{
    format = rhs_.format;
    nchannels = rhs_.nchannels;
    channel_type = rhs_.channel_type;
    attributes = rhs_.attributes;
}


ImageFormat::ImageFormat(ImageFormat&& rhs_)
    : Node(std::move(rhs_))
    , attributes(std::move(rhs_.attributes))
{
    format = rhs_.format;
    nchannels = rhs_.nchannels;
    channel_type = rhs_.channel_type;
}

ImageFormat& ImageFormat::operator = (const ImageFormat& rhs_)
{
    if (this != &rhs_)
    {
        format = rhs_.format;
        nchannels = rhs_.nchannels;
        channel_type = rhs_.channel_type;
        attributes = rhs_.attributes;
    }
    return *this;
}



ImageFormat& ImageFormat::operator = (ImageFormat&& rhs_)
{
    if (this != &rhs_)
    {
        format = rhs_.format;
        nchannels = rhs_.nchannels;
        channel_type = rhs_.channel_type;
        attributes.swap(rhs_.attributes);
    }
    return *this;
}

CCL_NAMESPACE_END