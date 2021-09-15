

/** \file blender/blenlib/intern/math_vector.c
 *  \ingroup bli
 */

//#include "BLI_math.h"
#include "util/util_bli_math_vector.h"
//#include "util/util_bli_math_rotation.h"

//#include "BLI_strict_flags.h"
#include "util/util_bli_strict_flags.h"  /* keep last */

//******************************* Interpolation *******************************/

CCL_NAMESPACE_BEGIN

/* find closest point to p on line through (l1, l2) and return lambda,
* where (0 <= lambda <= 1) when cp is in the line segment (l1, l2)
*/
float closest_to_line_v3(float r_close[3], const float p[3], const float l1[3], const float l2[3])
{
    float h[3], u[3], lambda;
    sub_v3_v3v3(u, l2, l1);
    sub_v3_v3v3(h, p, l1);
    lambda = dot_v3v3(u, h) / dot_v3v3(u, u);
    r_close[0] = l1[0] + u[0] * lambda;
    r_close[1] = l1[1] + u[1] * lambda;
    r_close[2] = l1[2] + u[2] * lambda;
    return lambda;
}

float closest_to_line_v2(float r_close[2], const float p[2], const float l1[2], const float l2[2])
{
    float h[2], u[2], lambda;
    sub_v2_v2v2(u, l2, l1);
    sub_v2_v2v2(h, p, l1);
    lambda = dot_v2v2(u, h) / dot_v2v2(u, u);
    r_close[0] = l1[0] + u[0] * lambda;
    r_close[1] = l1[1] + u[1] * lambda;
    return lambda;
}

CCL_NAMESPACE_END

/** \} */
