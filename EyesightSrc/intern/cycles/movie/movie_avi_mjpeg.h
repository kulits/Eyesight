

/** \file blender/avi/intern/avi_mjpeg.h
 *  \ingroup avi
 */

#ifndef __MOVIE_AVI_MJPEG_H__
#define __MOVIE_AVI_MJPEG_H__

CCL_NAMESPACE_BEGIN

void *avi_converter_from_mjpeg(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);
void *avi_converter_to_mjpeg(AviMovie *movie, int stream, unsigned char *buffer, size_t *size);

CCL_NAMESPACE_END

#endif /* __AVI_MJPEG_H__ */
