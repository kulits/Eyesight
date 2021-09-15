#ifndef __UTIL_BLI_GSQUEUE_H__
#define __UTIL_BLI_GSQUEUE_H__

/** \file BLI_gsqueue.h
 *  \ingroup bli
 */

CCL_NAMESPACE_BEGIN

typedef struct _GSQueue GSQueue;

GSQueue    *BLI_gsqueue_new(size_t elem_size);
bool        BLI_gsqueue_is_empty(GSQueue *gq);
int         BLI_gsqueue_size(GSQueue *gq);
void        BLI_gsqueue_peek(GSQueue *gq, void *r_item);
void        BLI_gsqueue_pop(GSQueue *gq, void *r_item);
void        BLI_gsqueue_push(GSQueue *gq, const void *item);
void        BLI_gsqueue_pushback(GSQueue *gq, const void *item);
void        BLI_gsqueue_free(GSQueue *gq);

CCL_NAMESPACE_END

#endif /* __UTIL_GSQUEUE_H__ */
