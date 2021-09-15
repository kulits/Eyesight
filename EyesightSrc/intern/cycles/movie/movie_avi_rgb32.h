

/** \file blender/avi/intern/avi_rgb32.h
 *  \ingroup avi
 */

#ifndef __MOVIE_AVI_RGB32_H__
#define __MOVIE_AVI_RGB32_H__

CCL_NAMESPACE_BEGIN

void *avi_converter_from_rgb32(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);
void *avi_converter_to_rgb32(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);

CCL_NAMESPACE_END

#endif /* __MOVIE_AVI_RGB32_H__ */
