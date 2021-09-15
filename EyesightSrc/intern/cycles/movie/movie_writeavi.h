

#ifndef __MOVIE_WRITEAVI_H__
#define __MOVIE_WRITEAVI_H__

#include <map>
#include "util/util_bli_listbase.h"
#include "util/util_string.h"
#include "movie/movie_format.h"


CCL_NAMESPACE_BEGIN

#define L_ENDIAN    1
#define B_ENDIAN    0

#ifdef __BIG_ENDIAN__
#  define ENDIAN_ORDER B_ENDIAN
#else
#  define ENDIAN_ORDER L_ENDIAN
#endif

//
//enum FFMpegCrf {
//    FFM_CRF_NONE = -1,
//    FFM_CRF_LOSSLESS = 0,
//    FFM_CRF_PERC_LOSSLESS = 17,
//    FFM_CRF_HIGH = 20,
//    FFM_CRF_MEDIUM = 23,
//    FFM_CRF_LOW = 26,
//    FFM_CRF_VERYLOW = 29,
//    FFM_CRF_LOWEST = 32,
//};

//enum FFMpegPreset {
//    FFM_PRESET_NONE,
//    FFM_PRESET_ULTRAFAST,
//    FFM_PRESET_SUPERFAST,
//    FFM_PRESET_VERYFAST,
//    FFM_PRESET_FASTER,
//    FFM_PRESET_FAST,
//    FFM_PRESET_MEDIUM,
//    FFM_PRESET_SLOW,
//    FFM_PRESET_SLOWER,
//    FFM_PRESET_VERYSLOW,
//};

//enum {
//    FFMPEG_MPEG1 = 0,
//    FFMPEG_MPEG2 = 1,
//    FFMPEG_MPEG4 = 2,
//    FFMPEG_AVI = 3,
//    FFMPEG_MOV = 4,
//    FFMPEG_DV = 5,
//    FFMPEG_H264 = 6,
//    FFMPEG_XVID = 7,
//    FFMPEG_FLV = 8,
//    FFMPEG_MKV = 9,
//    FFMPEG_OGG = 10,
//    FFMPEG_INVALID = 11,
//};

//enum {
//    FFMPEG_PRESET_NONE = 0,
//    FFMPEG_PRESET_DVD = 1,
//    FFMPEG_PRESET_SVCD = 2,
//    FFMPEG_PRESET_VCD = 3,
//    FFMPEG_PRESET_DV = 4,
//    FFMPEG_PRESET_H264 = 5,
//    FFMPEG_PRESET_THEORA = 6,
//    FFMPEG_PRESET_XVID = 7,
//};

//enum {
//#ifdef DNA_DEPRECATED
//    FFMPEG_MULTIPLEX_AUDIO = 1,  /* deprecated, you can choose none as audiocodec now */
//#endif
//    FFMPEG_AUTOSPLIT_OUTPUT = 2,
//    FFMPEG_LOSSLESS_OUTPUT = 4,
//    FFMPEG_USE_MAX_B_FRAMES = (1 << 3),
//};

//#define MAX_IDPROP_NAME 64

//struct IDProperty
//{
//    //struct IDProperty *next, *prev;
//    char type;
//    short flag;
//    char name[MAX_IDPROP_NAME];  /* MAX_IDPROP_NAME */
//
//    union
//    {
//        int int_value;
//        float float_value;
//        double double_value;
//    };
//    std::string str_value;
//
//    IDProperty();
//    IDProperty(IDProperty&& rhs_);
//    IDProperty& operator=(IDProperty&& rhs_);
//};

//typedef std::map<std::string, IDProperty> IDPPropertyMap;



//struct FFMpegCodecData 
//{
//    //int type;
//    //int codec;
//    //unsigned codec_tag;
//    //int audio_codec;
//    //int video_bitrate;
//    //int audio_bitrate;
//    //int audio_mixrate;
//    //int audio_channels;
//    //int audio_pad;
//    //float audio_volume;
//    //int gop_size;
//    //int max_b_frames; /* only used if FFMPEG_USE_MAX_B_FRAMES flag is set. */
//    //int flags;
//    //int constant_rate_factor;
//    //int ffmpeg_preset; /* see FFMpegPreset */
//
//
//    int rc_min_rate;
//    int rc_max_rate;
//    int rc_buffer_size;
//    int mux_packet_size;
//    int mux_rate;
//    //int pad1;
//
//    //IDPPropertyMap  mapProperty;
//
//    FFMpegCodecData();
//};

enum EImageFormat;

struct MovieConfig
{
    int rectx;
    int recty;
    //int xsch;
    //int ysch;
    float xasp;
    float yasp;

//RenderData
    //int sfra;
    //int efra;
    int num_frames;
    int frs_sec;
    float frs_sec_base;

    std::string strPath;
    MovieFormat format;

    //bool extension;
    //FFMpegCodecData ffcodecdata;

//ImageFormatData
    //EImageFormat imtype;
    //char quality;

//UserDef
    //short frameserverport;

    MovieConfig();
};

struct bMovieHandle 
{
	int (*start_movie)(void *context_v);
    int(*append_movie)(void *context_v, int frame, int *pixels);
	void (*end_movie)(void *context_v);
    void(*get_movie_path)(char* string, const MovieConfig& config); /* optional */
    void *(*context_create)(const MovieConfig& config);
	void (*context_free)(void *context_v);
};

bMovieHandle *BKE_movie_handle_get(const MovieConfig& config);
void BKE_movie_filepath_get(char *string, const MovieConfig& config);
//void BKE_context_create(bMovieHandle *mh);

void *imb_alloc_pixels(unsigned int x,
    unsigned int y,
    unsigned int channels,
    size_t typesize,
    const char *name);


void        movie_init();


ustring     movie_guess_format(const char* pszExt);
ustring     movie_guess_codec(ustring uFormat, const char* pszExt);
bool        movie_check_format_supported(ustring uFormat);
bool        movie_check_format_codec_compatible(ustring uFormat, ustring uCodec);
bool        movie_check_codec_pixelformat_compatible(ustring uCodec, ustring uPixelFormat);

CCL_NAMESPACE_END

#endif

