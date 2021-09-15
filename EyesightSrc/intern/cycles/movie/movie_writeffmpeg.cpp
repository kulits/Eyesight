

/** \file blender/blenkernel/intern/writeffmpeg.c
 *  \ingroup bke
 */

#ifdef WITH_FFMPEG

#include <string.h>
#include <stdio.h>
#include <map>
#include <stdlib.h>
#include <boost/filesystem.hpp>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavdevice/avdevice.h>
#include <libavformat/avformat.h>
//#include <libavutil/imgutils.h>
#include <libavutil/log.h>
#include <libavutil/rational.h>
#include <libavutil/samplefmt.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
#include "ffmpeg_compat.h"
}

//#include "MEM_guardedalloc.h"
#include "util/util_aligned_malloc.h"
#include "util/util_logging.h"
#include "util/util_bli_string.h"
#include "util/util_bli_path_util.h"
#include "util/util_foreach.h"

//#include "DNA_scene_types.h"

//#include "BLI_blenlib.h"

//#include "BLI_utildefines.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_listbase.h"
#include "util/util_path.h"

#include "util/util_image.h"

//#include "BKE_global.h"
//#include "BKE_idprop.h"
//#include "BKE_main.h"
//#include "BKE_report.h"
//#include "BKE_sound.h"
//#include "BKE_writeffmpeg.h"
#include "movie/movie_writeffmpeg.h"

//#include "IMB_imbuf.h"

namespace fs = boost::filesystem;

CCL_NAMESPACE_BEGIN


static char ffmpeg_last_error[1024];

static void ffmpeg_log_callback(void *ptr, int level, const char *format, va_list arg)
{
    if (ELEM(level, AV_LOG_FATAL, AV_LOG_ERROR)) {
        size_t n;
        va_list args_cpy;

        va_copy(args_cpy, arg);
        n = BLI_vsnprintf(ffmpeg_last_error, sizeof(ffmpeg_last_error), format, args_cpy);
        va_end(args_cpy);

        /* strip trailing \n */
        ffmpeg_last_error[n - 1] = '\0';
    }

    //if (G.debug & G_DEBUG_FFMPEG) {
    //    /* call default logger to print all message to console */
    //    av_log_default_callback(ptr, level, format, arg);
    //}
}

void IMB_ffmpeg_init(void)
{
    av_register_all();
    avdevice_register_all();

    ffmpeg_last_error[0] = '\0';

    //if (G.debug & G_DEBUG_FFMPEG)
    //    av_log_set_level(AV_LOG_DEBUG);

    /* set own callback which could store last error to report to UI */
    av_log_set_callback(ffmpeg_log_callback);
}


const char *IMB_ffmpeg_last_error(void)
{
    return ffmpeg_last_error;
}


//enum {
//    IDP_STRING,
//    IDP_INT,
//    IDP_FLOAT,
//    IDP_DOUBLE,
//    IDP_NUMTYPES
//};
//
//#define IDP_Int(prop)                     ((prop)->int_value)
///* C11 const correctness for casts */
//#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
//#  define IDP_Float(prop)  _Generic((prop), \
//	IDProperty *:             ((prop)->float_value), \
//	const IDProperty *:       (*(prop)->float_value))
//#  define IDP_Double(prop)  _Generic((prop), \
//	IDProperty *:             ((prop)->double_value), \
//	const IDProperty *:         ((prop)->double_value))
//#  define IDP_String(prop)  _Generic((prop), \
//	IDProperty *:             ((prop)->str_value), \
//	const IDProperty *:         ((prop)->str_value))
//#else
//#  define IDP_Float(prop)        ((prop)->float_value)
//#  define IDP_Double(prop)      ((prop)->double_value)
//#  define IDP_String(prop)      ((prop)->str_value)
//#endif
//
//
///* generic blender movie support, could move to own module */
//
//
//IDProperty::IDProperty()
//    : type(IDP_STRING)
//    , flag(0)
//{
//    name[0] = 0;
//}
//
//IDProperty::IDProperty(IDProperty&& rhs_)
//    : str_value(std::move(rhs_.str_value))
//{
//    type = rhs_.type;
//    flag = rhs_.flag;
//    strcpy(name, rhs_.name);
//    switch (type)
//    {
//    case IDP_INT:
//        int_value = rhs_.int_value;
//        break;
//    case IDP_FLOAT:
//        float_value = rhs_.float_value;
//        break;
//    case IDP_DOUBLE:
//        double_value = rhs_.double_value;
//        break;
//    default:
//        break;
//    }
//}
//
//IDProperty& IDProperty::operator = (IDProperty&& rhs_)
//{
//    if (this != &rhs_)
//    {
//        type = rhs_.type;
//        flag = rhs_.flag;
//        strcpy(name, rhs_.name);
//        str_value.swap(rhs_.str_value);
//        switch (type)
//        {
//        case IDP_INT:
//            int_value = rhs_.int_value;
//            break;
//        case IDP_FLOAT:
//            float_value = rhs_.float_value;
//            break;
//        case IDP_DOUBLE:
//            double_value = rhs_.double_value;
//            break;
//        default:
//            break;
//        }
//    }
//    return *this;
//}
//
//union IDPropertyTemplate 
//{
//    int i;
//    float f;
//    double d;
//    struct
//    {
//        const char *str;
//        int len;
//    } string;
//};
//
//void IDP_Set(IDProperty* prop, const char type, const IDPropertyTemplate *val, const char *name)
//{
//    prop->type = type;
//    BLI_strncpy(prop->name, name, MAX_IDPROP_NAME);
//
//    switch (type)
//    {
//    case IDP_INT:
//        IDP_Int(prop) = val->i;
//        break;
//    case IDP_FLOAT:
//        IDP_Float(prop) = val->f;
//        break;
//    case IDP_DOUBLE:
//        IDP_Double(prop) = val->d;
//        break;
//    case IDP_STRING:
//        {
//            if (val->string.str == nullptr || val->string.len == 0)
//            {
//                prop->str_value.clear();
//            }
//            else
//            {
//                prop->str_value.assign(val->string.str, val->string.len);
//            }
//        }
//        break;
//    }
//}

//IDProperty *IDP_GetPropertyFromGroup(IDProperty *prop, const char *name)
//{
//    BLI_assert(prop->type == IDP_GROUP);
//
//    return (IDProperty *)BLI_findstring(&prop->data.group, name, offsetof(IDProperty, name));
//}

struct FFMpegContext
{
    //EImageFormat ffmpeg_type;
    MovieConfig config;

    AVCodecID  ffmpeg_video_codec;
	//int     ffmpeg_codec;
    unsigned ffmpeg_codec_tag;
    AVPixelFormat ffmpeg_pixel_format;

	//int ffmpeg_audio_codec;
	//int ffmpeg_video_bitrate;
	////int ffmpeg_audio_bitrate;
	//int ffmpeg_gop_size;
	//int ffmpeg_max_b_frames;
	//int ffmpeg_autosplit;
	int ffmpeg_autosplit_count;
	//bool ffmpeg_preview;

	//int ffmpeg_crf;  /* set to 0 to not use CRF mode; we have another flag for lossless anyway. */
	//int ffmpeg_preset; /* see FFMpegPreset */

	AVFormatContext *outfile;
	AVStream *video_stream;
	//AVStream *audio_stream;
	AVFrame *current_frame;
	struct SwsContext *img_convert_ctx;

	//uint8_t *audio_input_buffer;
	//uint8_t *audio_deinterleave_buffer;
	//int audio_input_samples;
//#ifndef FFMPEG_HAVE_ENCODE_AUDIO2
	//uint8_t *audio_output_buffer;
	//int audio_outbuf_size;
//#endif
	//double audio_time;
	//bool audio_deinterleave;
	//int audio_sample_size;

    FFMpegContext()
    {
        //ffmpeg_type = 0;
        //ffmpeg_codec = 0;
        ffmpeg_video_codec = AV_CODEC_ID_NONE;
        ffmpeg_codec_tag = 0;
        ffmpeg_pixel_format = AV_PIX_FMT_NONE;

        //ffmpeg_video_bitrate = 0;
        //ffmpeg_gop_size = 0;
        //ffmpeg_max_b_frames = 0;
        //ffmpeg_autosplit = 0;
        ffmpeg_autosplit_count = 0;
        //ffmpeg_crf = 0;
        //ffmpeg_preset = 0;

        outfile = nullptr;
        video_stream = nullptr;
        current_frame = nullptr;
        img_convert_ctx = nullptr;
    }
};

#define FFMPEG_AUTOSPLIT_SIZE 2000000000

#define PRINT if (G.debug & G_DEBUG_FFMPEG) printf

static void ffmpeg_dict_set_int(AVDictionary **dict, const char *key, int value);
static void ffmpeg_dict_set_float(AVDictionary **dict, const char *key, float value);
//static void ffmpeg_set_expert_options(MovieConfig& config);
static void ffmpeg_filepath_get(FFMpegContext* context, const MovieConfig& config, char *string, bool bForce = false);

/* Delete a picture buffer */

static void delete_picture(AVFrame *f)
{
	if (f) {
		if (f->data[0]) util_free(f->data[0]);
		av_free(f);
	}
}

//static int request_float_audio_buffer(int codec_id)
//{
//	/* If any of these codecs, we prefer the float sample format (if supported) */
//	return codec_id == AV_CODEC_ID_AAC || codec_id == AV_CODEC_ID_AC3 || codec_id == AV_CODEC_ID_VORBIS;
//}

/* Allocate a temporary frame */
static AVFrame *alloc_picture(int pix_fmt, int width, int height)
{
	AVFrame *f;
	uint8_t *buf;
	int size;
	
	/* allocate space for the struct */
	f = av_frame_alloc();
	if (!f) return NULL;
	size = avpicture_get_size((AVPixelFormat) pix_fmt, width, height);
	/* allocate the actual picture buffer */
    buf = (uint8_t*) util_malloc(size, "AVFrame buffer");
	if (!buf) {
		free(f);
		return NULL;
	}
    avpicture_fill((AVPicture *)f, buf, (AVPixelFormat)pix_fmt, width, height);
	return f;
}

/* Get the correct file extensions for the requested format,
 * first is always desired guess_format parameter */
//static const char **get_file_extensions(int format)
//{
//	switch (format) {
//		case IMAGE_FORMAT_DV:
//		{
//			static const char *rv[] = { ".dv", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_MPEG1:
//		{
//			static const char *rv[] = { ".mpg", ".mpeg", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_MPEG2:
//		{
//			static const char *rv[] = { ".dvd", ".vob", ".mpg", ".mpeg", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_MPEG4:
//		{
//			static const char *rv[] = { ".mp4", ".mpg", ".mpeg", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_AVI:
//		{
//			static const char *rv[] = { ".avi", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_QUICKTIME:
//		{
//			static const char *rv[] = { ".mov", NULL };
//			return rv;
//		}
//		case FFMPEG_H264:
//		{
//			/* FIXME: avi for now... */
//			static const char *rv[] = { ".avi", NULL };
//			return rv;
//		}
//
//		case FFMPEG_XVID:
//		{
//			/* FIXME: avi for now... */
//			static const char *rv[] = { ".avi", NULL };
//			return rv;
//		}
//		case IMAGE_FORMAT_FLV:
//		{
//			static const char *rv[] = { ".flv", NULL };
//			return rv;
//		}
//		case FFMPEG_MKV:
//		{
//			static const char *rv[] = { ".mkv", NULL };
//			return rv;
//		}
//		case FFMPEG_OGG:
//		{
//			static const char *rv[] = { ".ogv", ".ogg", NULL };
//			return rv;
//		}
//		default:
//			return NULL;
//	}
//}

/* Write a frame to the output file */
static int write_video_frame(FFMpegContext *context, int cfra, AVFrame *frame)
{
	int ret, success = 1;
	AVCodecContext *c = context->video_stream->codec;
	AVPacket packet = { 0 };

	av_init_packet(&packet);

	frame->pts = cfra;

	//if (config.mode & R_FIELDS) {
	//	frame->top_field_first = ((config.mode & R_ODDFIELD) != 0);
	//}

//{{ robobeg: 2018-06-07
	//ret = avcodec_encode_video2(c, &packet, frame, &got_output);
    ret = avcodec_send_frame(c, frame);
    if (ret >= 0)
    {
        ret = avcodec_receive_packet(c, &packet);

        if (ret >= 0) 
        {
            if (packet.pts != AV_NOPTS_VALUE) {
                packet.pts = av_rescale_q(packet.pts, c->time_base, context->video_stream->time_base);
                LOG(INFO) << "Video Frame PTS: " << (int)packet.pts;
            }
            else {
                LOG(INFO) << "Video Frame PTS: not set";
            }
            if (packet.dts != AV_NOPTS_VALUE) {
                packet.dts = av_rescale_q(packet.dts, c->time_base, context->video_stream->time_base);
                LOG(INFO) << "Video Frame DTS: " << (int)packet.dts;
            }
            else {
                LOG(INFO) << "Video Frame DTS: not set";
            }

            packet.stream_index = context->video_stream->index;
            ret = av_interleaved_write_frame(context->outfile, &packet);
            success = (ret == 0);
        }
    }
	else 
    {
		success = 0;
	}

    if (!success)
        LOG(ERROR) << "Error writing frame";

	return success;
}

/* read and encode a frame of audio from the buffer */
static AVFrame *generate_video_frame(FFMpegContext *context, uint8_t *pixels)
{
	uint8_t *rendered_frame;

	AVCodecContext *c = context->video_stream->codec;
	int width = c->width;
	int height = c->height;
	AVFrame *rgb_frame;

	if (c->pix_fmt != AV_PIX_FMT_BGR32) {
		rgb_frame = alloc_picture(AV_PIX_FMT_BGR32, width, height);
		if (!rgb_frame) {
            LOG(ERROR) << "Could not allocate temporary frame";
			return NULL;
		}
	}
	else {
		rgb_frame = context->current_frame;
	}

	rendered_frame = pixels;

	/* Do RGBA-conversion and flipping in one step depending
	 * on CPU-Endianess */

	if (ENDIAN_ORDER == L_ENDIAN) {
		int y;
		for (y = 0; y < height; y++) {
			uint8_t *target = rgb_frame->data[0] + width * 4 * (height - y - 1);
			uint8_t *src = rendered_frame + width * 4 * y;
			uint8_t *end = src + width * 4;
			while (src != end) {
				target[3] = src[3];
				target[2] = src[2];
				target[1] = src[1];
				target[0] = src[0];

				target += 4;
				src += 4;
			}
		}
	}
	else {
		int y;
		for (y = 0; y < height; y++) {
			uint8_t *target = rgb_frame->data[0] + width * 4 * (height - y - 1);
			uint8_t *src = rendered_frame + width * 4 * y;
			uint8_t *end = src + width * 4;
			while (src != end) {
				target[3] = src[0];
				target[2] = src[1];
				target[1] = src[2];
				target[0] = src[3];

				target += 4;
				src += 4;
			}
		}
	}

	if (c->pix_fmt != AV_PIX_FMT_BGR32) {
		sws_scale(context->img_convert_ctx, (const uint8_t *const *) rgb_frame->data,
		          rgb_frame->linesize, 0, c->height,
		          context->current_frame->data, context->current_frame->linesize);
		delete_picture(rgb_frame);
	}

//{{ robobeg: 2018-06-10
	//context->current_frame->format = AV_PIX_FMT_BGR32;
    context->current_frame->format = c->pix_fmt;
//}} robobeg: 2018-06-10
	context->current_frame->width = width;
	context->current_frame->height = height;

	return context->current_frame;
}

//static void set_ffmpeg_property_option(AVCodecContext *c, const char* pszKey, const char* pszValue, AVDictionary **dictionary)
//{
//    if (pszKey == nullptr || pszKey[0] == 0 || pszValue == nullptr || pszValue[0] == 0 )
//        return;
//
//    av_dict_set(dictionary, pszKey, pszValue, 0);
//
//	//char name[128];
//	//char *param;
//
// //   LOG(INFO) << "FFMPEG expert option: " << prop.name;
//
//	//BLI_strncpy(name, prop.name, sizeof(name));
//
//	//param = strchr(name, ':');
//
//	//if (param) {
//	//	*param++ = '\0';
//	//}
//
//	//switch (prop.type) {
//	//	case IDP_STRING:
// //           LOG(INFO) << IDP_String(&prop).c_str() << ".";
//	//		av_dict_set(dictionary, name, IDP_String(&prop).c_str(), 0);
//	//		break;
//	//	case IDP_FLOAT:
// //           LOG(INFO) << IDP_Float(&prop) << ".";
//	//		ffmpeg_dict_set_float(dictionary, prop.name, IDP_Float(&prop));
//	//		break;
//	//	case IDP_INT:
// //           LOG(INFO) << IDP_Int(&prop) << ".";
//
//	//		if (param) {
//	//			if (IDP_Int(&prop)) {
//	//				av_dict_set(dictionary, name, param, 0);
//	//			}
//	//			else {
//	//				return;
//	//			}
//	//		}
//	//		else {
//	//			ffmpeg_dict_set_int(dictionary, prop.name, IDP_Int(&prop));
//	//		}
//	//		break;
//	//}
//}

//static int ffmpeg_proprty_valid(AVCodecContext *c, const IDProperty& curr)
//{
//	int valid = 1;
//
//	if (STREQ(curr.name, "bf")) {
//		/* flash codec doesn't support b frames */
//		valid &= c->codec_id != AV_CODEC_ID_FLV1;
//	}
//
//	return valid;
//}

static void set_ffmpeg_properties(void *c, FFMpegContext* context, AVDictionary **dictionary, const char* type)
{
	/* TODO(sergey): This is actually rather stupid, because changing
	 * codec settings in render panel would also set expert options.
	 *
	 * But we need ti here in order to get rid of deprecated settings
	 * when opening old files in new blender.
	 *
	 * For as long we don't allow editing properties in the interface
	 * it's all good. bug if we allow editing them, we'll need to
	 * replace it with some smarter code which would port settings
	 * from deprecated to new one.
	 */
    //ffmpeg_set_expert_options(config);

    foreach(const auto& value, context->config.format.avoptions)
    {
        //if (ffmpeg_proprty_valid(c, idp))
        //set_ffmpeg_property_option(c, value.first.c_str(), value.second.c_str(), dictionary);

        if (value.first.empty() == true)
            continue;

        const AVOption *o = av_opt_find(c, value.first.c_str(), NULL, 0, AV_OPT_SEARCH_CHILDREN | AV_OPT_SEARCH_FAKE_OBJ);
        if (o == nullptr)
        {
            LOG(WARNING) << "FFMPEG AVOption '" << value.first.c_str() << "' is not found for " << type;
            continue;
        }
        else
        {
            LOG(INFO) << "FFMPEG AVOption '" << value.first.c_str() << "' is found for " << type;
        }
        if (value.second.empty() == false && o->type == AV_OPT_TYPE_CONST)
        {
            LOG(WARNING) << "FFMPEG AVOption '" << value.first.c_str() << "' is not modifiable";
            continue;
        }
        if (value.second.empty() == false && o->type != AV_OPT_TYPE_CONST && o->unit)
        {
            const AVOption *p = av_opt_find(c, value.second.c_str(), o->unit, 0, AV_OPT_SEARCH_CHILDREN | AV_OPT_SEARCH_FAKE_OBJ);
            if (p != nullptr)
            {
                int iRet = av_dict_set(dictionary, o->name, p->name, 0);
                if (iRet != 0 )
                {
                    LOG(WARNING) << "setting FFMPEG AVOption '" << value.first.c_str() << ":" << value.second.c_str() << "' failed";
                    continue;
                }
            }
            else
            {
                LOG(WARNING) << "FFMPEG AVOption '" << value.first.c_str() << ":" << value.second.c_str() << "' is not found";
                continue;
            }
        }
        else
        {
            int iError = 1;

            if (value.second.empty() == false)
            {
                iError = av_dict_set(dictionary, o->name, value.second.c_str(), 0);
            }
            else
            {
                switch (o->type)
                {
                case AV_OPT_TYPE_INT:
                case AV_OPT_TYPE_INT64:
                    {
                        std::string str = string_printf("%i64d", (int64_t) FFMPEG_DEF_OPT_VAL_INT(o));
                        iError = av_dict_set(dictionary, o->name, str.c_str(), 0);
                    }
                    break;
                case AV_OPT_TYPE_DOUBLE:
                case AV_OPT_TYPE_FLOAT:
                    {
                        std::string str = string_printf("%lf", (double) FFMPEG_DEF_OPT_VAL_DOUBLE(o));
                        iError = av_dict_set(dictionary, o->name, str.c_str(), 0);
                    }
                    break;
                case AV_OPT_TYPE_STRING:
                    {
                        char str[] = "                                                                               ";
                        iError = av_dict_set(dictionary, o->name, str, 0);
                    }
                    break;
                case AV_OPT_TYPE_CONST:
                    {
                        iError = av_dict_set(dictionary, o->name, "1", 0);
                    }
                    break;
                default:
                    break;
                }
            }

            if (iError != 0)
            {
                LOG(WARNING) << "setting FFMPEG AVOption '" << value.first.c_str() << "' failed";
                continue;
            }
        }
    }
}

/* prepare a video stream for the output file */

static AVCodecID find_video_codec(const char* name)
{
    const AVCodecDescriptor *desc;
    AVCodec *codec;

    codec = avcodec_find_encoder_by_name(name);

    if (!codec && (desc = avcodec_descriptor_get_by_name(name))) 
    {
        codec = avcodec_find_encoder(desc->id);
    }

    if (codec == nullptr)
        return AV_CODEC_ID_NONE;

    if (codec->type != AVMEDIA_TYPE_VIDEO )
        return AV_CODEC_ID_NONE;

    return codec->id;
}


static AVStream *alloc_video_stream(FFMpegContext *context, AVFormatContext *of, char *error, int error_size)
{
	AVStream *st;
	AVCodecContext *c;
	AVCodec *codec;
	AVDictionary *opts = NULL;

	error[0] = '\0';

	st = avformat_new_stream(of, NULL);
	if (!st) return NULL;
	st->id = 0;
    st->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;

	/* Set up the codec context */
	
	c = st->codec;
	c->codec_id = context->ffmpeg_video_codec;
	c->codec_type = AVMEDIA_TYPE_VIDEO;

	/* Get some values from the current render settings */
	
    c->width = context->config.rectx;
    c->height = context->config.recty;

	/* FIXME: Really bad hack (tm) for NTSC support */
    if (context->config.format.container == ustring("dv") && context->config.frs_sec != 25) {
		c->time_base.den = 2997;
		c->time_base.num = 100;
	}
    else if ((float)((int)context->config.frs_sec_base) == context->config.frs_sec_base) {
        c->time_base.den = context->config.frs_sec;
        c->time_base.num = (int)context->config.frs_sec_base;
	}
	else {
        c->time_base.den = context->config.frs_sec * 100000;
        c->time_base.num = ((double)context->config.frs_sec_base) * 100000;
	}
	
	//c->gop_size = context->ffmpeg_gop_size;
	//c->max_b_frames = context->ffmpeg_max_b_frames;

	//if (context->ffmpeg_crf >= 0) {
	//	ffmpeg_dict_set_int(&opts, "crf", context->ffmpeg_crf);
	//}
	//else {
	//	c->bit_rate = context->ffmpeg_video_bitrate * 1000;
	//	c->rc_max_rate = config.ffcodecdata.rc_max_rate * 1000;
	//	c->rc_min_rate = config.ffcodecdata.rc_min_rate * 1000;
	//	c->rc_buffer_size = config.ffcodecdata.rc_buffer_size * 1024;
	//}

	//if (context->ffmpeg_preset) {
	//	char const *preset_name;
	//	switch (context->ffmpeg_preset) {
	//		case FFM_PRESET_ULTRAFAST: preset_name = "ultrafast"; break;
	//		case FFM_PRESET_SUPERFAST: preset_name = "superfast"; break;
	//		case FFM_PRESET_VERYFAST: preset_name = "veryfast"; break;
	//		case FFM_PRESET_FASTER: preset_name = "faster"; break;
	//		case FFM_PRESET_FAST: preset_name = "fast"; break;
	//		case FFM_PRESET_MEDIUM: preset_name = "medium"; break;
	//		case FFM_PRESET_SLOW: preset_name = "slow"; break;
	//		case FFM_PRESET_SLOWER: preset_name = "slower"; break;
	//		case FFM_PRESET_VERYSLOW: preset_name = "veryslow"; break;
	//		default:
	//			printf("Unknown preset number %i, ignoring.\n", context->ffmpeg_preset);
	//			preset_name = NULL;
	//	}
	//	if (preset_name != NULL) {
	//		av_dict_set(&opts, "preset", preset_name, 0);
	//	}
	//}

//#if 0
//	/* this options are not set in ffmpeg.c and leads to artifacts with MPEG-4
//	 * see #33586: Encoding to mpeg4 makes first frame(s) blocky
//	 */
//	c->rc_initial_buffer_occupancy = config.ffcodecdata.rc_buffer_size * 3 / 4;
//	c->rc_buffer_aggressivity = 1.0;
//#endif


//{{ robobeg: 2018-06-08
	//c->me_method = ME_EPZS;
//}} robobeg: 2018-06-08

	
	codec = avcodec_find_encoder(c->codec_id);
	if (!codec)
		return NULL;
	
	/* Be sure to use the correct pixel format(e.g. RGB, YUV) */

    if (context->ffmpeg_pixel_format != AV_PIX_FMT_NONE)
        c->pix_fmt = context->ffmpeg_pixel_format;
    else
    {
        if (codec->pix_fmts)
        {
            c->pix_fmt = codec->pix_fmts[0];
        }
        else {
            /* makes HuffYUV happy ... */
            c->pix_fmt = AV_PIX_FMT_YUV422P;
        }
    }

	//if (context->ffmpeg_type == FFMPEG_XVID) 
 //   if (context->ffmpeg_codec == AV_CODEC_ID_MPEG4
 //       && context->ffmpeg_codec_tag == (('D' << 24) + ('I' << 16) + ('V' << 8) + 'X') )
 //   {
	//	/* arghhhh ... */
	//	c->pix_fmt = AV_PIX_FMT_YUV420P;
 //       c->codec_tag = context->ffmpeg_codec_tag;
	//}
    if (context->ffmpeg_codec_tag != 0)
    {
        st->codecpar->codec_tag = c->codec_tag = context->ffmpeg_codec_tag;
    }

    if (c->codec_id == AV_CODEC_ID_H264) {
		/* correct wrong default ffmpeg param which crash x264 */
		c->qmin = 10;
		c->qmax = 51;
	}
	
	/* Keep lossless encodes in the RGB domain. */
    if (c->codec_id == AV_CODEC_ID_HUFFYUV)
    {
		//if (config.im_format.planes == R_IMF_PLANES_RGBA) 
        {
			c->pix_fmt = AV_PIX_FMT_BGRA;
		}
		//else {
		//	c->pix_fmt = AV_PIX_FMT_RGB32;
		//}
	}

 //   if (c->codec_id == AV_CODEC_ID_FFV1) {
	//	c->pix_fmt = AV_PIX_FMT_RGB32;
	//}

    if (c->codec_id == AV_CODEC_ID_QTRLE) {
		//if (config.im_format.planes == R_IMF_PLANES_RGBA) 
        {
			c->pix_fmt = AV_PIX_FMT_ARGB;
		}
	}

    if (c->codec_id == AV_CODEC_ID_PNG)
    {
		//if (config.im_format.planes == R_IMF_PLANES_RGBA) 
        {
			c->pix_fmt = AV_PIX_FMT_RGBA;
		}
	}

	if ((of->oformat->flags & AVFMT_GLOBALHEADER)
#if 0
	    || STREQ(of->oformat->name, "mp4")
	    || STREQ(of->oformat->name, "mov")
	    || STREQ(of->oformat->name, "3gp")
#endif
	    )
	{
		LOG(INFO) << "Using global header";
//{{ robobeg: 2018-06-08
		//c->flags |= CODEC_FLAG_GLOBAL_HEADER;
        c->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
//}} robobeg: 2018-06-08
	}
	
	/* Determine whether we are encoding interlaced material or not */
	//if (config.mode & R_FIELDS) {
	//	PRINT("Encoding interlaced video\n");
	//	c->flags |= CODEC_FLAG_INTERLACED_DCT;
	//	c->flags |= CODEC_FLAG_INTERLACED_ME;
	//}

	/* xasp & yasp got float lately... */

    st->sample_aspect_ratio = c->sample_aspect_ratio = av_d2q(((double)context->config.xasp / (double)context->config.yasp), 255);
	st->avg_frame_rate = av_inv_q(c->time_base);

    if (context->config.format.qualityscale >= 0.f)
    {
        c->flags |= AV_CODEC_FLAG_QSCALE;
        c->global_quality = FF_QP2LAMBDA * context->config.format.qualityscale;
    }

    set_ffmpeg_properties(c, context, &opts, "encoder");

	if (avcodec_open2(c, codec, &opts) < 0) {
		BLI_strncpy(error, IMB_ffmpeg_last_error(), error_size);
		av_dict_free(&opts);
		return NULL;
	}
//{{ robobeg: 2018-02
    if ( avcodec_parameters_from_context(st->codecpar, c) < 0 )
    {
        BLI_strncpy(error, IMB_ffmpeg_last_error(), error_size);
        av_dict_free(&opts);
        return NULL;
    }
//}} robobeg: 2018-02


	av_dict_free(&opts);

	context->current_frame = alloc_picture(c->pix_fmt, c->width, c->height);

	context->img_convert_ctx = sws_getContext(c->width, c->height, AV_PIX_FMT_BGR32, c->width, c->height, c->pix_fmt, SWS_BICUBIC,
	                                          NULL, NULL, NULL);
	return st;
}

//static AVStream *alloc_audio_stream(FFMpegContext *context, RenderData *rd, int codec_id, AVFormatContext *of, char *error, int error_size)
//{
//	AVStream *st;
//	AVCodecContext *c;
//	AVCodec *codec;
//	AVDictionary *opts = NULL;
//
//	error[0] = '\0';
//
//	st = avformat_new_stream(of, NULL);
//	if (!st) return NULL;
//	st->id = 1;
//
//	c = st->codec;
//	c->codec_id = codec_id;
//	c->codec_type = AVMEDIA_TYPE_AUDIO;
//
//	c->sample_rate = config.ffcodecdata.audio_mixrate;
//	c->bit_rate = context->ffmpeg_audio_bitrate * 1000;
//	c->sample_fmt = AV_SAMPLE_FMT_S16;
//	c->channels = config.ffcodecdata.audio_channels;
//
//	if (request_float_audio_buffer(codec_id)) {
//		/* mainly for AAC codec which is experimental */
//		c->strict_std_compliance = FF_COMPLIANCE_EXPERIMENTAL;
//		c->sample_fmt = AV_SAMPLE_FMT_FLT;
//	}
//
//	codec = avcodec_find_encoder(c->codec_id);
//	if (!codec) {
//		//XXX error("Couldn't find a valid audio codec");
//		return NULL;
//	}
//
//	if (codec->sample_fmts) {
//		/* check if the preferred sample format for this codec is supported.
//		 * this is because, depending on the version of libav, and with the whole ffmpeg/libav fork situation,
//		 * you have various implementations around. float samples in particular are not always supported.
//		 */
//		const enum AVSampleFormat *p = codec->sample_fmts;
//		for (; *p != -1; p++) {
//			if (*p == st->codec->sample_fmt)
//				break;
//		}
//		if (*p == -1) {
//			/* sample format incompatible with codec. Defaulting to a format known to work */
//			st->codec->sample_fmt = codec->sample_fmts[0];
//		}
//	}
//
//	if (codec->supported_samplerates) {
//		const int *p = codec->supported_samplerates;
//		int best = 0;
//		int best_dist = INT_MAX;
//		for (; *p; p++) {
//			int dist = abs(st->codec->sample_rate - *p);
//			if (dist < best_dist) {
//				best_dist = dist;
//				best = *p;
//			}
//		}
//		/* best is the closest supported sample rate (same as selected if best_dist == 0) */
//		st->codec->sample_rate = best;
//	}
//
//	if (of->oformat->flags & AVFMT_GLOBALHEADER) {
//		c->flags |= CODEC_FLAG_GLOBAL_HEADER;
//	}
//
//	set_ffmpeg_properties(rd, c, "audio", &opts);
//
//	if (avcodec_open2(c, codec, &opts) < 0) {
//		//XXX error("Couldn't initialize audio codec");
//		BLI_strncpy(error, IMB_ffmpeg_last_error(), error_size);
//		av_dict_free(&opts);
//		return NULL;
//	}
//	av_dict_free(&opts);
//
//	/* need to prevent floating point exception when using vorbis audio codec,
//	 * initialize this value in the same way as it's done in FFmpeg itself (sergey) */
//	st->codec->time_base.num = 1;
//	st->codec->time_base.den = st->codec->sample_rate;
//
//#ifndef FFMPEG_HAVE_ENCODE_AUDIO2
//	context->audio_outbuf_size = FF_MIN_BUFFER_SIZE;
//#endif
//
//	if (c->frame_size == 0)
//		// used to be if ((c->codec_id >= CODEC_ID_PCM_S16LE) && (c->codec_id <= CODEC_ID_PCM_DVD))
//		// not sure if that is needed anymore, so let's try out if there are any
//		// complaints regarding some ffmpeg versions users might have
//		context->audio_input_samples = FF_MIN_BUFFER_SIZE * 8 / c->bits_per_coded_sample / c->channels;
//	else {
//		context->audio_input_samples = c->frame_size;
//#ifndef FFMPEG_HAVE_ENCODE_AUDIO2
//		if (c->frame_size * c->channels * sizeof(int16_t) * 4 > context->audio_outbuf_size)
//			context->audio_outbuf_size = c->frame_size * c->channels * sizeof(int16_t) * 4;
//#endif
//	}
//
//	context->audio_deinterleave = av_sample_fmt_is_planar(c->sample_fmt);
//
//	context->audio_sample_size = av_get_bytes_per_sample(c->sample_fmt);
//
//	context->audio_input_buffer = (uint8_t *) av_malloc(context->audio_input_samples * c->channels * context->audio_sample_size);
//#ifndef FFMPEG_HAVE_ENCODE_AUDIO2
//	context->audio_output_buffer = (uint8_t *) av_malloc(context->audio_outbuf_size);
//#endif
//
//	if (context->audio_deinterleave)
//		context->audio_deinterleave_buffer = (uint8_t *) av_malloc(context->audio_input_samples * c->channels * context->audio_sample_size);
//
//	context->audio_time = 0.0f;
//
//	return st;
//}
/* essential functions -- start, append, end */

static void ffmpeg_dict_set_int(AVDictionary **dict, const char *key, int value)
{
	char buffer[32];

	BLI_snprintf(buffer, sizeof(buffer), "%d", value);

	av_dict_set(dict, key, buffer, 0);
}

static void ffmpeg_dict_set_float(AVDictionary **dict, const char *key, float value)
{
	char buffer[32];

	BLI_snprintf(buffer, sizeof(buffer), "%.8f", value);

	av_dict_set(dict, key, buffer, 0);
}

#define FILE_MAX            1024


static uint conver_to_fourcc(const char* pszName)
{
    if (pszName == nullptr || pszName[0] == 0)
        return 0;
    unsigned uRet = 0;
    unsigned c = 0;
    c = (((*pszName != 0) ? *(pszName++) : ' ')) & 0xff;
    uRet = c;
    uRet <<= 8;
    c = (((*pszName != 0) ? *(pszName++) : ' ')) & 0xff;
    uRet |= c;
    uRet <<= 8;
    c = (((*pszName != 0) ? *(pszName++) : ' ')) & 0xff;
    uRet |= c;
    uRet <<= 8;
    c = (((*pszName != 0) ? *(pszName++) : ' ')) & 0xff;
    uRet |= c;

    return uRet;
}

static int start_ffmpeg_impl(FFMpegContext *context)
{
	/* Handle to the output file */
	AVFormatContext *of;
	AVOutputFormat *fmt;
	AVDictionary *opts = NULL;
	char name[FILE_MAX], error[1024];

    //context->ffmpeg_type = config.imtype;
    //context->ffmpeg_codec = config.format.container;

    //context->ffmpeg_video_codec = conver_to_fourcc(context->config.format.fourcc.c_str());

        //if (context->ffmpeg_type == FFMPEG_XVID) 
        //   if (context->ffmpeg_codec == AV_CODEC_ID_MPEG4
        //       && context->ffmpeg_codec_tag == (('D' << 24) + ('I' << 16) + ('V' << 8) + 'X') )
        //   {
        //	/* arghhhh ... */
        //	c->pix_fmt = AV_PIX_FMT_YUV420P;
        //       c->codec_tag = context->ffmpeg_codec_tag;
        //}

    context->ffmpeg_codec_tag = conver_to_fourcc(context->config.format.fourcc.c_str());

    if (context->config.format.pixelformat.empty() == false )
        context->ffmpeg_pixel_format = av_get_pix_fmt(context->config.format.pixelformat.c_str());

	//context->ffmpeg_audio_codec = config.ffcodecdata.audio_codec;
	//context->ffmpeg_video_bitrate = config.ffcodecdata.video_bitrate;
	//context->ffmpeg_audio_bitrate = config.ffcodecdata.audio_bitrate;
	//context->ffmpeg_gop_size = config.ffcodecdata.gop_size;
	//context->ffmpeg_autosplit = config.ffcodecdata.flags & FFMPEG_AUTOSPLIT_OUTPUT;
	//context->ffmpeg_crf = config.ffcodecdata.constant_rate_factor;
	//context->ffmpeg_preset = config.ffcodecdata.ffmpeg_preset;

	//if ((config.ffcodecdata.flags & FFMPEG_USE_MAX_B_FRAMES) != 0) {
	//	context->ffmpeg_max_b_frames = config.ffcodecdata.max_b_frames;
	//}

	/* Determine the correct filename */



	//exts = get_file_extensions(context->ffmpeg_type);
	//if (!exts) {
 //       LOG(ERROR) << "No valid formats found";
	//	return 0;
	//}
    //const char* ext = util_image_ext_from_format(config.imtype);
    //if (ext == nullptr || ext[0] == 0)fmt
    //{
    //    LOG(ERROR) << "No valid formats found";
    //    return 0;
    //}

    fmt = av_guess_format(context->config.format.container.c_str(), nullptr, nullptr);
	if (!fmt) {
		LOG(ERROR) << "No valid formats found";
		return 0;
	}

    fmt->video_codec = context->ffmpeg_video_codec = find_video_codec(  context->config.format.encoder.c_str() );
    if (context->ffmpeg_video_codec == AV_CODEC_ID_NONE)
    {
        LOG(ERROR) << "No valid video codec found";
        return 0;
    }

	of = avformat_alloc_context();
    if (!of) {
        LOG(ERROR) << "Error opening output file";
		return 0;
	}

    /* Returns after this must 'goto fail;' */

    of->oformat = fmt;


    ffmpeg_filepath_get(context, context->config, name, false);
    LOG(INFO) << "Starting output to " << name << "(ffmpeg)..."
        << "  Using type=" << context->config.format.container.c_str() << ", codec = " << context->config.format.encoder.c_str()
        //<< ",  video_bitrate=" << context->ffmpeg_video_bitrate
        //<< ",  gop_size=" << context->ffmpeg_gop_size << 
        << ", autosplit = " << context->config.format.use_autosplit
        << ",  render width=" << context->config.rectx << ", render height=" << context->config.recty;


	/* Only bother with setting packet size & mux rate when CRF is not used. */
//{{ robobeg: 2018-05-23
	//if (context->ffmpeg_crf == 0) 
//    if (context->ffmpeg_crf < 0 )
////}} robobeg: 2018-05-23
//    {
//		of->packet_size = config.ffcodecdata.mux_packet_size;
//		//if (context->ffmpeg_audio_codec != AV_CODEC_ID_NONE) {
//		//	ffmpeg_dict_set_int(&opts, "muxrate", config.ffcodecdata.mux_rate);
//		//}
//		//else {
//			av_dict_set(&opts, "muxrate", "0", 0);
//		//}
//	}

	ffmpeg_dict_set_int(&opts, "preload", (int)(0.5 * AV_TIME_BASE));

	of->max_delay = (int)(0.7 * AV_TIME_BASE);

    fmt->audio_codec = AV_CODEC_ID_NONE; // context->ffmpeg_audio_codec;

	BLI_strncpy(of->filename, name, sizeof(of->filename));
	///* set the codec to the user's selection */
	//switch (context->ffmpeg_type) {
	//	case IMAGE_FORMAT_AVI:
	//	case IMAGE_FORMAT_QUICKTIME:
	//	case IMAGE_FORMAT_MATROSKA:
	//		fmt->video_codec = (AVCodecID) context->ffmpeg_codec;
	//		break;
	//	case IMAGE_FORMAT_OGG:
	//		fmt->video_codec = AV_CODEC_ID_THEORA;
	//		break;
	//	case IMAGE_FORMAT_DV:
	//		fmt->video_codec = AV_CODEC_ID_DVVIDEO;
	//		break;
	//	case IMAGE_FORMAT_MPEG1:
	//		fmt->video_codec = AV_CODEC_ID_MPEG1VIDEO;
	//		break;
	//	case IMAGE_FORMAT_MPEG2:
	//		fmt->video_codec = AV_CODEC_ID_MPEG2VIDEO;
	//		break;
	//	//case FFMPEG_H264:
	//	//	fmt->video_codec = AV_CODEC_ID_H264;
	//	//	break;
	//	//case FFMPEG_XVID:
	//	//	fmt->video_codec = AV_CODEC_ID_MPEG4;
	//	//	break;
	//	case IMAGE_FORMAT_FLV:
	//		fmt->video_codec = AV_CODEC_ID_FLV1;
	//		break;
	//	case IMAGE_FORMAT_MPEG4:
	//	default:
	//		fmt->video_codec = (AVCodecID) context->ffmpeg_codec;
	//		break;
	//}
	if (fmt->video_codec == AV_CODEC_ID_DVVIDEO) {
		if (context->config.rectx != 720) {
			LOG(ERROR) << "Render width has to be 720 pixels for DV!";
			goto fail;
		}
        if (context->config.frs_sec != 25 && context->config.recty != 480) {
            LOG(ERROR) << "Render height has to be 480 pixels for DV-NTSC!";
			goto fail;
		}
        if (context->config.frs_sec == 25 && context->config.recty != 576) {
            LOG(ERROR) << "Render height has to be 576 pixels for DV-PAL!";
			goto fail;
		}
	}
	
    if (context->config.format.container == ustring("dv"))
    {
		fmt->audio_codec = AV_CODEC_ID_PCM_S16LE;
		//if (context->ffmpeg_audio_codec != AV_CODEC_ID_NONE && config.ffcodecdata.audio_mixrate != 48000 && config.ffcodecdata.audio_channels != 2) {
		//	BKE_report(reports, RPT_ERROR, "FFMPEG only supports 48khz / stereo audio for DV!");
		//	goto fail;
		//}
	}
	
	//if (fmt->video_codec != AV_CODEC_ID_NONE) 
    {
		context->video_stream = alloc_video_stream(context, of, error, sizeof(error));
		LOG(INFO) << "alloc video stream " << (void*) context->video_stream;
		if (!context->video_stream) {
            if (error[0])
                LOG(ERROR) << error;
            else
                LOG(ERROR) << "Error initializing video stream";
			goto fail;
		}
	}

	//if (context->ffmpeg_audio_codec != AV_CODEC_ID_NONE) {
	//	context->audio_stream = alloc_audio_stream(context, rd, fmt->audio_codec, of, error, sizeof(error));
	//	if (!context->audio_stream) {
	//		if (error[0])
	//			BKE_report(reports, RPT_ERROR, error);
	//		else
	//			BKE_report(reports, RPT_ERROR, "Error initializing audio stream");
	//		goto fail;
	//	}
	//}
	if (!(fmt->flags & AVFMT_NOFILE)) {
		if (avio_open(&of->pb, name, AVIO_FLAG_WRITE) < 0) {
			LOG(ERROR) << "Could not open file for writing";
			goto fail;
		}
	}

    set_ffmpeg_properties(of, context, &opts, "container/muxer");

    if (avformat_write_header(of, &opts) < 0) {
		LOG(ERROR) << "Could not initialize streams, probably unsupported codec combination";
		goto fail;
	}

	context->outfile = of;
	av_dump_format(of, 0, name, 1);
	av_dict_free(&opts);

	return 1;


fail:
	if (of->pb) {
		avio_close(of->pb);
	}

	if (context->video_stream && context->video_stream->codec) {
		avcodec_close(context->video_stream->codec);
		context->video_stream = NULL;
	}

	//if (context->audio_stream && context->audio_stream->codec) {
	//	avcodec_close(context->audio_stream->codec);
	//	context->audio_stream = NULL;
	//}

	av_dict_free(&opts);
	avformat_free_context(of);
	return 0;
}

/**
 * Writes any delayed frames in the encoder. This function is called before 
 * closing the encoder.
 *
 * <p>
 * Since an encoder may use both past and future frames to predict 
 * inter-frames (H.264 B-frames, for example), it can output the frames 
 * in a different order from the one it was given.
 * For example, when sending frames 1, 2, 3, 4 to the encoder, it may write
 * them in the order 1, 4, 2, 3 - first the two frames used for prediction,
 * and then the bidirectionally-predicted frames. What this means in practice 
 * is that the encoder may not immediately produce one output frame for each 
 * input frame. These delayed frames must be flushed before we close the 
 * stream. We do this by calling avcodec_encode_video with NULL for the last 
 * parameter.
 * </p>
 */
static void flush_ffmpeg(FFMpegContext *context)
{
	int ret = 0;
	
	AVCodecContext *c = context->video_stream->codec;
	/* get the delayed frames */
	while (1) {
		//int got_output;
		AVPacket packet = { 0 };
		av_init_packet(&packet);
		
//{{ robobeg: 2018-06-08
		//ret = avcodec_encode_video2(c, &packet, NULL, &got_output);
        ret = avcodec_send_frame(c, NULL);
//}} robobeg: 2018-06-08
        if (ret < 0) {
            if (ret != AVERROR_EOF)
            {
                LOG(ERROR) << "Error encoding delayed frame " << ret;
            }
			break;
		}
//{{ robobeg: 2018-06-08
		//if (!got_output) {
		//	break;
		//}
        ret = avcodec_receive_packet(c, &packet);
        if (ret < 0)
            break;
//}} robobeg: 2018-06-08
		if (packet.pts != AV_NOPTS_VALUE) {
			packet.pts = av_rescale_q(packet.pts, c->time_base, context->video_stream->time_base);
			LOG(INFO) << "Video Frame PTS: " << (int) packet.pts;
		}
		else {
            LOG(INFO) << "Video Frame PTS: not set";
		}
		if (packet.dts != AV_NOPTS_VALUE) {
			packet.dts = av_rescale_q(packet.dts, c->time_base, context->video_stream->time_base);
			LOG(INFO) << "Video Frame DTS: " << (int) packet.dts;
		}
		else {
            LOG(INFO) << "Video Frame DTS: not set";
		}

		packet.stream_index = context->video_stream->index;
		ret = av_interleaved_write_frame(context->outfile, &packet);
		if (ret != 0) {
			LOG(ERROR) << "Error writing delayed frame " << ret;
			break;
		}
	}
	avcodec_flush_buffers(context->video_stream->codec);
}

/* **********************************************************************
 * * public interface
 * ********************************************************************** */

/* Get the output filename-- similar to the other output formats */
static void ffmpeg_filepath_get(FFMpegContext* context, const MovieConfig& config, char *string, bool bForce)
{
	char autosplit[20];

 //   const char **exts = get_file_extensions(config.ffcodecdata.type);
	//const char **fe = exts;
	//int sfra, efra;

	//if (!string || !exts) return;
    if (string == nullptr)
        return;

    //sfra = config.sfra;
    //efra = config.efra;

    std::string dir;
    std::string file;
    std::string ext;
    path_split(config.strPath, dir, file, ext);

	//BLI_path_abs(string, config.base);

    BLI_make_existing_file(config.strPath.c_str());

	autosplit[0] = '\0';

    if (config.format.use_autosplit == true )
    {
		if (context && ( context->ffmpeg_autosplit_count > 0 || bForce == true ) ) 
        {
			sprintf(autosplit, "_%03d", context->ffmpeg_autosplit_count);
		}
	}

	//if (config.extension) {
	//	while (*fe) {
	//		if (BLI_strcasecmp(string + strlen(string) - strlen(*fe), *fe) == 0) {
	//			break;
	//		}
	//		fe++;
	//	}

	//	if (*fe == NULL) {
	//		strcat(string, autosplit);

	//		BLI_path_frame_range(string, sfra, efra, 4);
	//		strcat(string, *exts);
	//	}
	//	else {
	//		*(string + strlen(string) - strlen(*fe)) = '\0';
	//		strcat(string, autosplit);
	//		strcat(string, *fe);
	//	}
	//}
	//else 
 //   {
	//	//if (BLI_path_frame_check_chars(string)) {
	//	//	BLI_path_frame_range(string, sfra, efra, 4);
	//	//}

	//	strcat(string, autosplit);
	//}
    std::string strResult = path_join(dir, file + autosplit) + ext;
    strcpy(string, strResult.c_str());

	//BLI_path_suffix(string, FILE_MAX, suffix, "");

}

void BKE_ffmpeg_filepath_get(char *string, const MovieConfig& config)
{
    ffmpeg_filepath_get(NULL, config, string, false);
}

int BKE_ffmpeg_start(void *context_v)
{

    FFMpegContext *context = (FFMpegContext*) context_v;
    if (context == nullptr)
        return 0;

    int success;

	context->ffmpeg_autosplit_count = 0;

	success = start_ffmpeg_impl(context);
	return success;
}

static void end_ffmpeg_impl(FFMpegContext *context, int is_autosplit);

int BKE_ffmpeg_append(void *context_v, int frame, int *pixels)
{
    FFMpegContext *context = (FFMpegContext*)context_v;
    if (context == nullptr)
        return 0;
	AVFrame *avframe;
	int success = 1;

    LOG(INFO) << "Writing frame " << frame << ", render width=" << context->config.rectx << ", render height=" << context->config.recty;

/* why is this done before writing the video frame and again at end_ffmpeg? */
//	write_audio_frames(frame / (((double)config.frs_sec) / config.frs_sec_base));

	if (context->video_stream) {
		avframe = generate_video_frame(context, (unsigned char *) pixels);
//{{ robobeg: 2018-08-02
        avframe->quality = context->video_stream->codec->global_quality;
//}} robobeg: 2018-08-02
        success = (avframe && write_video_frame(context, frame, avframe));

		if (context->config.format.use_autosplit) {
			if (avio_tell(context->outfile->pb) > FFMPEG_AUTOSPLIT_SIZE) 
            {
				end_ffmpeg_impl(context, true);
                if (context->ffmpeg_autosplit_count == 0)
                {
                    char name[FILE_MAX];
                    ffmpeg_filepath_get(context, context->config, name, false);
                    fs::path tmp_path = fs::path(std::string(name));
                    ffmpeg_filepath_get(context, context->config, name, true);
                    fs::path to_path = fs::path(std::string(name));
                    boost::system::error_code er;
                    fs::rename(tmp_path, to_path, er);
                    if (er != 0)
                        return false;
                }

				context->ffmpeg_autosplit_count++;
				success &= start_ffmpeg_impl(context);
			}
		}
	}

	return success;
}

static void end_ffmpeg_impl(FFMpegContext *context, int is_autosplit)
{
    LOG(INFO) << "Closing ffmpeg...";

	if (context->video_stream && context->video_stream->codec) {
        LOG(INFO) << "Flushing delayed frames...";
		flush_ffmpeg(context);
	}
	
	if (context->outfile) {
		av_write_trailer(context->outfile);
	}
	
	/* Close the video codec */

	if (context->video_stream != NULL && context->video_stream->codec != NULL) {
		avcodec_close(context->video_stream->codec);
        LOG(INFO) << "zero video stream " << (void*) context->video_stream;
		context->video_stream = NULL;
	}

	//if (context->audio_stream != NULL && context->audio_stream->codec != NULL) {
	//	avcodec_close(context->audio_stream->codec);
	//	context->audio_stream = NULL;
	//}

	/* free the temp buffer */
	if (context->current_frame != NULL) {
		delete_picture(context->current_frame);
		context->current_frame = NULL;
	}
	if (context->outfile != NULL && context->outfile->oformat) {
		if (!(context->outfile->oformat->flags & AVFMT_NOFILE)) {
			avio_close(context->outfile->pb);
		}
	}
	if (context->outfile != NULL) {
		avformat_free_context(context->outfile);
		context->outfile = NULL;
	}
//	if (context->audio_input_buffer != NULL) {
//		av_free(context->audio_input_buffer);
//		context->audio_input_buffer = NULL;
//	}
//#ifndef FFMPEG_HAVE_ENCODE_AUDIO2
//	if (context->audio_output_buffer != NULL) {
//		av_free(context->audio_output_buffer);
//		context->audio_output_buffer = NULL;
//	}
//#endif
//
//	if (context->audio_deinterleave_buffer != NULL) {
//		av_free(context->audio_deinterleave_buffer);
//		context->audio_deinterleave_buffer = NULL;
//	}

	if (context->img_convert_ctx != NULL) {
		sws_freeContext(context->img_convert_ctx);
		context->img_convert_ctx = NULL;
	}
}

void BKE_ffmpeg_end(void *context_v)
{
    assert(context_v != nullptr);
	FFMpegContext *context = (FFMpegContext*) context_v;
    if (context == nullptr)
        return;

	end_ffmpeg_impl(context, false);
}

/* properties */

//static IDProperty *BKE_ffmpeg_property_add(IDPPropertyMap& map, const AVOption *o, const AVOption *parent)
//{
//	AVCodecContext c;
//	IDPropertyTemplate val;
//	int idp_type;
//	char name[256];
//	
//	val.i = 0;
//
//	avcodec_get_context_defaults3(&c, NULL);
//
//	if (parent) {
//		BLI_snprintf(name, sizeof(name), "%s:%s", parent->name, o->name);
//	}
//	else {
//		BLI_strncpy(name, o->name, sizeof(name));
//	}
//
//    LOG(INFO) << "ffmpeg_property_add: " << name;
//
//    std::string strName(name);
//
//    auto pii = map.emplace(strName, IDProperty());
//    IDProperty& idproperty = pii.first->second;
//    if (pii.second == false)
//        return &idproperty;
//
//	switch (o->type) {
//		case AV_OPT_TYPE_INT:
//		case AV_OPT_TYPE_INT64:
//			val.i = FFMPEG_DEF_OPT_VAL_INT(o);
//			idp_type = IDP_INT;
//			break;
//		case AV_OPT_TYPE_DOUBLE:
//		case AV_OPT_TYPE_FLOAT:
//			val.f = FFMPEG_DEF_OPT_VAL_DOUBLE(o);
//			idp_type = IDP_FLOAT;
//			break;
//		case AV_OPT_TYPE_STRING:
//			val.string.str = (char *)"                                                                               ";
//			val.string.len = 80;
///*		val.str = (char *)"                                                                               ";*/
//			idp_type = IDP_STRING;
//			break;
//		case AV_OPT_TYPE_CONST:
//			val.i = 1;
//			idp_type = IDP_INT;
//			break;
//		default:
//			return NULL;
//	}
//
//    IDP_Set(&idproperty, idp_type, &val, name);
//    return &idproperty;
//}
//
///* not all versions of ffmpeg include that, so here we go ... */
//
//int BKE_ffmpeg_property_add_string(IDPPropertyMap& map, const char *str)
//{
//	AVCodecContext c;
//    const AVOption *o = NULL;
//	const AVOption *p = NULL;
//	char name_[128];
//	char *name;
//	char *param;
//	IDProperty *prop = NULL;
//	
//	avcodec_get_context_defaults3(&c, NULL);
//
//	BLI_strncpy(name_, str, sizeof(name_));
//
//    name = name_;
//	while (*name == ' ') name++;
//
//	param = strchr(name, ':');
//
//	if (!param) {
//		param = strchr(name, ' ');
//	}
//	if (param) {
//		*param++ = '\0';
//		while (*param == ' ') param++;
//	}
//	
//	o = av_opt_find(&c, name, NULL, 0, AV_OPT_SEARCH_CHILDREN | AV_OPT_SEARCH_FAKE_OBJ);
//	if (!o) {
//        LOG(WARNING) << "Ignoring unknown expert option " << str;
//		return 0;
//	}
//	if (param && o->type == AV_OPT_TYPE_CONST) {
//		return 0;
//	}
//	if (param && o->type != AV_OPT_TYPE_CONST && o->unit) {
//		p = av_opt_find(&c, param, o->unit, 0, AV_OPT_SEARCH_CHILDREN | AV_OPT_SEARCH_FAKE_OBJ);
//		if (p) 
//        {
//            prop = BKE_ffmpeg_property_add(map, p, o);
//		}
//		else {
//            LOG(WARNING) << "Ignoring unknown expert option " << str;
//		}
//	}
//	else {
//        prop = BKE_ffmpeg_property_add(map, o, NULL);
//	}
//		
//
//	if (!prop) {
//		return 0;
//	}
//
//	if (param && !p) {
//		switch (prop->type) {
//			case IDP_INT:
//				IDP_Int(prop) = atoi(param);
//				break;
//			case IDP_FLOAT:
//				IDP_Float(prop) = atof(param);
//				break;
//			case IDP_STRING:
//                IDP_String(prop) = param;
//				break;
//		}
//	}
//	return 1;
//}

//static void ffmpeg_set_expert_options(MovieConfig& config)
//{
//    int codec_id = config.ffcodecdata.codec;
//
//    IDPPropertyMap& map = config.ffcodecdata.mapProperty;
//    map.clear();
//
//	if (codec_id == AV_CODEC_ID_H264) {
//		/*
//		 * All options here are for x264, but must be set via ffmpeg.
//		 * The names are therefore different - Search for "x264 to FFmpeg option mapping"
//		 * to get a list.
//		 */
//
//		/*
//		 * Use CABAC coder. Using "coder:1", which should be equivalent,
//		 * crashes Blender for some reason. Either way - this is no big deal.
//		 */
//        BKE_ffmpeg_property_add_string(map, "coder:vlc");
//
//		/*
//		 * The other options were taken from the libx264-default.preset
//		 * included in the ffmpeg distribution.
//		 */
////		ffmpeg_property_add_string(map, "flags:loop"); // this breaks compatibility for QT
//		BKE_ffmpeg_property_add_string(map, "cmp:chroma");
//		BKE_ffmpeg_property_add_string(map, "partitions:parti4x4");  // Deprecated.
//		BKE_ffmpeg_property_add_string(map, "partitions:partp8x8");  // Deprecated.
//		BKE_ffmpeg_property_add_string(map, "partitions:partb8x8");  // Deprecated.
//		BKE_ffmpeg_property_add_string(map, "me:hex");
//		BKE_ffmpeg_property_add_string(map, "subq:6");
//		BKE_ffmpeg_property_add_string(map, "me_range:16");
//		BKE_ffmpeg_property_add_string(map, "qdiff:4");
//		BKE_ffmpeg_property_add_string(map, "keyint_min:25");
//		BKE_ffmpeg_property_add_string(map, "sc_threshold:40");
//		BKE_ffmpeg_property_add_string(map, "i_qfactor:0.71");
//		BKE_ffmpeg_property_add_string(map, "b_strategy:1");
//		BKE_ffmpeg_property_add_string(map, "bf:3");
//		BKE_ffmpeg_property_add_string(map, "refs:2");
//		BKE_ffmpeg_property_add_string(map, "qcomp:0.6");
//
//		BKE_ffmpeg_property_add_string(map, "trellis:0");
//		BKE_ffmpeg_property_add_string(map, "weightb:1");
//#ifdef FFMPEG_HAVE_DEPRECATED_FLAGS2
//		BKE_ffmpeg_property_add_string(map, "flags2:dct8x8");
//		BKE_ffmpeg_property_add_string(map, "directpred:3");
//		BKE_ffmpeg_property_add_string(map, "flags2:fastpskip");
//		BKE_ffmpeg_property_add_string(map, "flags2:wpred");
//#else
//		BKE_ffmpeg_property_add_string(map, "8x8dct:1");
//		BKE_ffmpeg_property_add_string(map, "fast-pskip:1");
//		BKE_ffmpeg_property_add_string(map, "wpredp:2");
//#endif
//	}
//	else if (codec_id == AV_CODEC_ID_DNXHD) {
//		if (config.ffcodecdata.flags & FFMPEG_LOSSLESS_OUTPUT)
//			BKE_ffmpeg_property_add_string(map, "mbd:rd");
//	}
//}

//void BKE_ffmpeg_preset_set(MovieConfig& config, int preset)
//{
//	int isntsc = (config.frs_sec != 25);
//
//	switch (preset) {
//		case FFMPEG_PRESET_VCD:
//			config.imtype = IMAGE_FORMAT_MPEG1;
//			config.ffcodecdata.video_bitrate = 1150;
//			config.xsch = 352;
//			config.ysch = isntsc ? 240 : 288;
//			config.ffcodecdata.gop_size = isntsc ? 18 : 15;
//			config.ffcodecdata.rc_max_rate = 1150;
//			config.ffcodecdata.rc_min_rate = 1150;
//			config.ffcodecdata.rc_buffer_size = 40 * 8;
//			config.ffcodecdata.mux_packet_size = 2324;
//			config.ffcodecdata.mux_rate = 2352 * 75 * 8;
//			break;
//
//		case FFMPEG_PRESET_SVCD:
//			config.imtype = IMAGE_FORMAT_MPEG2;
//			config.ffcodecdata.video_bitrate = 2040;
//			config.xsch = 480;
//			config.ysch = isntsc ? 480 : 576;
//			config.ffcodecdata.gop_size = isntsc ? 18 : 15;
//			config.ffcodecdata.rc_max_rate = 2516;
//			config.ffcodecdata.rc_min_rate = 0;
//			config.ffcodecdata.rc_buffer_size = 224 * 8;
//			config.ffcodecdata.mux_packet_size = 2324;
//			config.ffcodecdata.mux_rate = 0;
//			break;
//
//		case FFMPEG_PRESET_DVD:
//			config.imtype = IMAGE_FORMAT_MPEG2;
//			config.ffcodecdata.video_bitrate = 6000;
//
//			/* Don't set resolution, see [#21351]
//			 * config.xsch = 720;
//			 * config.ysch = isntsc ? 480 : 576; */
//
//			config.ffcodecdata.gop_size = isntsc ? 18 : 15;
//			config.ffcodecdata.rc_max_rate = 9000;
//			config.ffcodecdata.rc_min_rate = 0;
//			config.ffcodecdata.rc_buffer_size = 224 * 8;
//			config.ffcodecdata.mux_packet_size = 2048;
//			config.ffcodecdata.mux_rate = 10080000;
//			break;
//
//		case FFMPEG_PRESET_DV:
//            config.imtype = IMAGE_FORMAT_DV;
//			config.xsch = 720;
//			config.ysch = isntsc ? 480 : 576;
//			break;
//
//		case FFMPEG_PRESET_H264:
//			config.imtype = IMAGE_FORMAT_AVI;
//			config.ffcodecdata.codec = AV_CODEC_ID_H264;
//			config.ffcodecdata.video_bitrate = 6000;
//			config.ffcodecdata.gop_size = isntsc ? 18 : 15;
//			config.ffcodecdata.rc_max_rate = 9000;
//			config.ffcodecdata.rc_min_rate = 0;
//			config.ffcodecdata.rc_buffer_size = 224 * 8;
//			config.ffcodecdata.mux_packet_size = 2048;
//			config.ffcodecdata.mux_rate = 10080000;
//
//			break;
//
//		case FFMPEG_PRESET_THEORA:
//		case FFMPEG_PRESET_XVID:
//			if (preset == FFMPEG_PRESET_XVID) {
//				config.imtype = IMAGE_FORMAT_AVI;
//				config.ffcodecdata.codec = AV_CODEC_ID_MPEG4;
//			}
//			else if (preset == FFMPEG_PRESET_THEORA) {
//				config.imtype = IMAGE_FORMAT_OGG; // XXX broken
//				config.ffcodecdata.codec = AV_CODEC_ID_THEORA;
//			}
//
//			config.ffcodecdata.video_bitrate = 6000;
//			config.ffcodecdata.gop_size = isntsc ? 18 : 15;
//			config.ffcodecdata.rc_max_rate = 9000;
//			config.ffcodecdata.rc_min_rate = 0;
//			config.ffcodecdata.rc_buffer_size = 224 * 8;
//			config.ffcodecdata.mux_packet_size = 2048;
//			config.ffcodecdata.mux_rate = 10080000;
//			break;
//
//	}
//
//	ffmpeg_set_expert_options(config);
//}


//void BKE_ffmpeg_image_type_verify(MovieConfig& config, EImageFormat format)
//{
//	//int audio = 0;
//
//    if (format == IMAGE_MOVIE_FORMAT_FFMPEG) {
//		//if (config.ffcodecdata.type <= 0 ||
//		//    config.ffcodecdata.codec <= 0 ||
//		//    config.ffcodecdata.audio_codec <= 0 ||
//		//    config.ffcodecdata.video_bitrate <= 1)
//		{
//            BKE_ffmpeg_preset_set(config, FFMPEG_PRESET_H264);
//			config.ffcodecdata.constant_rate_factor = FFM_CRF_MEDIUM;
//			config.ffcodecdata.ffmpeg_preset = FFM_PRESET_MEDIUM;
//			config.ffcodecdata.type = IMAGE_FORMAT_MATROSKA;
//		}
//		if (config.ffcodecdata.type == FFMPEG_OGG) {
//			config.ffcodecdata.type = FFMPEG_MPEG2;
//		}
//
//		//audio = 1;
//	}
 //   else if (format == IMAGE_MOVIE_FORMAT_H264) {
	//	if (config.ffcodecdata.codec != AV_CODEC_ID_H264) {
 //           BKE_ffmpeg_preset_set(config, FFMPEG_PRESET_H264);
	//		//audio = 1;
	//	}
	//}
 //   else if (format == IMAGE_MOVIE_FORMAT_XVID) {
	//	if (config.ffcodecdata.codec != AV_CODEC_ID_MPEG4) {
 //           BKE_ffmpeg_preset_set(config, FFMPEG_PRESET_XVID);
	//		//audio = 1;
	//	}
	//}
 //   else if (format == IMAGE_MOVIE_FORMAT_THEORA) {
	//	if (config.ffcodecdata.codec != AV_CODEC_ID_THEORA) {
 //           BKE_ffmpeg_preset_set(config, FFMPEG_PRESET_THEORA);
	//		//audio = 1;
	//	}
	//}

	//if (audio && config.ffcodecdata.audio_codec < 0) {
	//	config.ffcodecdata.audio_codec = AV_CODEC_ID_NONE;
	//	config.ffcodecdata.audio_bitrate = 128;
	//}
//}

//void BKE_ffmpeg_codec_settings_verify(MovieConfig& config)
//{
//    ffmpeg_set_expert_options(config);
//}

//bool BKE_ffmpeg_alpha_channel_is_supported(const MovieConfig& config)
//{
//    int codec = config.ffcodecdata.codec;
//
//	if (codec == AV_CODEC_ID_QTRLE)
//		return true;
//
//	if (codec == AV_CODEC_ID_PNG)
//		return true;
//
//	if (codec == AV_CODEC_ID_HUFFYUV)
//		return true;
//
//#ifdef FFMPEG_FFV1_ALPHA_SUPPORTED
//	if (codec == AV_CODEC_ID_FFV1)
//		return true;
//#endif
//
//	return false;
//}

void *BKE_ffmpeg_context_create(const MovieConfig& config )
{
	FFMpegContext *context;

	/* new ffmpeg data struct */
    void* pMemory = util_calloc(sizeof(FFMpegContext), "new ffmpeg context");
    context = new(pMemory)FFMpegContext();

    context->config = config;

	//context->ffmpeg_codec = AV_CODEC_ID_MPEG4;
	//context->ffmpeg_audio_codec = AV_CODEC_ID_NONE;
	//context->ffmpeg_video_bitrate = 1150;
	//context->ffmpeg_audio_bitrate = 128;
	//context->ffmpeg_gop_size = 12;
	//context->ffmpeg_autosplit = 0;
	context->ffmpeg_autosplit_count = 0;

	return context;
}

void BKE_ffmpeg_context_free(void *context_v)
{
    FFMpegContext *context = (FFMpegContext *) context_v;
	if (context) 
    {
        context->~FFMpegContext();
		util_free(context);
	}
}

ustring     movie_ffmpeg_guess_format(const char* pszExt)
{
    if (pszExt == nullptr || pszExt[0] == 0)
        return ustring();

    const AVOutputFormat *fmt = av_guess_format(NULL, pszExt, NULL);
    if (!fmt) {
        return ustring();
    }
    return ustring(fmt->name);
}

ustring     movie_ffmpeg_guess_codec(ustring uFormat, const char* pszExt)
{
    if (uFormat.empty() == true)
        return ustring();
    if (pszExt == nullptr || pszExt[0] == 0)
        return ustring();

    AVOutputFormat *fmt = av_guess_format(uFormat.c_str(), NULL, NULL);
    if (fmt == nullptr)
        return ustring();

    AVCodecID eAVCodecID = av_guess_codec(fmt, NULL, pszExt, NULL, AVMEDIA_TYPE_VIDEO);
    if (eAVCodecID == AV_CODEC_ID_NONE)
        return ustring();

    int query = avformat_query_codec(fmt, eAVCodecID, FF_COMPLIANCE_NORMAL);
    if (query <= 0)
        return ustring();

    const AVCodecDescriptor* codec_desc = avcodec_descriptor_get(eAVCodecID);
    if (codec_desc == nullptr)
        return ustring();

    if (codec_desc->type != AVMEDIA_TYPE_VIDEO)
        return ustring();

    if (codec_desc->name == nullptr || codec_desc->name[0] == 0)
        return ustring();

    return ustring(codec_desc->name);
}


bool        movie_ffmpeg_check_format_supported(ustring uFormat)
{
    if (uFormat.empty() == true)
        return false;

    const AVOutputFormat *fmt = av_guess_format(uFormat.c_str(), NULL, NULL);
    
    return fmt != nullptr;

}


bool        movie_ffmpeg_check_format_codec_compatible(ustring uFormat, ustring uCodec)
{
    if (uFormat.empty() == true || uCodec.empty() == true)
        return false;

    AVOutputFormat *fmt = av_guess_format(uFormat.c_str(), NULL, NULL);
    if (fmt == nullptr)
        return false;

    AVCodecID eAVCodecID = find_video_codec( uCodec.c_str() );
    if (eAVCodecID == AV_CODEC_ID_NONE)
        return false;

    int query = avformat_query_codec(fmt, eAVCodecID, FF_COMPLIANCE_NORMAL);
    if (query <= 0)
        return false;

    return true;
}


bool        movie_ffmpeg_check_codec_pixelformat_compatible(ustring uCodec, ustring uPixelFormat)
{
    if (uCodec.empty() == true)
        return false;
    if (uPixelFormat.empty() == true)
        return true;


    AVPixelFormat ePixFormat = av_get_pix_fmt(uPixelFormat.c_str());
    if (ePixFormat == AV_PIX_FMT_NONE)
        return false;

    const AVCodecDescriptor *desc;
    AVCodec *codec;

    codec = avcodec_find_encoder_by_name(uCodec.c_str());

    if (!codec && (desc = avcodec_descriptor_get_by_name(uCodec.c_str())))
    {
        codec = avcodec_find_encoder(desc->id);
    }

    if (codec == nullptr)
        return false;

    if (codec->type != AVMEDIA_TYPE_VIDEO)
        return false;

    const AVPixelFormat* pavPixFmt = codec->pix_fmts;
    if (pavPixFmt == nullptr)
        return true;
    while (*pavPixFmt != AV_PIX_FMT_NONE)
    {
        if (*pavPixFmt == ePixFormat)
            return true;
        pavPixFmt++;
    }
    return false;
}


CCL_NAMESPACE_END

#endif /* WITH_FFMPEG */
