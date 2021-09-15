#ifndef __UTIL_BLI_ALLOCA_H__
#define __UTIL_BLI_ALLOCA_H__

/** \file BLI_alloca.h
 *  \ingroup bli
 *
 * Defines alloca and utility macro BLI_array_alloca
 */

/* BLI_array_alloca / alloca */

#include "util/util_defines.h"

#if defined(__GNUC__) || defined(__clang__)
#if defined(__cplusplus) && (__cplusplus > 199711L)
#define BLI_array_alloca(arr, realsize) \
	(decltype(arr))alloca(sizeof(*arr) * (realsize))
#else
#define BLI_array_alloca(arr, realsize) \
	(TYPEOF(arr))alloca(sizeof(*arr) * (realsize))
#endif
#else
#define BLI_array_alloca(arr, realsize) \
	alloca(sizeof(*arr) * (realsize))
#endif

#endif /* __BLI_ALLOCA_H__ */
