
 
#ifndef __UTIL_BLI_WINSTUFF_H__
#define __UTIL_BLI_WINSTUFF_H__

/** \file BLI_winstuff.h
 *  \ingroup bli
 *  \brief Compatibility-like things for windows.
 */

#ifndef _WIN32
#  error "This include is for Windows only!"
#endif

#define WIN32_LEAN_AND_MEAN

#ifndef WIN32_SKIP_HKEY_PROTECTION
#  undef HKEY
#  define HKEY WIN32_HKEY  /* prevent competing definitions */
#  include <windows.h>
#  undef HKEY
#else
#  include <windows.h>
#endif

#undef near
#undef far
#undef rad
#undef rad1
#undef rad2
#undef rad3
#undef vec
#undef rect
#undef rct1
#undef rct2

#define near clipsta
#define far clipend

#undef small

// These definitions are also in BLI_math for simplicity

//#ifdef __cplusplus
//extern "C" {
//#endif

#define _USE_MATH_DEFINES
#define MAXPATHLEN MAX_PATH

#ifndef S_ISREG
#  define S_ISREG(x) (((x) & _S_IFREG) == _S_IFREG)
#endif
#ifndef S_ISDIR
#  define S_ISDIR(x) (((x) & _S_IFDIR) == _S_IFDIR)
#endif

/* defines for using ISO C++ conformant names */
#if !defined(_MSC_VER) || _MSC_VER < 1900
#  define snprintf _snprintf
#endif

#if defined(_MSC_VER)
#  define	R_OK	4
#  define	W_OK	2
// not accepted by access() on windows
//#  define	X_OK	1
#  define	F_OK	0
#endif

#include <stdio.h>

CCL_NAMESPACE_BEGIN

typedef unsigned int mode_t;

/* use functions that take a 64 bit offset for files larger than 4GB */

#define fseek(stream, offset, origin) _fseeki64(stream, offset, origin)
#define ftell(stream) _ftelli64(stream)
#define lseek(fd, offset, origin) _lseeki64(fd, offset, origin)
#define tell(fd) _telli64(fd)




//#ifndef _SSIZE_T_
//#  define _SSIZE_T_
///* python uses HAVE_SSIZE_T */
//#  ifndef HAVE_SSIZE_T
//#    define HAVE_SSIZE_T 1
//typedef long ssize_t;
//#  endif
//#endif

struct dirent {
	int d_ino;
	int d_off;
	unsigned short d_reclen;
	char *d_name;
};

/* intentionally opaque to users */
typedef struct __dirstream DIR;

DIR *opendir(const char *path);
struct dirent *readdir(DIR *dp);
int closedir(DIR *dp);

//void RegisterBlendExtension(void);
void get_default_root(char *root);
int check_file_chars(char *filename);
const char *dirname(char *path);

//int BLI_getInstallationDir(char *str);

CCL_NAMESPACE_END

//#ifdef __cplusplus
//}
//#endif



#endif /* __BLI_WINSTUFF_H__ */

