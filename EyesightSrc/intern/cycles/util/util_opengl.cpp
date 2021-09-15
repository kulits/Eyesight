#ifdef WITH_CYCLES_OPENGL

#include "util/util_opengl.h"
#include <math.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

CCL_NAMESPACE_BEGIN

float glaGetOneFloat(int param)
{
    GLfloat v;
    glGetFloatv(param, &v);
    return v;
}

inline int min_ii(int a, int b)
{
    return (a < b) ? a : b;
}

inline float max_ff(float a, float b)
{
    return (a > b) ? a : b;
}

void glaRasterPosSafe2f(float x, float y, float known_good_x, float known_good_y)
{
    GLubyte dummy = 0;

    /* As long as known good coordinates are correct
    * this is guaranteed to generate an ok raster
    * position (ignoring potential (real) overflow
    * issues).
    */
    glRasterPos2f(known_good_x, known_good_y);

    /* Now shift the raster position to where we wanted
    * it in the first place using the glBitmap trick.
    */
    glBitmap(0, 0, 0, 0, x - known_good_x, y - known_good_y, &dummy);
}


void glaDrawBox(int xmin, int xmax, int ymin, int ymax)
{
    unsigned char cp[3] = { 128, 128, 128 };

    glColor3ubv(cp);

    /* left bottom corner */
    glBegin(GL_LINE_STRIP);
    glVertex2f(xmin, ymin);
    glVertex2f(xmax, ymin);
    glVertex2f(xmax, ymax);
    glVertex2f(xmin, ymax);
    glVertex2f(xmin, ymin);
    glEnd();

}


void glaDrawPixelsSafe(float x, float y, int img_w, int img_h, int row_w, int format, int type, void *rect)
{
    float xzoom = glaGetOneFloat(GL_ZOOM_X);
    float yzoom = glaGetOneFloat(GL_ZOOM_Y);

    /* The pixel space coordinate of the intersection of
    * the [zoomed] image with the origin.
    */
    float ix = -x / xzoom;
    float iy = -y / yzoom;

    /* The maximum pixel amounts the image can be cropped
    * at the lower left without exceeding the origin.
    */
    int off_x = floor(max_ff(ix, 0.0f));
    int off_y = floor(max_ff(iy, 0.0f));

    /* The zoomed space coordinate of the raster position
    * (starting at the lower left most unclipped pixel).
    */
    float rast_x = x + off_x * xzoom;
    float rast_y = y + off_y * yzoom;

    GLfloat scissor[4];
    int draw_w, draw_h;

    /* Determine the smallest number of pixels we need to draw
    * before the image would go off the upper right corner.
    *
    * It may seem this is just an optimization but some graphics
    * cards (ATI) freak out if there is a large zoom factor and
    * a large number of pixels off the screen (probably at some
    * level the number of image pixels to draw is getting multiplied
    * by the zoom and then clamped). Making sure we draw the
    * fewest pixels possible keeps everyone mostly happy (still
    * fails if we zoom in on one really huge pixel so that it
    * covers the entire screen).
    */
    glGetFloatv(GL_SCISSOR_BOX, scissor);
    draw_w = min_ii(img_w - off_x, ceil((scissor[2] - rast_x) / xzoom));
    draw_h = min_ii(img_h - off_y, ceil((scissor[3] - rast_y) / yzoom));

    if (draw_w > 0 && draw_h > 0) {
        /* Don't use safe RasterPos (slower) if we can avoid it. */
        if (rast_x >= 0 && rast_y >= 0) {
            glRasterPos2f(rast_x, rast_y);
        }
        else {
            glaRasterPosSafe2f(rast_x, rast_y, 0, 0);
        }

        glPixelStorei(GL_UNPACK_ROW_LENGTH, row_w);
        if (format == GL_LUMINANCE || format == GL_RED) {
            if (type == GL_FLOAT) {
                const float *f_rect = (float *)rect;
                glDrawPixels(draw_w, draw_h, format, type, f_rect + (off_y * row_w + off_x));
            }
            else if (type == GL_INT || type == GL_UNSIGNED_INT) {
                const int *i_rect = (int *)rect;
                glDrawPixels(draw_w, draw_h, format, type, i_rect + (off_y * row_w + off_x));
            }
        }
        else { /* RGBA */
            if (type == GL_FLOAT) {
                const float *f_rect = (float *)rect;
                glDrawPixels(draw_w, draw_h, format, type, f_rect + (off_y * row_w + off_x) * 4);
            }
            else if (type == GL_UNSIGNED_BYTE) {
                unsigned char *uc_rect = (unsigned char *)rect;
                glDrawPixels(draw_w, draw_h, format, type, uc_rect + (off_y * row_w + off_x) * 4);
            }
        }

        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }
}


CCL_NAMESPACE_END

#endif /* WITH_CYCLES_OPENGL */