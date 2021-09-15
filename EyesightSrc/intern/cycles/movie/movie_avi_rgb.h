

/** \file blender/avi/intern/avi_rgb.h
 *  \ingroup avi
 */

#ifndef __MOVIE_AVI_RGB_H__
#define __MOVIE_AVI_RGB_H__

CCL_NAMESPACE_BEGIN

void *avi_converter_from_avi_rgb(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);
void *avi_converter_to_avi_rgb(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);

CCL_NAMESPACE_END

#endif /* __MOVIE_AVI_RGB_H__ */
