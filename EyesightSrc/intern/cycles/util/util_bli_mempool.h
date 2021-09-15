#ifndef __UTIL_BLI_MEMPOOL_H__
#define __UTIL_BLI_MEMPOOL_H__

/** \file BLI_mempool.h
 *  \ingroup bli
 */

//#ifdef __cplusplus
//extern "C"
//{
//#endif

//#include "BLI_compiler_attrs.h"
#include "util/util_bli_compiler_attrs.h"

CCL_NAMESPACE_BEGIN

struct BLI_mempool;
struct BLI_mempool_chunk;

typedef struct BLI_mempool BLI_mempool;

BLI_mempool *BLI_mempool_create(unsigned int esize, unsigned int totelem,
                                unsigned int pchunk, unsigned int flag) ATTR_MALLOC ATTR_WARN_UNUSED_RESULT;
void        *BLI_mempool_alloc(BLI_mempool *pool) ATTR_MALLOC ATTR_WARN_UNUSED_RESULT ATTR_NONNULL(1);
void        *BLI_mempool_calloc(BLI_mempool *pool) ATTR_MALLOC ATTR_WARN_UNUSED_RESULT ATTR_NONNULL(1);
void         BLI_mempool_free(BLI_mempool *pool, void *addr) ATTR_NONNULL(1, 2);
void         BLI_mempool_clear_ex(BLI_mempool *pool,
                                  const int totelem_reserve) ATTR_NONNULL(1);
void         BLI_mempool_clear(BLI_mempool *pool) ATTR_NONNULL(1);
void         BLI_mempool_destroy(BLI_mempool *pool) ATTR_NONNULL(1);
int          BLI_mempool_count(BLI_mempool *pool) ATTR_NONNULL(1);
void        *BLI_mempool_findelem(BLI_mempool *pool, unsigned int index) ATTR_WARN_UNUSED_RESULT ATTR_NONNULL(1);

void        BLI_mempool_as_table(BLI_mempool *pool, void **data) ATTR_NONNULL(1, 2);
void      **BLI_mempool_as_tableN(BLI_mempool *pool, const char *allocstr) ATTR_MALLOC ATTR_WARN_UNUSED_RESULT ATTR_NONNULL(1, 2);
void        BLI_mempool_as_array(BLI_mempool *pool, void *data) ATTR_NONNULL(1, 2);
void       *BLI_mempool_as_arrayN(BLI_mempool *pool, const char *allocstr) ATTR_MALLOC ATTR_WARN_UNUSED_RESULT ATTR_NONNULL(1, 2);

#ifndef NDEBUG
void        BLI_mempool_set_memory_debug(void);
#endif

/** iteration stuff.  note: this may easy to produce bugs with **/
/* private structure */
typedef struct BLI_mempool_iter {
	BLI_mempool *pool;
	struct BLI_mempool_chunk *curchunk;
	unsigned int curindex;
} BLI_mempool_iter;

/* flag */
enum {
	BLI_MEMPOOL_NOP = 0,
	/** allow iterating on this mempool.
	 *
	 * \note this requires that the first four bytes of the elements never begin with 'free' (FREEWORD).
	 * \note order of iteration is only assured to be the order of allocation when no chunks have been freed.
	 */
	BLI_MEMPOOL_ALLOW_ITER = (1 << 0),
};

void  BLI_mempool_iternew(BLI_mempool *pool, BLI_mempool_iter *iter) ATTR_NONNULL();
void *BLI_mempool_iterstep(BLI_mempool_iter *iter) ATTR_WARN_UNUSED_RESULT ATTR_NONNULL();


CCL_NAMESPACE_END

//#ifdef __cplusplus
//}
//#endif

#endif  /* __UTIL_MEMPOOL_H__ */
