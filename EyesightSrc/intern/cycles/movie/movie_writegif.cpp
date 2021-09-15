#ifdef WITH_GIF

#include "movie/movie_writegif.h"
#include "gif_lib.h"
#include "util/util_aligned_malloc.h"
#include "util/util_logging.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_path_util.h"

CCL_NAMESPACE_BEGIN

struct GifMovie
{
    GifFileType* gif_file_type;
};


int movie_gif_start(void *context_v, MovieConfig& config, const char *suffix)
{
    GifMovie *gif = static_cast<GifMovie*> (context_v);
    if (gif == nullptr)
        return 0;
    if (gif->gif_file_type != nullptr)
        return 0;

    int x, y;
    char name[1024];
    double framerate;

    movie_gif_filepath_get(name, config, suffix);

    x = config.rectx;
    y = config.recty;

    framerate = (double)config.frs_sec / (double)config.frs_sec_base;


    int iError = 0;
    gif->gif_file_type = EGifOpenFileName(name, false, &iError);
    if (gif->gif_file_type == nullptr)
        return 0;

    EGifSetGifVersion(gif->gif_file_type, false);

    EGifPutScreenDesc(gif->gif_file_type, x, y, 8, 0, nullptr);

    LOG(INFO) << "Created gif: " << " : " << name;
    return 1;
}

void movie_gif_end(void *context_v)
{
    GifMovie *gif = static_cast<GifMovie*> (context_v);

    if (gif == NULL) return;

    if (gif->gif_file_type != nullptr)
    {
        int iErrorCode = 0;
        EGifCloseFile(gif->gif_file_type, &iErrorCode);
        gif->gif_file_type = nullptr;
    }
}

int movie_gif_append(void *context_v, MovieConfig& config, int frame, int *pixels, const char* suffix)
{
    GifMovie *gif = static_cast<GifMovie*> (context_v);

    if (gif == nullptr )
        return 0;
    if (gif->gif_file_type == nullptr)
        return 0;

    GifByteType* pR = (GifByteType*)util_malloc(config.rectx * config.recty * sizeof(GifByteType), "RedInput");
    GifByteType* pG = (GifByteType*)util_malloc(config.rectx * config.recty * sizeof(GifByteType), "GreenInput");
    GifByteType* pB = (GifByteType*)util_malloc(config.rectx * config.recty * sizeof(GifByteType), "BlueInput");
    GifByteType* pBuffer = (GifByteType*)util_malloc(config.rectx * config.recty * sizeof(GifByteType), "OutputBuffer");
    static GifColorType aColorMap[256];

    /* flip y and convert to abgr */

    const char* cp = ((const char*)pixels) + config.rectx * (config.recty - 1) * 4;
    int iIndex = 0;
    for (int y = 0; y < config.recty; y++, cp -= config.rectx * 8)
    {
        for (int x = 0; x < config.rectx; x++, iIndex++, cp += 4 )
        {
            pR[iIndex] = cp[0];
            pG[iIndex] = cp[1];
            pB[iIndex] = cp[2];
        }
    }
    
    int iColorMapSize = 256;
    if (GifQuantizeBuffer(config.rectx, config.recty, &iColorMapSize, pR, pG, pB, pBuffer, aColorMap) == GIF_ERROR)
    {
        util_free(pR);
        util_free(pG);
        util_free(pB);
        util_free(pBuffer);
        return 0;
    }

    if (iColorMapSize < 256)
    {
        iColorMapSize = 1 <<GifBitSize(iColorMapSize);
    }

    ColorMapObject* pColorMapObject = GifMakeMapObject(iColorMapSize, aColorMap);
    if (pColorMapObject == nullptr)
    {
        util_free(pR);
        util_free(pG);
        util_free(pB);
        util_free(pBuffer);
        return 0;
    }

    EGifPutImageDesc(gif->gif_file_type, 0, 0, config.rectx, config.recty, 0, pColorMapObject);

    GifByteType* pLine = pBuffer;
    for (int y = 0; y < config.recty; y++, pLine += config.rectx)
    {
        EGifPutLine(gif->gif_file_type, pLine, config.rectx);
    }

    GifFreeMapObject(pColorMapObject);
    util_free(pR);
    util_free(pG);
    util_free(pB);
    util_free(pBuffer);

    return 1;
}

void *movie_gif_context_create(void)
{
    GifMovie *gif = (GifMovie*)util_calloc(sizeof(GifMovie), "gifmovie");
    return gif;
}

void movie_gif_context_free(void *context_v)
{
    GifMovie *gif = (GifMovie*)context_v;
    if (gif) {
        util_free(gif);
    }
}

void movie_gif_filepath_get(char* string, const MovieConfig& config, const char *suffix)
{
    //int sfra, efra;

    if (string == NULL) return;

    //sfra = config.sfra;
    //efra = config.efra;

    //strcpy(string, config.pic);
    //BLI_path_abs(string, config.base);

    //BLI_make_existing_file(string);

    //if (config.extension) {
    //    if (!BLI_testextensie(string, ".gif")) {
    //        BLI_path_frame_range(string, sfra, efra, 4);
    //        strcat(string, ".gif");
    //    }
    //}
    //else {
    //    if (BLI_path_frame_check_chars(string)) {
    //        BLI_path_frame_range(string, sfra, efra, 4);
    //    }
    //}

    BLI_path_suffix(string, FILE_MAX, suffix, "");
}


CCL_NAMESPACE_END

#endif /*WITH_GIF*/