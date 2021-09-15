
#ifndef __UTIL_BLI_VEC_TYPES_H__
#define __UTIL_BLI_VEC_TYPES_H__

#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

/* types */

/** vector of two shorts. */
//typedef struct vec2s {
//    short x, y;
//} vec2s;

/** vector of two floats. */
//typedef struct vec2f {
//    float x, y;
//} vec2f;

/* not used at the moment */
/*
typedef struct vec2i {
int x, y;
} vec2i;

typedef struct vec2d {
double x, y;
} vec2d;

typedef struct vec3i {
int x, y, z;
} vec3i;
*/
//typedef struct vec3f {
//    float x, y, z;
//} vec3f;
/*
typedef struct vec3d {
double x, y, z;
} vec3d;

typedef struct vec4i {
int x, y, z, w;
} vec4i;

typedef struct vec4f {
float x, y, z, w;
} vec4f;

typedef struct vec4d {
double x, y, z, w;
} vec4d;
*/

/** integer rectangle. */
typedef struct rcti {
    int xmin, xmax;
    int ymin, ymax;
} rcti;

/** float rectangle. */
typedef struct rctf {
    float xmin, xmax;
    float ymin, ymax;
} rctf;


CCL_NAMESPACE_END
#endif  /* __UTIL_VEC_TYPES_H__ */
