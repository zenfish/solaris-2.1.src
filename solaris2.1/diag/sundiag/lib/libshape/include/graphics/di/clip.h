#ident "@(#)clip.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * CLIPVEC.H
 *
 * Macros and constants for vector and polygon view clipping.
 */

#ifndef	_SH_CLIP_VEC_H

typedef	Unsgn8	outcode;


#define	P1_CLIPPED	1
#define	P2_CLIPPED	2

#define	INCOMING	0x100
#define	OUTGOING	0x200

/*
 * The value here HAS TO MATCH with CTX_CLIP_XXX defines in sh_CTX.h 
 * file. 
 */

#define	CLIP_ACCEPT	0
#define	CLIPPED		1

#define	CLIP_LEFT	0x01
#define	CLIP_RIGHT	0x02
#define	CLIP_TOP	0x04
#define	CLIP_BOTTOM	0x08
#define CLIP_BACK	0x10
#define CLIP_FRONT	0x20
#define CLIP_ALL        0x3F
#define CLIP_REJECT     0x40

#define CLIP_DIM_2D	0
#define CLIP_DIM_H	2

#define	NONE_CACHED	0
#define	DY_OVER_DX	1
#define	DX_OVER_DY	2

/*
 * Compute outcode for different types of edges.
 */
#define	Vector_Outcode(X,Y, clip_plane, OC) {			\
	if ((X) < (FB_clip_xminf)) (OC) = CLIP_LEFT;		\
	else if ((X) > (FB_clip_xmaxf)) (OC) = CLIP_RIGHT;	\
	else (OC) = CLIP_ACCEPT;				\
	if ((Y) < (FB_clip_yminf)) (OC) |= CLIP_TOP;		\
	else if ((Y) > (FB_clip_ymaxf)) (OC) |= CLIP_BOTTOM;	\
	OC &= clip_plane; 					\
}


#ifndef	SH_CLIP_FRACT
/*
 * Perform all clipping in single precision floating point.
 */

#define	Clip_Vec_Vertical(X1,Y1,X2,Y2,V,X,Y) {			\
	if ((Y1) == (Y2)) (Y) = (Y1);				\
	else  (Y) = (Y1) + (dy_over_dx * ((V) - (X1)));		\
	(X) = (V); }


#define	Clip_Vec_Horizontal(X1,Y1,X2,Y2,H,X,Y) {		\
	if ((X1) == (X2)) (X) = (X1);				\
	else  (X) = (X1) + (((H) - (Y1)) / dy_over_dx);		\
	(Y) = (H); }


#define	Clip_Edge_Vertical(X1,Y1,X2,Y2,V,X,Y) {			\
	if ((Y1) == (Y2)) (Y) = (Y1);				\
	else							\
	   (Y) = (Y1)+((((Y2)-(Y1))/((X2)-(X1)))*((V)-(X1)));	\
	(X) = (V); }


#define	Clip_Edge_Horizontal(X1,Y1,X2,Y2,H,X,Y) {		\
	if ((X1) == (X2)) (X) = (X1);				\
	else							\
	   (X) = (X1)+((((X2)-(X1))/((Y2)-(Y1)))*((H)-(Y1)));	\
	(Y) = (H); }



#else	/* SH_CLIP_FRACT */

/*
 * Perform all clipping in 32 bit fixed point (fract).
 */

#define	Clip_Vec_Vertical(X1,Y1,X2,Y2,V,X,Y) {				\
	if ((Y1) == (Y2)) (Y) = (Y1);					\
	else (Y) = vfradd((Y1),frmul(dy_over_dx, vfrsub((V),(X1))));	\
/* this assignment must be last in case X is X1 or X2 */		\
	(X) = (V); }


#define	Clip_Vec_Horizontal(X1,Y1,X2,Y2,H,X,Y) {			\
	if ((X1) == (X2)) (X) = (X1);					\
	else (X) = vfradd((X1), vfrdiv(vfrsub((H),(Y1)),dy_over_dx));	\
/* this assignment must be last in case Y is Y1 or Y2 */		\
	(Y) = (H); }


#define	Clip_Edge_Vertical(X1,Y1,X2,Y2,V,X,Y) {			\
	if ((Y1) == (Y2)) (Y) = (Y1);				\
	else							\
	   (Y) = vfradd ((Y1), vfrmul (vfrdiv(vfrsub((Y2),(Y1)),\
			 vfrsub((X2),(X1))),vfrsub((V),(X1))));	\
	/* this assignment must be last in case X is X1 or X2 */\
	(X) = (V); }

#define	Clip_Edge_Horizontal(X1,Y1,X2,Y2,H,X,Y) {			\
	if ((X1) == (X2)) (X) = (X1);					\
	else								\
	   (X) = vfradd ((X1),(vfrmul (vfrdiv(vfrsub((X2),(X1)),	\
			 vfrsub((Y2),(Y1))), vfrsub((H),(Y1)))));	\
/* this assignment must be last in case Y is Y1 or Y2 */		\
	(Y) = (H); }


#endif	/* SH_CLIP_FRACT */


#define	_SH_CLIP_VEC_H


#endif	/* _SH_CLIP_VEC_H */
