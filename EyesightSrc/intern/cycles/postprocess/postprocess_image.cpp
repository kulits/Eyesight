#include "postprocess/postprocess_image.h"
#include "util/util_bli_math_interp.h"
#include "util/util_bli_math_color.h"
#include "util/util_color.h"

CCL_NAMESPACE_BEGIN

PostprocessImageBase::PostprocessImageBase()
: filename()
, linear(true)
{
}

/*virtual*/PostprocessImageBase::~PostprocessImageBase()
{
}


template<>
void    PostprocessImage<uchar>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    uchar cout = 0;
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_char((const uchar*)tex_img.data(), &cout, width, height, 1, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_char((const uchar*)tex_img.data(), &cout, width, height, 1, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_char((const uchar*)tex_img.data(), &cout, width, height, 1, x, y);
        break;
    }
    out[0] = rgb_uchar_to_float(cout);
    if (linear == false)
        out[0] = color_srgb_to_scene_linear(out[0]);
    out[1] = out[2] = 0.f;
    out[3] = 1.f;
}

template<>
void    PostprocessImage<uchar4>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    uchar cout[4];
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_char((const uchar*)tex_img.data(), cout, width, height, 4, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_char((const uchar*)tex_img.data(), cout, width, height, 4, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_char((const uchar*)tex_img.data(), cout, width, height, 4, x, y);
        break;
    }
    rgba_uchar_to_float(out, cout);
    if (linear == false)
    {
        out[0] = color_srgb_to_scene_linear(out[0]);
        out[1] = color_srgb_to_scene_linear(out[1]);
        out[2] = color_srgb_to_scene_linear(out[2]);
    }
}

template<>
void    PostprocessImage<half>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_half((const half*)tex_img.data(), out, width, height, 1, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_half((const half*)tex_img.data(), out, width, height, 1, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_half((const half*)tex_img.data(), out, width, height, 1, x, y);
        break;
    }
    if (linear == false)
        out[0] = color_srgb_to_scene_linear(out[0]);
    out[1] = out[2] = 0.f;
    out[3] = 1.f;
}

template<>
void    PostprocessImage<half4>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_half((const half*)tex_img.data(), out, width, height, 4, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_half((const half*)tex_img.data(), out, width, height, 4, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_half((const half*)tex_img.data(), out, width, height, 4, x, y);
        break;
    }
    if (linear == false)
    {
        out[0] = color_srgb_to_scene_linear(out[0]);
        out[1] = color_srgb_to_scene_linear(out[1]);
        out[2] = color_srgb_to_scene_linear(out[2]);
    }
}

template<>
void    PostprocessImage<float>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_fl((const float*)tex_img.data(), out, width, height, 1, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_fl((const float*)tex_img.data(), out, width, height, 1, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_fl((const float*)tex_img.data(), out, width, height, 1, x, y);
        break;
    }
    if (linear == false)
        out[0] = color_srgb_to_scene_linear(out[0]);
    out[1] = out[2] = 0.f;
    out[3] = 1.f;
}

template<>
void    PostprocessImage<float4>::sample(float out[4], float x, float y, PixelSampler sampler) const
{
    switch (sampler)
    {
    case COM_PS_BICUBIC:
        BLI_bicubic_interpolation_fl((const float*)tex_img.data(), out, width, height, 4, x, y);
        break;
    case COM_PS_BILINEAR:
        BLI_bilinear_interpolation_fl((const float*)tex_img.data(), out, width, height, 4, x, y);
        break;
    case COM_PS_NEAREST:
    default:
        BLI_nearest_interpolation_fl((const float*)tex_img.data(), out, width, height, 4, x, y);
        break;
    }
    if (linear == false)
    {
        out[0] = color_srgb_to_scene_linear(out[0]);
        out[1] = color_srgb_to_scene_linear(out[1]);
        out[2] = color_srgb_to_scene_linear(out[2]);
    }
}

CCL_NAMESPACE_END