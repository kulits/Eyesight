#include "util/util_image.h"
#include "util/util_bli_utildefines.h"


CCL_NAMESPACE_BEGIN


struct ImageSubFormat
{
    unsigned        m_uSubFormat;
    const char*     m_pszExt;
};

static const ImageSubFormat s_aTarga[] = { { 0, ".tga" } };
static const ImageSubFormat s_aIris[] = { { 0, ".rgb" }, { 0, ".sgi" }, { 1, ".rgba" } };
static const ImageSubFormat s_aJpeg90[] = { { 0, ".jpg" }, { 0, ".jpeg" } };
static const ImageSubFormat s_aPng[] = { { 0, ".png" } };
static const ImageSubFormat s_aBmp[] = { { 0, ".bmp" } };
static const ImageSubFormat s_aRadhdr[] = { { 0, ".hdr" } };
static const ImageSubFormat s_aTiff[] = { { 0, ".tif" }, { 0, ".tiff" } };
static const ImageSubFormat s_aExr[] = { { 0, ".exr" } };
static const ImageSubFormat s_aCineon[] = { { 0, ".cin" } };
static const ImageSubFormat s_aDpx[] = { { 0, ".dpx" } };
static const ImageSubFormat s_aDds[] = { { 0, ".dds" } };
static const ImageSubFormat s_aJp2[] = { { 0, ".jp2" }, { 1, ".j2k" } };

static const ImageSubFormat s_aGif[] = { { 0, ".gif" } };

struct ImageExts
{
    EImageFormat    m_eImageFormat;
    const ImageSubFormat* m_aImageSubFormat;
    size_t          m_szNumSubFormat;
    bool            m_bImage;
    bool            m_bMovie;
};

#define IMAGE_SUBFORMAT(a)   (a), ARRAY_SIZE(a)


static const ImageExts s_aImageExts[] =
{
    { IMAGE_FORMAT_TARGA, IMAGE_SUBFORMAT(s_aTarga), true, false },
    { IMAGE_FORMAT_IRIS, IMAGE_SUBFORMAT(s_aIris), true, false },
    { IMAGE_FORMAT_JPEG90, IMAGE_SUBFORMAT(s_aJpeg90), true, false },
    { IMAGE_FORMAT_PNG, IMAGE_SUBFORMAT(s_aPng), true, false },
    { IMAGE_FORMAT_BMP, IMAGE_SUBFORMAT(s_aBmp), true, false },
    { IMAGE_FORMAT_RADHDR, IMAGE_SUBFORMAT(s_aRadhdr), true, false },
    { IMAGE_FORMAT_TIFF, IMAGE_SUBFORMAT(s_aTiff), true, false },
    { IMAGE_FORMAT_OPENEXR, IMAGE_SUBFORMAT(s_aExr), true, false },
    { IMAGE_FORMAT_CINEON, IMAGE_SUBFORMAT(s_aCineon), true, false },
    { IMAGE_FORMAT_DPX, IMAGE_SUBFORMAT(s_aDpx), true, false },
    { IMAGE_FORMAT_DDS, IMAGE_SUBFORMAT(s_aDds), true, false },
    { IMAGE_FORMAT_JP2, IMAGE_SUBFORMAT(s_aJp2), true, false },

    { IMAGE_FORMAT_GIF, IMAGE_SUBFORMAT(s_aGif), true, true },
};


const char*     util_image_ext_from_format(EImageFormat eFormat, unsigned uSubFormat)
{
    if (false == (eFormat >= EImageFormat(0) && eFormat < IMAGE_FORMAT_NUM_TYPES))
        return nullptr;
    if (eFormat == IMAGE_FORMAT_UNDEFINED)
        return nullptr;

    for (size_t szExt = 0; szExt < ARRAY_SIZE(s_aImageExts); szExt++)
    {
        const ImageExts& iexts = s_aImageExts[szExt];
        if (iexts.m_eImageFormat == eFormat)
        {
            if (iexts.m_aImageSubFormat != nullptr && iexts.m_szNumSubFormat != 0)
            {
                for (size_t szSub = 0; szSub < iexts.m_szNumSubFormat; szSub++)
                {
                    if (iexts.m_aImageSubFormat[szSub].m_uSubFormat == uSubFormat )
                    {
                        return iexts.m_aImageSubFormat[szSub].m_pszExt;
                    }
                }
            }
        }
    }
    return nullptr;
}

EImageFormat    util_image_format_from_ext(const char* ext, unsigned& uSub )
{
    if (ext == nullptr || ext[0] == 0)
        return IMAGE_FORMAT_UNDEFINED;


    for (size_t szExt = 0; szExt < ARRAY_SIZE(s_aImageExts); szExt++)
    {
        const ImageExts& iexts = s_aImageExts[szExt];
        if (iexts.m_aImageSubFormat != nullptr && iexts.m_szNumSubFormat != 0)
        {
            for (size_t szSub = 0; szSub < iexts.m_szNumSubFormat; szSub++)
            {
                if (strcmp(iexts.m_aImageSubFormat[szSub].m_pszExt, ext) == 0)
                {
                    uSub = iexts.m_aImageSubFormat[szSub].m_uSubFormat;
                    return iexts.m_eImageFormat;
                }
            }
        }
    }

    return IMAGE_FORMAT_UNDEFINED;
}


bool            util_image_format_is_image(EImageFormat eFormat)
{
    if (false == (eFormat >= EImageFormat(0) && eFormat < IMAGE_FORMAT_NUM_TYPES))
        return false;
    if (eFormat == IMAGE_FORMAT_UNDEFINED)
        return false;

    for (size_t szExt = 0; szExt < ARRAY_SIZE(s_aImageExts); szExt++)
    {
        const ImageExts& iexts = s_aImageExts[szExt];
        if (iexts.m_eImageFormat == eFormat)
            return iexts.m_bImage;
    }

    return false;
}

CCL_NAMESPACE_END