#ifndef __UTIL_BLI_COMPILER_COMPAT_H__
#define __UTIL_BLI_COMPILER_COMPAT_H__

/** \file BLI_compiler_compat.h
 *  \ingroup bli
 *
 * Use to help with cross platform portability.
 */

#include "util/util_defines.h"

#if defined(_MSC_VER)
#  define __func__ __FUNCTION__
#  define alloca _alloca
#endif

#if defined(__cplusplus) && ((__cplusplus >= 201103L) || defined(_MSC_VER))
#  define HAS_CPP11_FEATURES
#endif

//#if (defined(__GNUC__) || defined(__clang__)) && defined(HAS_CPP11_FEATURES)
//extern "C++" {
//	/* Some magic to be sure we don't have reference in the type. */
//	template<typename T> static inline T decltype_helper(T x) { return x; }
//#  define typeof(x) decltype(decltype_helper(x))
//}
//#endif

/* little macro so inline keyword works */
#if defined(_MSC_VER)
#  define BLI_INLINE static __forceinline
#else
#  define BLI_INLINE static inline __attribute__((always_inline)) __attribute__((__unused__))
#endif

#endif  /* __UTIL_COMPILER_COMPAT_H__ */
