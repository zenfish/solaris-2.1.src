/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPUTILS_H
#define _XGLI_SWPUTILS_H

#pragma ident	"@(#)SwpUtils.h	1.16	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h"
//
//  Clip status flags
//
#define XGLI_INSIDE		0
#define XGLI_OUTSIDE		1
#define XGLI_CLIPPED		2
#define XGLI_SMALL_BOX		4

//
//  Clip plane outcode flags
//
#define XGLI_CLIP_LEFT		0x01
#define XGLI_CLIP_RIGHT		0x02
#define XGLI_CLIP_TOP		0x04
#define XGLI_CLIP_BOTTOM	0x08
#define XGLI_CLIP_HITHER	0x10
#define XGLI_CLIP_YON		0x20
#define XGLI_CLIP_WNEG		0x40


// Maximum number of Spans in XglSwpCtx[23]d::spanList
#define SWP_MAX_SPAN	100

// TODO: Move all flags from PrimData.h to here
#define XGLI_PROCESS_FLAG_FACE_DIST_FOR_LIGHTING  0x800
//
//  Compute the process flags (lighting/face+dist etc.)
//
#define XGLI_SET_PROCESS_FLAGS(ctx, front, back, process_flags) {              \
    Xgl_boolean              front_lighting, back_lighting;                    \
                                                                               \
    process_flags = 0;                                                         \
    front_lighting = front->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||\
                     front->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX; \
    back_lighting = back->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||  \
                    back->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX;   \
                                                                               \
    if (ctx->getSurfFaceDistinguish())                                         \
        process_flags |= XGLI_PROCESS_FLAG_FACE_DIST;                          \
    if (front_lighting)                                                        \
        process_flags |= XGLI_PROCESS_FLAG_FACE_DIST_FOR_LIGHTING;             \
                                                                               \
    if (front_lighting ||                                                      \
        (back_lighting && (process_flags & XGLI_PROCESS_FLAG_FACE_DIST)))      \
	process_flags |= XGLI_PROCESS_FLAG_LIGHTING;                           \
                                                                               \
    if (ctx->getSurfFaceCull() != XGL_CULL_OFF) {                              \
        process_flags |= XGLI_PROCESS_FLAG_FACE_CULL;                          \
        process_flags &= ~XGLI_PROCESS_FLAG_FACE_DIST;                         \
        process_flags &= ~XGLI_PROCESS_FLAG_FACE_DIST_FOR_LIGHTING;            \
    }                                                                          \
}

// FLOOR functions to return Xgl_sgn32

inline Xgl_sgn32 
XGLI_FLOOR_INT(const double& x)
{
    return (x >= 0.0 ? (Xgl_sgn32) x :
                (x == (double) (Xgl_sgn32) x ? (Xgl_sgn32) x :
                        -(Xgl_sgn32) (-(x - 1.0))));
}

inline Xgl_sgn32 
XGLI_FLOOR_INT(const float& x)
{
    return (x >= 0.0 ? (Xgl_sgn32) x :
                (x == (float) (Xgl_sgn32) x ? (Xgl_sgn32) x :
                        -(Xgl_sgn32) (-(x - 1.0))));
}


//
//  Load the mc_to_cc xform (in a matrix pointed to by "m") into registers
//
#define XGLI_LOAD_MC_TO_CC(m)	{	\
    m00 = (*m)[0][0]; m01 = (*m)[0][1]; m02 = (*m)[0][2]; m03 = (*m)[0][3]; \
    m10 = (*m)[1][0]; m11 = (*m)[1][1]; m12 = (*m)[1][2]; m13 = (*m)[1][3]; \
    m20 = (*m)[2][0]; m21 = (*m)[2][1]; m22 = (*m)[2][2]; m23 = (*m)[2][3]; \
    m30 = (*m)[3][0]; m31 = (*m)[3][1]; m32 = (*m)[3][2]; m33 = (*m)[3][3]; \
}

//
// Load in the sparse cc_to_dc transform (just scale/xlate)
//
#define XGLI_LOAD_CC_TO_DC(m)	{	\
    xs = (*m)[0][0]; ys = (*m)[1][1]; zs = (*m)[2][2];	\
    xf = (*m)[3][0]; yf = (*m)[3][1]; zf = (*m)[3][2];	\
}

#define XGLI_LOAD_MC_TO_DC(m)	{	\
    m00 = (*m)[0][0]; m01 = (*m)[0][1];	\
    m10 = (*m)[1][0]; m11 = (*m)[1][1];	\
    m20 = (*m)[2][0]; m21 = (*m)[2][1];	\
}

//
//  Transform a point from MC3 to CC4
//
#define XGLI_TRANSFORM_MC3_TO_CC(pt, xx, yy, zz, ww) {	\
    xx = pt->x*m00 + pt->y*m10 + pt->z*m20 + m30;	\
    yy = pt->x*m01 + pt->y*m11 + pt->z*m21 + m31;	\
    zz = pt->x*m02 + pt->y*m12 + pt->z*m22 + m32;	\
    ww = pt->x*m03 + pt->y*m13 + pt->z*m23 + m33;	\
};


#define XGLI_TRANSFORM_MC4_TO_CC(pt, xx, yy, zz, ww) {	\
    xx = pt->x*m00 + pt->y*m10 + pt->z*m20 + pt->w*m30;	\
    yy = pt->x*m01 + pt->y*m11 + pt->z*m21 + pt->w*m31;	\
    zz = pt->x*m02 + pt->y*m12 + pt->z*m22 + pt->w*m32;	\
    ww = pt->x*m03 + pt->y*m13 + pt->z*m23 + pt->w*m33;	\
};


#define XGLI_TRANSFORM_MC2_TO_DC(pt, xx, yy) {	\
    xx = pt->x*m00 + pt->y*m10 + m20;		\
    yy = pt->x*m01 + pt->y*m11 + m21;		\
};


#define XGLI_TRANSFORM_MC2W_TO_DC(pt, xx, yy, ww) {	\
    xx = pt->x*m00 + pt->y*m10 + pt->w*m20;	\
    yy = pt->x*m01 + pt->y*m11 + pt->w*m21;	\
    ww = pt->x*m02 + pt->y*m12 + pt->w*m22;	\
};

#define XGLI_W_DIVIDE_F2H(xx, yy, ww)	{	\
    if (ww == 0.0)	\
	ww = 1.0e-30;	\
    xx /= ww;		\
    yy /= ww;		\
}

#define XGLI_W_DIVIDE_I2H(xx, yy, ww)	{	\
    float   wf = ww;	\
    XGLI_W_DIVIDE_F2H(xx, yy, wf);	\
}

//
//  Transform a point from CC4 to DC3
//
#define XGLI_TRANSFORM_CC_TO_DC(dest, xx, yy, zz, ww) {	\
\
    float   w_inv = 1.0 / ww;				\
\
    dest->x = xx * w_inv * xs + xf;	\
    dest->y = yy * w_inv * ys + yf;	\
    (dest++)->z = zz * w_inv * zs + zf;	\
}


#define XGLI_SAVE_POINT(dest, xx, yy) {	\
    dest->x = xx;	\
    (dest++)->y = yy;	\
}


//
//  Calculate a 6bit clip code for a point in CC4
//  (Since CC is Z-towards (ie. neg at the back), then we need to
//  reverse the sense of the Z clip flags.)
//
#define XGLI_CALCULATE_CLIP_CODE(cc, xx, yy, zz, ww) {	\
\
    float   w_neg = -ww;	\
\
    cc = 0;				\
    if (xx < w_neg)			\
	cc |= XGLI_CLIP_LEFT;		\
    else if (xx > ww)			\
	cc |= XGLI_CLIP_RIGHT;		\
    if (yy < w_neg)			\
	cc |= XGLI_CLIP_TOP;		\
    else if (yy > ww)			\
	cc |= XGLI_CLIP_BOTTOM;		\
    if ((cplanes & XGL_CLIP_ZMAX) && zz < w_neg)   \
	cc |= XGLI_CLIP_HITHER;		\
    else if ((cplanes & XGL_CLIP_ZMIN) && zz > ww) \
	cc |= XGLI_CLIP_YON;		\
}

//
//  Calculate the same but for 4bit (2d)
//
#define XGLI_CALCULATE_4BIT_CLIP_CODE(cc, xx, yy) {	\
\
    cc = 0;				\
    if (xx < xmin)			\
	cc |= XGLI_CLIP_LEFT;		\
    else if (xx > xmax)			\
	cc |= XGLI_CLIP_RIGHT;		\
    if (yy < ymin)			\
	cc |= XGLI_CLIP_TOP;		\
    else if (yy > ymax)			\
	cc |= XGLI_CLIP_BOTTOM;		\
}

#define XGLI_CALCULATE_7BIT_CLIP_CODE(cc, xx, yy, zz, ww) {	\
    XGLI_CALCULATE_CLIP_CODE(cc, xx, yy, zz, ww)	\
    if (ww < 0.0)	\
	cc |= XGLI_CLIP_WNEG;	\
}

//
//  dot product of two vectors (Xgl_pt_f3d*)'s
//
#define XGLI_DOT_PRODUCT(a, b) ((a)->x*(b)->x + (a)->y*(b)->y + (a)->z*(b)->z)

//
//  Is this normal front or back facing?
//
#define XGLI_FACE_PROCESS(norm, pt, flag) {	\
    if (persp) {			\
	ev.x = pt->x - eye.x;		\
	ev.y = pt->y - eye.y;		\
	ev.z = pt->z - eye.z;		\
    }					\
    flag = (XGLI_DOT_PRODUCT(norm, &ev) < 0.0);	\
}

#endif  /* _XGLI_SWPUTILS_H */
