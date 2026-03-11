#ident "@(#)vec_typ.h	23.3 91/07/07 LIBSHAPES/INCLUDE/MEM SMI"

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
 * vec_typ.h
 *
 * This file includes constant and type definitions which apply
 * to all the platforms supported by the drawing primitives 
 * for the shapes library. 
 */

#ifndef	_SH_VEC_TYP

#ifndef	swap_coord
#define swap_coord(a, b, c)          	\
    {	c = a;                      	\
	a = b;                      	\
	b = c;			     	\
    }
#endif	/* swap_coord */
     
#define min_coord(a, b) (((a) <= (b)) ? (a) : (b))
#define max_coord(a, b) (((a) >= (b)) ? (a) : (b))

/*
 * Code returned by the clipping routine
 */
#define VECTOR_REJECT	-1
#define VECTOR_ACCEPT	0

/*
 * Bresenham parameter control block
 */
typedef struct bres_cb
{
	Sgn32	x1;		/* x starting point */
	Sgn32	y1;		/* y starting point */
	Sgn32	x2;		/* x stopping point */
	Sgn32	y2;		/* y stopping point */
	Sgn32	dx;		/* absolute value of (x2-x1) */
	Sgn32	dy;		/* absolute value of (y2-y1) */
	Sgn32	xmin;		/* xmin of clipping box */
	Sgn32	ymin;		/* ymin of clipping box */
	Sgn32	xmax;		/* xmax of clipping box */
	Sgn32	ymax;		/* ymas of clipping box */
	Sgn32	err;		/* initial bresenham error */
	Sgn32	count;		/* number of pixels in the line */
	Unsgn8	oct;		/* octant */
	Unsgn8	del_head;	/* pixels were chopped off beginning */ 
	Unsgn8	del_tail;	/* pixels were chopped off end */
} BRES_CB;

/*
 * macros for building rectangular shapes
 */
#define RECT_DATA(ptr, xleft, xright, ytop, ybottom)	\
       {						\
	*((ENTRY *)ptr++) = ytop;			\
	*((ENTRY *)ptr++) = ybottom + 1;		\
	*((ENTRY *)ptr++) = xleft;			\
	*((ENTRY *)ptr++) = xright + 1;			\
	*((ENTRY *)ptr++) = X_EOL;			\
       }

#define END_DATA(ptr)					\
       {						\
	*((ENTRY *)ptr++) = Y_EOL;			\
       }

#define	_SH_VEC_TYP
#endif	/* _SH_VEC_TYP */
