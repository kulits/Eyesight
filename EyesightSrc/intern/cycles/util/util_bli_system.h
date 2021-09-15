

#ifndef __UTIL_BLI_SYSTEM_H__
#define __UTIL_BLI_SYSTEM_H__

#include <stdio.h>

/** \file BLI_system.h
 *  \ingroup bli
 */

CCL_NAMESPACE_BEGIN

int BLI_cpu_support_sse2(void);
void BLI_system_backtrace(FILE *fp);

CCL_NAMESPACE_END

/* getpid */
#ifdef WIN32
#  define BLI_SYSTEM_PID_H <process.h>
#else
#  define BLI_SYSTEM_PID_H <unistd.h>
#endif



#endif  /* __UTIL_SYSTEM_H__ */
