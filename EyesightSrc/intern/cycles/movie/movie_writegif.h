#ifndef __MOVIE_WRITEGIF_H__
#define __MOVIE_WRITEGIF_H__

#ifdef WITH_GIF

#include "movie/movie_writeavi.h"

CCL_NAMESPACE_BEGIN

int movie_gif_start(void *context_v, MovieConfig& config, const char *suffix);
void movie_gif_end(void *context_v);
int movie_gif_append(void *context_v, MovieConfig& config, int frame, int *pixels, const char* suffix);
void *movie_gif_context_create(void);
void movie_gif_context_free(void *context_v); 
void movie_gif_filepath_get(char* string, const MovieConfig& config, const char *suffix);

CCL_NAMESPACE_END

#endif //WITH_GIF

#endif __MOVIE_WRITEGIF_H__