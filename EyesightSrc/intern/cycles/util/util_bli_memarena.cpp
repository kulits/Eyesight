

/** \file blender/blenlib/intern/BLI_memarena.c
 *  \ingroup bli
 *  \brief Memory arena ADT.
 *  \section aboutmemarena Memory Arena
 *
 * Memory arena's are commonly used when the program
 * needs to quickly allocate lots of little bits of data,
 * which are all freed at the same moment.
 *
 * \note Memory can't be freed during the arenas lifetime.
 */

#include <stdlib.h>
#include <string.h>

//#include "MEM_guardedalloc.h"
#include "util/util_guarded_allocator.h"
//#include "BLI_utildefines.h"
//#include "BLI_memarena.h"
//#include "BLI_linklist.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_memarena.h"
#include "util/util_bli_linklist.h"
#include "util/util_bli_strict_flags.h"  /* keep last */

//#ifdef WITH_MEM_VALGRIND
//#  include "valgrind/memcheck.h"
//#endif

CCL_NAMESPACE_BEGIN

struct MemArena {
	unsigned char *curbuf;
	const char *name;
	LinkNode *bufs;

	size_t bufsize, cursize;
	size_t align;

	bool use_calloc;
};

MemArena *BLI_memarena_new(const size_t bufsize, const char *name)
{
    MemArena *ma = (MemArena *) util_calloc(sizeof(*ma), "memarena");

	ma->bufsize = bufsize;
	ma->align = 8;
	ma->name = name;

//#ifdef WITH_MEM_VALGRIND
//	VALGRIND_CREATE_MEMPOOL(ma, 0, false);
//#endif

	return ma;
}

void BLI_memarena_use_calloc(MemArena *ma)
{
	ma->use_calloc = 1;
}

void BLI_memarena_use_malloc(MemArena *ma)
{
	ma->use_calloc = 0;
}

void BLI_memarena_use_align(struct MemArena *ma, const size_t align)
{
	/* align should be a power of two */
	ma->align = align;
}

void BLI_memarena_free(MemArena *ma)
{
	BLI_linklist_freeN(ma->bufs);

//#ifdef WITH_MEM_VALGRIND
//	VALGRIND_DESTROY_MEMPOOL(ma);
//#endif

    util_free(ma);
}

/* amt must be power of two */
#define PADUP(num, amt) (((num) + ((amt) - 1)) & ~((amt) - 1))

/* align alloc'ed memory (needed if align > 8) */
static void memarena_curbuf_align(MemArena *ma)
{
	unsigned char *tmp;

	tmp = (unsigned char *)PADUP((intptr_t)ma->curbuf, (int)ma->align);
	ma->cursize -= (size_t)(tmp - ma->curbuf);
	ma->curbuf = tmp;
}

void *BLI_memarena_alloc(MemArena *ma, size_t size)
{
	void *ptr;

	/* ensure proper alignment by rounding
	 * size up to multiple of 8 */
	size = PADUP(size, ma->align);

	if (UNLIKELY(size > ma->cursize)) {
		if (size > ma->bufsize - (ma->align - 1)) {
			ma->cursize = PADUP(size + 1, ma->align);
		}
		else {
			ma->cursize = ma->bufsize;
		}

        ma->curbuf = (unsigned char*) (ma->use_calloc ? util_calloc : util_malloc)(ma->cursize, ma->name);
		BLI_linklist_prepend(&ma->bufs, ma->curbuf);
		memarena_curbuf_align(ma);
	}

	ptr = ma->curbuf;
	ma->curbuf += size;
	ma->cursize -= size;

//#ifdef WITH_MEM_VALGRIND
//	VALGRIND_MEMPOOL_ALLOC(ma, ptr, size);
//#endif

	return ptr;
}

void *BLI_memarena_calloc(MemArena *ma, size_t size)
{
	void *ptr;

	/* no need to use this function call if we're calloc'ing by default */
	BLI_assert(ma->use_calloc == false);

	ptr = BLI_memarena_alloc(ma, size);
	memset(ptr, 0, size);

	return ptr;
}

/**
 * Clear for reuse, avoids re-allocation when an arena may
 * otherwise be free'd and recreated.
 */
void BLI_memarena_clear(MemArena *ma)
{
	if (ma->bufs) {
		unsigned char *curbuf_prev;
		size_t curbuf_used;

		if (ma->bufs->next) {
			BLI_linklist_freeN(ma->bufs->next);
			ma->bufs->next = NULL;
		}

		curbuf_prev = ma->curbuf;
		ma->curbuf = (unsigned char*) ma->bufs->link;
		memarena_curbuf_align(ma);

		/* restore to original size */
		curbuf_used = (size_t)(curbuf_prev - ma->curbuf);
		ma->cursize += curbuf_used;

		if (ma->use_calloc) {
			memset(ma->curbuf, 0, curbuf_used);
		}
	}

//#ifdef WITH_MEM_VALGRIND
//	VALGRIND_DESTROY_MEMPOOL(ma);
//	VALGRIND_CREATE_MEMPOOL(ma, 0, false);
//#endif

}

CCL_NAMESPACE_END
