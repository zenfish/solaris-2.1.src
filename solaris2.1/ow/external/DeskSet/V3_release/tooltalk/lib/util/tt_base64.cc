/*
 *
 * tt_base64.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

static	char	base64_chars[] =
	"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_-";

static  char	base64_values[256];
static	int	base64_values_initialized = 0;

/*
 * _tt_base64_encode(i) -- convert number to base-64 character string
 *
 * Purpose: Convert an long value (typically a time) to a "base-64"
 *   representation.  Return a pointer to static storage containing
 *   the representation, not including any leading zeroes.
 */
const char *
_tt_base64_encode(unsigned long i)
{
	static char retval[7];
	char *c = &retval[5];

	if (i==0) return "0";
	
	while (i>0) {
		*c-- = base64_chars[i & 077];
		i >>= 6;
	}
	return c+1;
}

/*
 * _tt_base64_decode(i) -- convert base-64 character string to number
 *
 * Purpose: Convert a string in a "base-64"
 *   representation to an unsigned long.
 */
unsigned long
_tt_base64_decode(const char *s)
{
	int c,v;
	unsigned long r;

	// It's too hard to type in intializers for the base64_values
	// so we check and init it the fist time. 

	if (!base64_values_initialized) {
		// First set all values to an illegal value
		// so we can detect illegal chars
		base64_values_initialized = 1;
		for (c=0; c<sizeof(base64_values); ++c) {
			base64_values[c] = 64;
		}
		for (c=0; c<sizeof(base64_chars); ++c) {
			base64_values[base64_chars[c]] = c;
		}
	}

	r = 0;
	while (c = *s++) {
		v = base64_values[c];
		if (v==64) {	// illegal char, quit early
			return r;
		} else {
			r = (r<<6)+v;
		}
	}
	return r;
}

