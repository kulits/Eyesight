

/** \file blender/blenkernel/intern/writeavi.c
 *  \ingroup bke
 */


#include <string.h>

//#include "BLI_blenlib.h"
#include "util/util_aligned_malloc.h"
#include "util/util_logging.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_path_util.h"
#include "util/util_image.h"
//#include "BKE_global.h"
//#include "BKE_main.h"
//#include "BKE_report.h"
#include "movie/movie_writeavi.h"

#ifdef WITH_AVI
#  include "movie/movie_avi.h"
#endif  /* WITH_AVI */

//#ifdef WITH_QUICKTIME
//#  include "movie/movie_quicktime_export.h"
//#endif

#ifdef WITH_FFMPEG
#  include "movie/movie_writeffmpeg.h"
#endif

#ifdef WITH_GIF
#  include "movie/movie_writegif.h"
#endif

//#ifdef WITH_FRAMESERVER
//#  include "movie/movie_writeframeserver.h"
//#endif
extern "C" {
#include <libavcodec/avcodec.h>
}




CCL_NAMESPACE_BEGIN

//FFMpegCodecData::FFMpegCodecData()
//{
//    int codec = AV_CODEC_ID_NONE;
//    codec_tag = 0;
//    //int audio_codec;
//    video_bitrate = 0;
//    //int audio_bitrate;
//    //int audio_mixrate;
//    //int audio_channels;
//    //int audio_pad;
//    //float audio_volume;
//    gop_size = 0;
//    max_b_frames = 0;
//    flags = 0;
//    constant_rate_factor = 0;
//    ffmpeg_preset = 0;
//
//    rc_min_rate = 0;
//    rc_max_rate = 0;
//    rc_buffer_size = 0;
//    mux_packet_size = 0;
//    mux_rate = 0;
//    //int pad1;
//
//    //IDPPropertyMap  mapProperty;
//   
//}

MovieConfig::MovieConfig()
{
    rectx = 0;
    recty = 0;
    //xsch = 0;
    //ysch = 0;
    xasp = 1.f;
    yasp = 1.f;

    //RenderData
    //sfra = 0;
    //efra = 0;
    num_frames = 0;
    frs_sec = 0;
    frs_sec_base = 0.f;
    //base[0] = 0;
    //pic[0] = 0;
    //strPath
    //format

    //FFMpegCodecData ffcodecdata;

    //ImageFormatData
    //imtype = IMAGE_FORMAT_UNDEFINED;
    //quality = 0;

    //UserDef
    //short frameserverport;
}





/* ********************** general blender movie support ***************************** */


static int start_stub(void *UNUSED(context_v))
{ return 0; }

static void end_stub(void *UNUSED(context_v))
{}

static int append_stub(void *UNUSED(context_v), int UNUSED(frame), int* UNUSED(pixels))
{ return 0; }

static void *context_create_stub(const MovieConfig& UNUSED(config))
{ return NULL; }

static void context_free_stub(void *UNUSED(context_v))
{}

#ifdef WITH_AVI
/* callbacks */
static int start_avi(void *context_v, MovieConfig& config, const char *suffix);
static void end_avi(void *context_v);
static int append_avi(void *context_v, MovieConfig& config, int frame, int* pixels, const char *suffix);
static void filepath_avi(char* string, const MovieConfig& config, const char *suffix);
static void *context_create_avi(void);
static void context_free_avi(void *context_v);
#endif  /* WITH_AVI */






bMovieHandle *BKE_movie_handle_get(const MovieConfig& config)
{
	static bMovieHandle mh = {NULL};
	/* stub callbacks in case none of the movie formats is supported */
	mh.start_movie = start_stub;
	mh.append_movie = append_stub;
	mh.end_movie = end_stub;
	mh.get_movie_path = NULL;
	mh.context_create = context_create_stub;
	mh.context_free = context_free_stub;

//	/* set the default handle, as builtin */

//
//	/* do the platform specific handles */
//#ifdef WITH_QUICKTIME
//    if (imtype ==  IMAGE_MOVIE_FORMAT_QUICKTIME) {
//		mh.start_movie = start_qt;
//		mh.append_movie = append_qt;
//		mh.end_movie = end_qt;
//		mh.get_movie_path = filepath_qt;
//		mh.context_create = context_create_qt;
//		mh.context_free = context_free_qt;
//	}
//#endif

    bool bSet = false;

#ifdef WITH_FFMPEG
    {
		mh.start_movie = BKE_ffmpeg_start;
		mh.append_movie = BKE_ffmpeg_append;
		mh.end_movie = BKE_ffmpeg_end;
		mh.get_movie_path = BKE_ffmpeg_filepath_get;
		mh.context_create = BKE_ffmpeg_context_create;
		mh.context_free = BKE_ffmpeg_context_free;
        bSet = true;
	}
#endif

#ifdef WITH_GIF
    if (bSet == false && config.format.container == ustring("gif"))
    {
        mh.start_movie = movie_gif_start;
        mh.append_movie = movie_gif_append;
        mh.end_movie = movie_gif_end;
        mh.get_movie_path = movie_gif_filepath_get;
        mh.context_create = movie_gif_context_create;
        mh.context_free = movie_gif_context_free;
        bSet = true;
    }
#endif WITH_GIF

#ifdef WITH_AVI
    //if (ELEM(imtype, IMAGE_MOVIE_FORMAT_AVIRAW, IMAGE_MOVIE_FORMAT_AVIJPEG))
    if (bSet == false && config.format.container == ustring("gif")
        && ( config.format.encoder==ustring("rawvideo") || config.format.encoder==ustring("mjpeg")) )
    {
        mh.start_movie = start_avi;
        mh.append_movie = append_avi;
        mh.end_movie = end_avi;
        mh.get_movie_path = filepath_avi;
        mh.context_create = context_create_avi;
        mh.context_free = context_free_avi;
        bSet = true;
    }
#endif


//#ifdef WITH_FRAMESERVER
//    if (imtype == IMAGE_MOVIE_FORMAT_FRAMESERVER) {
//		mh.start_movie = BKE_frameserver_start;
//		mh.append_movie = BKE_frameserver_append;
//		mh.end_movie = BKE_frameserver_end;
//		mh.context_create = BKE_frameserver_context_create;
//		mh.context_free = BKE_frameserver_context_free;
//	}
//#endif

	/* in case all above are disabled */

    return (bSet == true) ? &mh : nullptr;
}

/* ****************************************************************** */


#ifdef WITH_AVI

static void filepath_avi(char* string, const MovieConfig& config, const char *suffix)
{
	//int sfra, efra;

    if (string == NULL) return;

    //sfra = config.sfra;
    //efra = config.efra;

    strcpy(string, config.pic);
	BLI_path_abs(string, config.base);

	BLI_make_existing_file(string);

	//if (config.extension) {
	//	if (!BLI_testextensie(string, ".avi")) {
	//		BLI_path_frame_range(string, sfra, efra, 4);
	//		strcat(string, ".avi");
	//	}
	//}
	//else {
	//	if (BLI_path_frame_check_chars(string)) {
	//		BLI_path_frame_range(string, sfra, efra, 4);
	//	}
	//}

	BLI_path_suffix(string, FILE_MAX, suffix, "");
}

static int start_avi(void *context_v, MovieConfig& config, const char *suffix)
{
    AviMovie *avi = static_cast<AviMovie*> (context_v);
    if (avi == NULL)
        return 0;

	int x, y;
	char name[1024];
	AviFormat format;
	int quality;
	double framerate;

    filepath_avi(name, config, suffix);

    x = config.rectx;
    y = config.recty;

    quality = config.quality;
    framerate = (double)config.frs_sec / (double)config.frs_sec_base;

    if (config.ffcodecdata.codec == AV_CODEC_ID_RAWVIDEO)
        format = AVI_FORMAT_AVI_RGB;
	else 
        format = AVI_FORMAT_MJPEG;

	if (AVI_open_compress(name, avi, 1, format) != AVI_ERROR_NONE) {
        LOG(ERROR) << "Cannot open or start AVI movie file" << " : " << name;
		return 0;
	}
			
	AVI_set_compress_option(avi, AVI_OPTION_TYPE_MAIN, 0, AVI_OPTION_WIDTH, &x);
	AVI_set_compress_option(avi, AVI_OPTION_TYPE_MAIN, 0, AVI_OPTION_HEIGHT, &y);
	AVI_set_compress_option(avi, AVI_OPTION_TYPE_MAIN, 0, AVI_OPTION_QUALITY, &quality);
	AVI_set_compress_option(avi, AVI_OPTION_TYPE_MAIN, 0, AVI_OPTION_FRAMERATE, &framerate);

	avi->interlace = 0;
	avi->odd_fields = 0;
/*  avi->interlace = rd->mode & R_FIELDS; */
/*  avi->odd_fields = (rd->mode & R_ODDFIELD) ? 1 : 0; */
	
    LOG(INFO) << "Created avi: " << " : " << name;
	return 1;
}

static int append_avi(void *context_v, MovieConfig& config, int frame, int *pixels
                    , const char *UNUSED(suffix))
{
	unsigned int *rt1, *rt2, *rectot;
	int x, y;
	char *cp, rt;
    AviMovie *avi = static_cast<AviMovie*> (context_v);
	
	if (avi == NULL)
		return 0;

	/* note that libavi free's the buffer... stupid interface - zr */
    rectot = (unsigned*) util_malloc(config.rectx * config.recty * sizeof(int), "rectot");
	rt1 = rectot;
	rt2 = (unsigned int *)pixels + (config.recty - 1) * config.rectx;
	/* flip y and convert to abgr */
	for (y = 0; y < config.recty; y++, rt1 += config.rectx, rt2 -= config.rectx) {
		memcpy(rt1, rt2, config.rectx * sizeof(int));
		
		cp = (char *)rt1;
		for (x = config.rectx; x > 0; x--) {
			rt = cp[0];
			cp[0] = cp[3];
			cp[3] = rt;
			rt = cp[1];
			cp[1] = cp[2];
			cp[2] = rt;
			cp += 4;
		}
	}
	
	AVI_write_frame(avi, frame, AVI_FORMAT_RGB32, rectot, config.rectx * config.recty * 4);
//	printf("added frame %3d (frame %3d in avi): ", frame, frame-start_frame);
    LOG(INFO) << "added frame " << frame << " of frames" << config.num_frames;
	return 1;
}

static void end_avi(void *context_v)
{
    AviMovie *avi = static_cast<AviMovie*> (context_v);

	if (avi == NULL) return;

	AVI_close_compress(avi);
}

static void *context_create_avi(void)
{
    AviMovie *avi = (AviMovie*) util_calloc(sizeof(AviMovie), "avimovie");
	return avi;
}

static void context_free_avi(void *context_v)
{
	AviMovie *avi = (AviMovie*) context_v;
	if (avi) {
		util_free(avi);
	}
}

#endif  /* WITH_AVI */

/* similar to BKE_image_path_from_imformat() */
void BKE_movie_filepath_get(char *string, const MovieConfig& config)
{
    bMovieHandle *mh = BKE_movie_handle_get(config);
	if (mh && mh->get_movie_path) {
        mh->get_movie_path(string, config);
	}
	else {
		string[0] = '\0';
	}
}


void        movie_init()
{
#ifdef WITH_FFMPEG
    IMB_ffmpeg_init();
#endif //WITH_FFMPEG
}

ustring     movie_guess_format(const char* pszExt)
{
    if (pszExt == nullptr || pszExt[0] == 0)
        return ustring();
#ifdef WITH_FFMPEG
    return movie_ffmpeg_guess_format(pszExt);
#else //
    return ustring();
#endif //WITH_FFMPEG
}

ustring     movie_guess_codec(ustring uFormat, const char* pszExt)
{
    if (uFormat.empty() == true)
        return ustring();
    if (pszExt == nullptr || pszExt[0] == 0)
        return ustring();
#ifdef WITH_FFMPEG
    return movie_ffmpeg_guess_codec(uFormat, pszExt);
#else //
    return ustring();
#endif //WITH_FFMPEG
}



bool        movie_check_format_supported(ustring uFormat)
{
    if (uFormat.empty() == true)
        return false;
#ifdef WITH_FFMPEG
    return movie_ffmpeg_check_format_supported(uFormat);
#else //
    return ustring();
#endif //WITH_FFMPEG
}


bool        movie_check_format_codec_compatible(ustring uFormat, ustring uCodec)
{
    if (uFormat.empty() == true || uCodec.empty() == true)
        return false;
#ifdef WITH_FFMPEG
    return movie_ffmpeg_check_format_codec_compatible(uFormat, uCodec);
#else //
    return ustring();
#endif //WITH_FFMPEG
}


bool        movie_check_codec_pixelformat_compatible(ustring uCodec, ustring uPixelFormat)
{
    if (uCodec.empty() == true)
        return false;
    if (uPixelFormat.empty() == true)
        return true;
#ifdef WITH_FFMPEG
    return movie_ffmpeg_check_codec_pixelformat_compatible(uCodec, uPixelFormat);
#else //
    return false;
#endif //WITH_FFMPEG
}


CCL_NAMESPACE_END