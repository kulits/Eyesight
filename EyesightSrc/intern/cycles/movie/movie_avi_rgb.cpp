

/** \file blender/avi/intern/avi_rgb.c
 *  \ingroup avi
 *
 * This is external code. Converts rgb-type avi-s.
 */

#include <stdlib.h>
#include <string.h>

//#include "MEM_guardedalloc.h"
#include "util/util_aligned_malloc.h"

#include "movie/movie_avi.h"
#include "movie/movie_avi_rgb.h"

#include "movie/movie_writeavi.h"

//#include "IMB_imbuf.h"

CCL_NAMESPACE_BEGIN

/* implementation */

void *avi_converter_from_avi_rgb(AviMovie *movie, int stream, unsigned char *buffer, size_t *size)
{
	unsigned char *buf;
	AviBitmapInfoHeader *bi;
	short bits = 32;
	
	(void)size; /* unused */

	bi = (AviBitmapInfoHeader *) movie->streams[stream].sf;
	if (bi) bits = bi->BitCount;

	if (bits == 16) {
		unsigned short *pxl;
		unsigned char *to;
#ifdef __BIG_ENDIAN__
		unsigned char  *pxla;
#endif

        buf = (unsigned char *) imb_alloc_pixels(movie->header->Height, movie->header->Width, 3, sizeof(unsigned char), "fromavirgbbuf");

		if (buf) {
			size_t y = movie->header->Height;
			to = buf;

			while (y--) {
				pxl = (unsigned short *) (buffer + y * movie->header->Width * 2);
				
#ifdef __BIG_ENDIAN__
				pxla = (unsigned char *)pxl;
#endif

				size_t x = movie->header->Width;
				while (x--) {
#ifdef __BIG_ENDIAN__
					int i = pxla[0];
					pxla[0] = pxla[1];
					pxla[1] = i;

					pxla += 2;
#endif

					*(to++) = ((*pxl >> 10) & 0x1f) * 8;
					*(to++) = ((*pxl >> 5) & 0x1f) * 8;
					*(to++) = (*pxl & 0x1f) * 8;
					pxl++;
				}
			}
		}

		util_free(buffer);
		
		return buf;
	}
	else {
		buf = (unsigned char*) imb_alloc_pixels(movie->header->Height, movie->header->Width, 3, sizeof(unsigned char),  "fromavirgbbuf");
	
		if (buf) {
			size_t rowstride = movie->header->Width * 3;
			if ((bits != 16) && (movie->header->Width % 2)) rowstride++;

			for (size_t y = 0; y < movie->header->Height; y++) {
				memcpy(&buf[y * movie->header->Width * 3], &buffer[((movie->header->Height - 1) - y) * rowstride], movie->header->Width * 3);
			}

			for (size_t y = 0; y < (size_t)movie->header->Height * (size_t)movie->header->Width * 3; y += 3) {
				int i = buf[y];
				buf[y] = buf[y + 2];
				buf[y + 2] = i;
			}
		}

		util_free(buffer);

		return buf;
	}
}

void *avi_converter_to_avi_rgb(AviMovie *movie, int stream, unsigned char *buffer, size_t *size)
{
	unsigned char *buf;

	(void)stream; /* unused */

	size_t rowstride = movie->header->Width * 3;
	/* AVI files has uncompressed lines 4-byte aligned */
	rowstride = (rowstride + 3) & ~3;

	*size = movie->header->Height * rowstride;
	buf = (unsigned char*) util_malloc(*size, "toavirgbbuf");

	for (size_t y = 0; y < movie->header->Height; y++) {
		memcpy(&buf[y * rowstride], &buffer[((movie->header->Height - 1) - y) * movie->header->Width * 3], movie->header->Width * 3);
	}

	for (size_t y = 0; y < movie->header->Height; y++) {
		for (size_t x = 0; x < movie->header->Width * 3; x += 3) {
			int i = buf[y * rowstride + x];
			buf[y * rowstride + x] = buf[y * rowstride + x + 2];
			buf[y * rowstride + x + 2] = i;
		}
	}

	util_free(buffer);

	return buf;
}

CCL_NAMESPACE_END