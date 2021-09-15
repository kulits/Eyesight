#include <stdio.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

#include <boost/static_assert.hpp>


#include "util/util_types.h"
#include "jpeglib.h"
#include "jerror.h"
#include "jpeglib_stub_api.h"


CCL_NAMESPACE_BEGIN

static const uchar jpeg_default_quality = 75;
static uchar ibuf_quality;

int imb_is_a_jpeg(const unsigned char *mem)
{
	if ((mem[0] == 0xFF) && (mem[1] == 0xD8)) return 1;
	return 0;
}

/*----------------------------------------------------------
* JPG ERROR HANDLING
*---------------------------------------------------------- */

typedef struct my_error_mgr {
	struct jpeg_error_mgr pub;  /* "public" fields */

	jmp_buf setjmp_buffer;  /* for return to caller */
} my_error_mgr;

typedef my_error_mgr *my_error_ptr;

struct NeoGeo_Word {
	uchar pad1;
	uchar pad2;
	uchar pad3;
	uchar quality;
};
BOOST_STATIC_ASSERT(sizeof(struct NeoGeo_Word) == 4);


static void jpeg_error(j_common_ptr cinfo)
{
	my_error_ptr err = (my_error_ptr)cinfo->err;

	/* Always display the message */
	(*cinfo->err->output_message)(cinfo);

	/* Let the memory manager delete any temp files before we die */
	jpeg_destroy(cinfo);

	/* return control to the setjmp point */
	longjmp(err->setjmp_buffer, 1);
}


static void write_jpeg(struct jpeg_compress_struct *cinfo, int quality, const unsigned char* pointer )
{
	JSAMPLE *buffer = NULL;
	JSAMPROW row_pointer[1];
	uchar *rect;
	int x, y;
	char neogeo[128];
	struct NeoGeo_Word *neogeo_word;

	jpeg_start_compress(cinfo, true);

	strcpy(neogeo, "NeoGeo");
	neogeo_word = (struct NeoGeo_Word *)(neogeo + 6);
	memset(neogeo_word, 0, sizeof(*neogeo_word));
	neogeo_word->quality = quality;
	jpeg_write_marker(cinfo, 0xe1, (JOCTET *)neogeo, 10);
	//if (ibuf->metadata) {
	//	IDProperty *prop;
	//	/* key + max value + "Blender" */
	//	text = MEM_mallocN(530, "stamp info read");
	//	for (prop = ibuf->metadata->data.group.first; prop; prop = prop->next) {
	//		if (prop->type == IDP_STRING) {
	//			int text_len;
	//			if (!strcmp(prop->name, "None")) {
	//				jpeg_write_marker(cinfo, JPEG_COM, (JOCTET *)IDP_String(prop), prop->len + 1);
	//			}

	//			/*
	//			* The JPEG format don't support a pair "key/value"
	//			* like PNG, so we "encode" the stamp in a
	//			* single string:
	//			*	"Blender:key:value"
	//			*
	//			* The first "Blender" is a simple identify to help
	//			* in the read process.
	//			*/
	//			text_len = sprintf(text, "Blender:%s:%s", prop->name, IDP_String(prop));
	//			jpeg_write_marker(cinfo, JPEG_COM, (JOCTET *)text, text_len + 1);
	//		}
	//	}
	//	MEM_freeN(text);
	//}

	row_pointer[0] = new JSAMPLE[cinfo->input_components * cinfo->image_width];

	for (y = cinfo->image_height - 1; y >= 0; y--) 
	//for (y = 0; y < cinfo->image_height; y++)
	{
		rect = (uchar *)(pointer + y * cinfo->image_width * 4);
		buffer = row_pointer[0];

		for (x = 0; x < cinfo->image_width; x++) {
			*buffer++ = rect[0];
			*buffer++ = rect[1];
			*buffer++ = rect[2];
			rect += 4;
		}

		jpeg_write_scanlines(cinfo, row_pointer, 1);
	}

	jpeg_finish_compress(cinfo);
	delete[] row_pointer[0];
}


static int init_jpeg(FILE *outfile, struct jpeg_compress_struct *cinfo, int width, int height, int quality)
{
	if (quality <= 0) quality = jpeg_default_quality;
	if (quality > 100) quality = 100;

	jpeg_create_compress(cinfo);
	jpeg_stdio_dest(cinfo, outfile);

	cinfo->image_width = width;
	cinfo->image_height = height;

	cinfo->in_color_space = JCS_RGB;
	cinfo->input_components = 3;

	jpeg_set_defaults(cinfo);

	/* own settings */

	cinfo->dct_method = JDCT_FLOAT;
	jpeg_set_quality(cinfo, quality, true);

	return(0);
}


#ifdef _WIN32
int save_stdjpeg(const wchar_t *path, int width, int height, int quality, const unsigned char* pointer )
#else  _WIN32
int save_stdjpeg(const char *path, int width, int height, int quality, const unsigned char* pointer )
#endif _WIN32
{
	FILE *outfile;
	struct jpeg_compress_struct _cinfo, *cinfo = &_cinfo;
	struct my_error_mgr jerr;

#ifdef _WIN32
    if ((outfile = _wfopen(path, L"wb")) == NULL)
        return 0;
#else  _WIN32
	if ((outfile = fopen(path, "wb")) == NULL)
		return 0;
#endif  _WIN32

	cinfo->err = jpeg_std_error(&jerr.pub);
	jerr.pub.error_exit = jpeg_error;

	/* Establish the setjmp return context for jpeg_error to use. */
	if (setjmp(jerr.setjmp_buffer)) {
		/* If we get here, the JPEG code has signaled an error.
		* We need to clean up the JPEG object, close the input file, and return.
		*/
		jpeg_destroy_compress(cinfo);
		fclose(outfile);
#ifdef _WIN32
        _wremove(path);
#else  _WIN32
        remove(path);
#endif  _WIN32
		return 0;
	}

	init_jpeg(outfile, cinfo, width, height, quality);

	write_jpeg(cinfo, quality, pointer);

	fclose(outfile);
	jpeg_destroy_compress(cinfo);

	return 1;
}

CCL_NAMESPACE_END