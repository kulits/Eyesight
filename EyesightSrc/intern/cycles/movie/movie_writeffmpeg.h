

#ifndef __MOVIE_WRITEFFMPEG_H__
#define __MOVIE_WRITEFFMPEG_H__

/** \file BKE_writeffmpeg.h
 *  \ingroup bke
 */

#ifdef WITH_FFMPEG

#include "movie/movie_writeavi.h"

CCL_NAMESPACE_BEGIN

enum EImageFormat;


void IMB_ffmpeg_init(void);

int BKE_ffmpeg_start(void *context_v);
void BKE_ffmpeg_end(void *context_v);
int BKE_ffmpeg_append(void *context_v, int frame, int *pixels);
void BKE_ffmpeg_filepath_get(char *string, const MovieConfig& config);

void BKE_ffmpeg_preset_set(MovieConfig& config, int preset);
//void BKE_ffmpeg_image_type_verify(MovieConfig& config, EImageFormat imageformat);
//void BKE_ffmpeg_codec_settings_verify(MovieConfig& config);
//bool BKE_ffmpeg_alpha_channel_is_supported(const MovieConfig& config);

//void BKE_ffmpeg_property_del(const MovieConfig& config, void *type, void *prop_);

void *BKE_ffmpeg_context_create(const MovieConfig& config);
void BKE_ffmpeg_context_free(void *context_v);


ustring     movie_ffmpeg_guess_format(const char* pszExt);
ustring     movie_ffmpeg_guess_codec(ustring uFormat, const char* pszExt);
bool        movie_ffmpeg_check_format_supported(ustring uFormat);
bool        movie_ffmpeg_check_format_codec_compatible(ustring uFormat, ustring uCodec);
bool        movie_ffmpeg_check_codec_pixelformat_compatible(ustring uCodec, ustring uPixelFormat);

CCL_NAMESPACE_END

#endif



#endif

