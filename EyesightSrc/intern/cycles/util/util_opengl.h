/*
 * Copyright 2011-2013 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef __UTIL_OPENGL_H__
#define __UTIL_OPENGL_H__

#ifdef WITH_CYCLES_OPENGL

/* OpenGL header includes, used everywhere we use OpenGL, to deal with
 * platform differences in one central place. */

#ifdef WITH_GLEW_MX
#  include "glew-mx.h"
#else
#  include <GL/glew.h>
#  define mxCreateContext() glewInit()
#  define mxMakeCurrentContext(x) (x)
#endif

//{{ robobeg: 2018-03-07

CCL_NAMESPACE_BEGIN

float glaGetOneFloat(int param);
void glaRasterPosSafe2f(float x, float y, float known_good_x, float known_good_y);
void glaDrawBox(int xmin, int xmax, int ymin, int ymax);
void glaDrawPixelsSafe(float x, float y, int img_w, int img_h, int row_w, int format, int type, void *rect);

CCL_NAMESPACE_END

//}} robobeg: 2018-03-07

#endif /* WITH_CYCLES_OPENGL */

#endif /* __UTIL_OPENGL_H__ */
