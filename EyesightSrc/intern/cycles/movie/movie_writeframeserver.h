

#ifndef __MOVIE_WRITEFRAMESERVER_H__
#define __MOVIE_WRITEFRAMESERVER_H__

/** \file BKE_writeframeserver.h
 *  \ingroup bke
 */

#ifdef WITH_FRAMESERVER

#include "movie/movie_writeavi.h"

CCL_NAMESPACE_BEGIN

int BKE_frameserver_start(void *context_v, MovieConfig& config, const char *suffix);
void BKE_frameserver_end(void *context_v);
int BKE_frameserver_append(void *context_v, MovieConfig& config, int frame, int *pixels, const char* suffix);
int BKE_frameserver_loop(void *context_v, const MovieConfig& config);
void *BKE_frameserver_context_create(void);
void BKE_frameserver_context_free(void *context_v);

CCL_NAMESPACE_END

#endif // WITH_FRAMESERVER

#endif

