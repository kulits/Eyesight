#ifndef __JPEGLIB_STUB_MULTI_H__
#define __JPEGLIB_STUB_MULTI_H__

CCL_NAMESPACE_BEGIN

#ifdef _WIN32
extern int save_stdjpeg(const wchar_t *path, int width, int height, int quality, const unsigned char* pointer);
#else  _WIN32
extern int save_stdjpeg(const char *path, int width, int height, int quality, const unsigned char* pointer);
#endif _WIN32

CCL_NAMESPACE_END

#endif // __JPEGLIB_STUB_MULTI_H__