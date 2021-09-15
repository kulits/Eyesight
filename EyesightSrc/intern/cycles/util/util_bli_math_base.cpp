

/** \file blender/blenlib/intern/math_base.c
 *  \ingroup bli
 */

//#include "BLI_math.h"

//#include "BLI_strict_flags.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_math_base.h"
#include "util/util_bli_strict_flags.h"  /* keep last */

CCL_NAMESPACE_BEGIN

int pow_i(int base, int exp)
{
	int result = 1;
	BLI_assert(exp >= 0);
	while (exp) {
		if (exp & 1) {
			result *= base;
		}
		exp >>= 1;
		base *= base;
	}

	return result;
}

/* from python 3.1 floatobject.c
 * ndigits must be between 0 and 21 */
double double_round(double x, int ndigits)
{
	double pow1, pow2, y, z;
	if (ndigits >= 0) {
		pow1 = pow(10.0, (double)ndigits);
		pow2 = 1.0;
		y = (x * pow1) * pow2;
		/* if y overflows, then rounded value is exactly x */
		if (!isfinite(y))
			return x;
	}
	else {
		pow1 = pow(10.0, (double)-ndigits);
		pow2 = 1.0; /* unused; silences a gcc compiler warning */
		y = x / pow1;
	}

	z = round(y);
	//if (fabs(y - z) == 0.5)
    double yz = y - z;
    if ( yz == 0.5 || yz == -0.5)
		/* halfway between two integers; use round-half-even */
		z = 2.0 * round(y / 2.0);

	if (ndigits >= 0)
		z = (z / pow2) / pow1;
	else
		z *= pow1;

	/* if computation resulted in overflow, raise OverflowError */
	return z;
}

CCL_NAMESPACE_END