/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UTILS_H
#define _XGLI_UTILS_H

#pragma ident   "@(#)utils.h 1.8     92/10/23 SMI"        /* SOURCE       */

#include <math.h>
#include <xgl/xgl.h>
#include <stdlib.h>

class XglPrimData;
class XglPixRect;
class XglPixRectMem;
class XglCmap;
class XglRaster;
class XglContext;


/////////////
// Macros: //
/////////////


// XGLI_MAX(a, b), XGLI_MIN(a, b)
//	Return the max or min of the two arguments, respectively.
#define XGLI_MAX(a, b)        ( ((a) > (b)) ? (a) : (b) )
#define XGLI_MIN(a, b)        ( ((a) < (b)) ? (a) : (b) )


// XGLI_DELETE(p)
//	Free's the memory pointed at by 'p' (using "delete") and
//	sets the pointer to 0
//
// XGLI_DELETE_ARRAY(p)
//	Analogous to above, but works for an array of objects
#define XGLI_DELETE(p)        if ((p) != NULL) { delete (p); (p) = NULL;}
#define XGLI_DELETE_ARRAY(p)  if ((p) != NULL) { delete [] (p); (p) = NULL;}

#ifdef _SOLARIS1
#  define XGLI_FREE(p)          free((char*)(p))
#else
#  define XGLI_FREE(p)          free((void*)(p))
#endif

// XGLI_INCR(p, type, amount), XGLI_DECR(p, type, amount)
//	In-place increment, or decrement the given pointer by the
//	specified amount in bytes.  Useful for stepping through
//	internal-point lists where "amount" is the stepSize.
//
// XGLI_CONST_INCR(p, type, amount)
//      Same as XGLI_INCR() with const casting for const type*
//
// XGLI_OFFSET(p, amount)
//	Like above, but not in-place.  Use a negative "amount" to
//	step backwards.

#define XGLI_INCR(p, type, n) (p) = (type)(((char*)(p))+(n))
#define XGLI_CONST_INCR(p, type, n) (p) = (type)(((const char*)(p))+(n))
#define XGLI_DECR(p, type, n) (p) = (type)(((char*)(p))-(n))
#define XGLI_OFFSET(p, n)     (((char*)(p))+(n))


// XGLI_ASSERT(e)
//	print error message if e is not true.  XGL_DBG only.
#ifdef	XGL_DBG
#define	XGLI_ASSERT(e)	if( !(e) ) \
  fprintf(stderr, "yak! assertion failed \"%s\" at %s:%d\n",	\
	#e, __FILE__,__LINE__)
#else
#define	XGLI_ASSERT(e)
#endif

// XGLI_FABS(a)
//	Absolute value for floating-point variables.
//	Note: C++ compiler often has problems making this inline
//	when it appears more than once in an expression so use
//	a macro instead of an inline function.
//
//inline double XGLI_FABS(const double a) { return (a < 0.0) ? -a : a; }
#define XGLI_FABS(a)    (((a) < 0.0) ? -(a) : (a))



// Get the absolute value
#define XGLI_ABS(value) ((value) > 0 ? (value) : -(value))

// XGLI_EQUAL_ZERO(value,tolerance)
//	Floating-point comparison to 0.0 +|- epsilon tolerance 
//	to allow for round-off error.
//	Note: C++ compiler often has problems making this inline
//	when it appears more than once in an expression so use
//	a macro instead of an inline function.
//
//inline Xgl_boolean XGLI_EQUAL_ZERO (double value, double tolerance)
//{
//   return ( XGLI_FABS (value) < tolerance );
//}
#define XGLI_EQUAL_ZERO(value,tolerance) (XGLI_FABS(value) < (tolerance))

// XGLI_FLOAT_PRECISION
// Relative floating-point precision.  This is a suggested value for
// the tolerance in XGLI_EQUAL_ZERO.
//
const double		XGLI_FLOAT_PRECISION		= 1.0e-5;


//////////////////////
// Inline functions //
//////////////////////


// Infinity definition
//     note: Please include the appropriate infinity() for non
//     sparc architectures
#ifdef XGL_CC21
    union Xgl_inf {
        unsigned u[2];
        double   d;
    };
static Xgl_inf Inf;
#else
    static const union {
	unsigned u[2];		/* assumes 32-bit unsigned */
	double d;
    } Inf = {
#if defined(sparc)		/* any big-endian IEEE 754 machine */
	0x7ff00000, 0x0
#elif defined(i386)		/* any little-endian IEE 754 machine */
	0x0, 0x7ff00000
#endif
    };
#endif
 
inline double XGLI_INFINITY(void) {
#ifdef XGL_CC21
#if defined(sparc)
        Inf.u[0] = 0x7ff00000;
        Inf.u[1] = 0x0;
#elif defined(i386)
        Inf.u[0] = 0x0;
        Inf.u[1] = 0x7ff00000;
#endif
#endif
    return Inf.d;
}


// Color utilities
inline 
void XGLI_FRONT_COLOR (Xgl_color& color)
{
    color.index = 1;     // this sets color.rgb.r to a very small value
    color.rgb.g = 1.0;
    color.rgb.b = 0.0;
}

inline 
void XGLI_BACK_COLOR (Xgl_color& color)
{
    color.rgb.r = 0.0;   // this sets color.index to 0 as well
    color.rgb.g = 0.0;
    color.rgb.b = 0.0;
}

inline 
void XGLI_WHITE_RGB (Xgl_color& color)
{
    color.rgb.r = 1.0;
    color.rgb.g = 1.0;
    color.rgb.b = 1.0;
}

inline
Xgl_boolean XGLI_RGB_NOT_EQUAL(Xgl_color_rgb a_rgb, Xgl_color_rgb b_rgb) 
{
        return  ((a_rgb.r != b_rgb.r) ||
                 (a_rgb.g != b_rgb.g) ||
                 (a_rgb.b != b_rgb.b)
                );
}

inline
Xgl_boolean XGLI_COLOR_NOT_EQUAL(Xgl_color a, Xgl_color b, Xgl_color_type color_type) 
{
        return (color_type == XGL_COLOR_INDEX)?
                (a.index != b.index) :
                XGLI_RGB_NOT_EQUAL(a.rgb, b.rgb);
}

inline double
XGLI_FLOOR(const double& x)
{
    return (double) (x >= 0.0 ? (Xgl_sgn32) x :
		(x == (double) (Xgl_sgn32) x ? (Xgl_sgn32) x :
			-(Xgl_sgn32) (-(x - 1.0))));
}

inline float
XGLI_FLOOR(const float& x)
{
    return (float) (x >= 0.0 ? (Xgl_sgn32) x :
		(x == (float) (Xgl_sgn32) x ? (Xgl_sgn32) x :
			-(Xgl_sgn32) (-(x - 1.0))));
}

inline double
XGLI_FRACT(const double& x)
{
    return (x - XGLI_FLOOR(x));
}

inline float
XGLI_FRACT(const float& x)
{
    return (x - XGLI_FLOOR(x));
}


// Pattern offset calculation

inline void 
XGLI_CALC_BAL_LPAT_OFFSET_NCLIP (
    Xgl_usgn32& offset,
    Xgl_usgn32 x0,
    Xgl_usgn32 y0,
    Xgl_usgn32 x1,
    Xgl_usgn32 y1,
    Xgl_usgn32 tot_len,
    Xgl_usgn32 dash0_half_len)
{
    Xgl_sgn32 dx, dy, seg_len;
    float  half_seg_len_fl;
    dx = (Xgl_sgn32)(x1) - (Xgl_sgn32)(x0);
    dx = XGLI_ABS((int) dx);
    dy = (Xgl_sgn32)(y1) - (Xgl_sgn32)(y0);
    dy = XGLI_ABS((int) dy);
    seg_len = XGLI_MAX(dx, dy);
    half_seg_len_fl = (float)seg_len / 2.0;
    (offset) = (dash0_half_len) - fmod (half_seg_len_fl, (tot_len));
    if ((offset) < 0.0)
        (offset) += (tot_len);
}


#define XGLI_CALC_PAT_OFFSET(pat_style, bal_dash, pat_data, lastnpix, pat_len, vector)                                            \
        {                                                               \
        if(pat_style == XGL_LPAT_FIXED_OFFSET)                          \
            vector.pat_offset = (vector.pat_offset + lastnpix) % pat_len; \
        else if(bal_dash == XGL_LPAT_BAL_DASH_0)                        \
            XGLI_CALC_BAL_LPAT_OFFSET_NCLIP(                            \
                vector.pat_offset, vector.p1->x,                       \
                vector.p1->y, vector.p2->x,                           \
                vector.p2->y, pat_len,                                 \
                ((Xgl_usgn32)pat_data[0])>>1);                          \
        else if(bal_dash == XGL_LPAT_BAL_DASH_1)                        \
            XGLI_CALC_BAL_LPAT_OFFSET_NCLIP(                            \
                vector.pat_offset, vector.p1->x,                       \
                vector.p1->y, vector.p2->x,                           \
                vector.p2->y, pat_len,                                 \
                (Xgl_usgn32)pat_data[0] +                               \
                (((Xgl_usgn32)pat_data[1])>>1));                        \
        }

//////////////////////
// Extern functions //
//////////////////////

extern	void
XgliUtGetMaskAndRopFunc(Xgl_rop_mode     rop,
                        Xgl_usgn32 (**func)(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32)
		);

extern	int
XgliUtDecomposePgon(Xgl_facet_type	facet_type,
		    Xgl_facet*          facet,
 		    Xgl_usgn32          num_in_pt_lists,
		    Xgl_pt_list*        in_pl,
		    Xgl_usgn32*         num_out_pt_lists,
		    Xgl_pt_list**       out_pl,
   		    Xgl_color_type      color_type,
                    Xgl_pt_f3d*         d_c_normal,
                    Xgl_geom_normal     geom_normal_type,
                    Xgl_boolean         normal_flip);

extern	int
XgliUtDecomposeNsiPgon(Xgl_facet_type  facet_type,
		       Xgl_facet*      facet,
                       Xgl_usgn32      num_in_pt_lists,
                       Xgl_pt_list*    in_pl,
                       Xgl_usgn32*     num_out_pt_lists,
                       Xgl_pt_list**   out_pl,
                       Xgl_color_type  color_type,
                       Xgl_pt_f3d*     d_c_normal,
                       Xgl_geom_normal geom_normal_type,
                       Xgl_boolean     normal_flip);
		       


#endif /* _XGLI_UTILS_H */
