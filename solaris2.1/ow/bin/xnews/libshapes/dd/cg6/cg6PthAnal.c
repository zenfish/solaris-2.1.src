#ifndef lint 
static char sccsid[] = "@(#)cg6PthAnal.c 23.10 91/04/02 Copyright 1988 Sun Micro";
#endif 

/**********
 *
 *
 *	@@@@    @@@   @@@@@  @   @   @@@   @   @   @@@   @
 *	@   @  @   @    @    @   @  @   @  @@  @  @   @  @
 *	@@@@   @@@@@    @    @@@@@  @@@@@  @ @ @  @@@@@  @
 *	@      @   @    @    @   @  @   @  @  @@  @   @  @
 *	@      @   @    @    @   @  @   @  @   @  @   @  @@@@@
 *
 *	PATHANAL           - Lego Path Analysis Pipelines
 *	sh_lg_path_analyze - Analyzes a path for runs of like opcodes
 *	sh_lg_vec_A        - Analyzed vector pipeline (no PATH_CLOSExx)
 *	sh_lg_hol_A        - Analyzed hollow pipeline (PATH_CLOSExx OK)
 *	sh_lg_area_A       - Analyzed area pipeline
 *
 * Optimizations:
 * The code to render vectors directly to the TEC has been
 * optimized to do CPU operations during the TEC transformation time.
 * Things are kept in register whenever possible.
 * Currently, this code is optimized for the 68020 and sparc platforms.
 *
 * The code to draw a polyline (consecutive PT_LINE_B2D opcodes)
 * loads the next coordinates into register variables X and Y while the
 * TEC is transforming the previous coordinates. Looping overhead and
 * checking the type of the next opcode is also somewhat overlapped 
 * with the TEC transformation:
 *
 * The 68020 version looks like this:
 *
 *	while (--count != -1)
 *	  {
 *	   x = *pptr++; y = *pptr;
 *	   if (*statp < 0) goto lab2a;
 * lab2b:  *addr = y; *(addr - 1) = x;
 *	   pptr = (Sgn32 *) ((char *) pptr + point_size);
 *	  }
 *
 * The sparc version looks like this:
 *
 *	x = *pptr++; y = *pptr;
 *	do
 *	  {
 *	   do
 *	     {
 *	      count--;
 *	      *addr = y; *(addr - 1) = x;
 *	      pptr = (Sgn32 *) ((char *) pptr + point_size);
 *	      x = *pptr++; y = *pptr;
 *	     } while (((status = *statp) | count) >= 0);
 *	   while (status & FBC_DRAW_STATUS_FULL) status = *statp;
 *	  } while ((status | count) >= 0);
 *
 **********/
#include <stdio.h>
#include "di/shapes.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "di/pt_uns.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h"
#include "lg_trans.h"
#include "anal_pt.h"

extern	PATH_POINT *sh_lg_curve_vec_disp();
extern	PATH_POINT *sh_lg_curve_area_disp();
static  PATH_POINT *start;      /* start of path */
static  PATH_POINT *clipstart;  /* start of unclipped path */

#define LG_CHECK_CLOSE_ON_MOVE(fbc, out) { \
	if (FB_hol_close == (HOL_CM | HOL_MV | HOL_ON)) \
		LG_CLOSE_HOLLOW(fbc, out); \
	FB_hol_close |= HOL_MV; \
}

#define SET_COUNT(pmp, groupp, lab) 			\
{							\
	switch(pmp->b.count)				\
	{						\
	   default: break;				\
	   case  1: pmp->b.dd |= SINGLE; goto lab;	\
	   case  2: pmp->b.dd |= TRI; goto lab;		\
	   case  3: pmp->b.dd |= QUAD; 			\
lab:							\
	   if (groupp && groupp->b.dd == pmp->b.dd)	\
	     {						\
	       if (groupp != pmp)			\
		  {					\
		    if( ++groupp->b.count >= 255)	\
			groupp = pptr;			\
		  }					\
	          else groupp->b.count = 1;		\
	     }						\
	     else					\
	     {						\
	       groupp = pptr;				\
	       pmp->b.count = 1;			\
	     }						\
	}						\
}


#ifndef	NO_PATH_ANALYSIS
#ifndef	NO_RTM
/*****
 *
 * sh_lg_path_analyze(path, ctx)
 * Analysis the path before rendering it.  The low-order 16
 * bits of the path opcode is the point type.  The high order
 * 16 bits are used on MOVE_B2D and MOVEREL_B2D opcodes to 
 * indicate how may consecutive LINE_B2D/LINEREL_B2D opcodes
 * follow.
 * The MOVE ore MOVEREL opcode can only be followed by one or
 * more LINE opcodes, or one or more LINEREL opcodes.
 * The LINE and LINEREL opcodes cannot be intermixed.
 * eg. In the case M/MR, L, L, LR, the count for the MOVE/MOVEREL
 * will be 2.
 *
 * notes:
 * This is the only place where path_analysis is examined or set.
 * It is cleared when the contents of a path are cleared.
 * It is the offset of the last path that was analyzed.
 *
 *****/
sh_lg_path_analyze(path, ctx)
	PATH	path;
	CONTEXT	ctx;
{
FAST	LEGO_POINT *pptr;
FAST	LEGO_POINT *mp, *lp, *groupp = 0, *pmp = 0;
FAST	Unsgn16	 cg6_op, line_op;
FAST	Unsgn8	flag3d = 0;
	LEGO_POINT tmpcp;

	mp = &tmpcp;
	pptr = (LEGO_POINT *)Get_Path(path, path_start) + path->path_analysis;
	path->path_analysis = path->path_cur;
	FOREVER switch (pptr->b.t)
       {
	case PT_MOVE_B2D: pptr->b.dd = MB2D; goto linesw;
	case PT_MOVE_F2D: pptr->b.dd = MF2D; goto linesw;
	case PT_MOVE_B3D: pptr->b.dd = MB3D; flag3d = 1; goto linesw;
	case PT_MOVE_F3D: pptr->b.dd = MF3D; flag3d = 1; goto linesw;

linesw:
	if(pmp)
	   SET_COUNT(pmp, groupp, g1)
	else
	   groupp = pptr;

	pmp = mp = pptr;
	switch ((++pptr)->b.t)
       {
	default:
	mp->b.dd = NO_ANAL;
	break;

	case PT_LINE_B2D: cg6_op = LB2D; goto lineseq;
	case PT_LINEREL_B2D: cg6_op = LRB2D; goto lineseq;
	case PT_LINE_F2D: cg6_op = LF2D; goto lineseq;
	case PT_LINEREL_F2D: cg6_op = LRF2D; goto lineseq;

	case PT_LINE_B3D: cg6_op = LB3D; flag3d = 1; goto lineseq;
	case PT_LINEREL_B3D: cg6_op = LRB3D; flag3d = 1; goto lineseq;
	case PT_LINE_F3D: cg6_op = LF3D; flag3d = 1; goto lineseq;
	case PT_LINEREL_F3D: cg6_op = LRF3D; flag3d = 1; goto lineseq;
/*
 * Process sequence of line opcodes.
 * The number of line opcodes in the sequence is stored in the
 * move opcode and in the first line opcode.
 * mp -> move opcode preceding this sequence
 * lp, pptr -> first line opcode in the sequence
 * line_op = Line opcode (from path, PT_LINExxx)
 * cg6_op = Analyzed path opcode corresponding to line opcode
 */
lineseq:
	mp->b.count = 0;
	mp->b.dd |= cg6_op;
line:	(lp = pptr)->b.dd = cg6_op;
	lp->b.count = 0;
	line_op = pptr->b.t;
	do
	  { 
	   if (mp->b.count == FBC_COUNT_MAX)
	     {
	      if (lp) lp->b.count = mp->b.count;
	      (mp = pptr)->b.dd = cg6_op;
	      mp->b.count = 0;
	      lp = NULL;
	     }
	   (mp->b.count)++;
	   (++pptr)->b.dd = NO_ANAL;
	  }
	while (pptr->b.t == line_op);
	if (lp) lp->b.count = mp->b.count;
	}
	break;

	UNSUPPORTED_POINTS
	case PATH_END: 
	pptr->b.dd = NO_ANAL;
	if (flag3d) path->path_flags |= PATH_HAS_3D;
	if (pmp)
	   SET_COUNT(pmp, groupp, g2)
	return;

	case PT_LINE_B2D:
	cg6_op = LB2D | LSEQ;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINEREL_B2D:
	cg6_op = LRB2D | LSEQ;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINE_F2D:
	cg6_op = LF2D | LSEQ;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINEREL_F2D:
	cg6_op = LRF2D | LSEQ;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINE_B3D:
	cg6_op = LB3D | LSEQ;
	flag3d = 1;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINEREL_B3D:
	cg6_op = LRB3D | LSEQ;
	flag3d = 1;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINE_F3D:
	cg6_op = LF3D | LSEQ;
	flag3d = 1;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PT_LINEREL_F3D:
	cg6_op = LRF3D | LSEQ;
	flag3d = 1;
	mp = pptr;
	pmp = groupp = 0;
	goto line;

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;

	case PATH_SURFACE:
	pptr->b.dd = NO_ANAL;
	++pptr;
	groupp = 0;
	break;

	case PT_CURVE_B2D:
	case PT_CURVE_F2D:
	case PT_CURVE_B3D:
	case PT_CURVE_F3D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2H:
	case PT_CURVE_B3H:
	case PT_CURVE_F3H:
	pmp = 0;
	pptr++->b.dd = NO_ANAL;
	groupp = 0;
	break;

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	default:
	mp =  &tmpcp;

	case COL_RGB:
	case COL_HSV:
	case COL_INDEX:
	pptr++->b.dd = NO_ANAL;
	if (pmp) {
	   switch (pptr->b.t)
           {
	   case PT_MOVE_B2D: 
	   case PT_MOVE_F2D:
	   case PT_MOVE_B3D:
	   case PT_MOVE_F3D:
	   case PT_MOVEREL_B2D: 
	   case PT_MOVEREL_F2D:
	   case PT_MOVEREL_B3D:
	   case PT_MOVEREL_F3D:
	     SET_COUNT(pmp, groupp, g3)
	     pmp = 0;
	     break;
	   default : break;
           }
	}
	groupp = 0;
	break;
       } /* FOREVER */
}

/****
 *
 * sh_lg_vec_A(ctx, pptr)
 * Render analyzed path as thin vectors. Assumes:
 *	CTX_SHADE_OFF (no hollow, closure ignored)
 *	CTX_LINE_STYLE = NULL (not patterned lines)
 *	CTX_LINE_SIZE = 0 (thin vectors)
 *	Clip to rectangle
 *	CTX_CLIP_PLANES = 0 (View clipping disabled)
 * This make use of the TEC to FBC Autoload feature and use teh
 * FBC RASTEROFFSET registers.
 *
 ****/
#define	POINT_SIZE	(sizeof(PATH_POINT) / sizeof(Sgn32))

#define	STATUS_COUNT_CHECK(la, lb, backup)			\
	if (*statp < 0)						\
	  {							\
la:	   while ((status = *statp) & FBC_DRAW_STATUS_FULL);	\
	   if (status < 0)					\
	     {							\
	      pptr -= (backup);					\
	      goto out;						\
	     }							\
	   if (count >= 0) goto lb;				\
	  }

#define	STATUS_CHECK(backup)					\
	   if (*statp < 0)					\
	     {							\
	      while ((status = *statp) & FBC_DRAW_STATUS_FULL);	\
	      if (status < 0)					\
		{						\
		  pptr -= (backup);				\
		  goto out;					\
		}						\
	     }


PATH_POINT *
sh_lg_vec_A(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	Sgn32	*pptr;		/* -> path data area */
{
FAST	Sgn32	*addr;
FAST	Sgn32	*statp;
#ifdef	sparc
FAST	Sgn32	count;
#else	/* sparc */
FAST	Sgn16	count;
#endif	/* sparc */
FAST	Sgn32	x, y, z;
FAST	Sgn32	point_size;
FAST	Sgn32	status;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
FAST	FBC_PTR	tec = SCR_FBC(ras->ras_screen);
	LEGO_POINT *start = (LEGO_POINT *) pptr;
FAST	ENTRY *cliprect;		/* current clipping rectangle */

	statp = &(tec->fbc_DRAWSTATUS);
        SCR_ras_ofs_on(ras->ras_screen) = 1;
        FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	LEGO_AUTOLOAD_EN(tec);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	clipstart = (PATH_POINT *) pptr;
	cliprect = Get_Shape(&(ras->ras_clip_shape), shape_data) + 4;
loop:	FOREVER switch (((LEGO_POINT *) pptr)->b.dd)
       {
	case VEC_OP(MB2D, LB2D):
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
	*addr = ((PATH_POINT *) pptr)->b.y;
	*(addr - 1) = (((PATH_POINT *) pptr))->b.x;
	pptr += POINT_SIZE;
	goto lab2;

	case VEC_OP(LSEQ, LB2D):
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
lab2:   point_size = sizeof(PATH_POINT) - sizeof(Sgn32);
	count = ((LEGO_POINT *) pptr)->b.count; --count;
	++pptr;
	x = *pptr++; y = *pptr;

#ifdef	sparc

	do
	  {
	   do
	     {
	      count--;
	      *addr = y; *(addr - 1) = x;
	      pptr = (Sgn32 *) ((char *) pptr + point_size);
	      x = *pptr++; y = *pptr;
	     } while (((status = *statp) | count) >= 0);
	   while (status & FBC_DRAW_STATUS_FULL) status = *statp;
	  } while ((status | count) >= 0);
	pptr -= 2;
        if (status < 0)
	  {
	    pptr -= POINT_SIZE;
	    goto out;
	  }

#else	/* sparc */

	*addr = y; *(addr - 1) = x;
	pptr = (Sgn32 *) ((char *) pptr + point_size);
	while (--count != -1)
	  {
	   x = *pptr++; y = *pptr;
	   if (*statp < 0) goto lab2a;
lab2b:	   *addr = y; *(addr - 1) = x;
	   pptr = (Sgn32 *) ((char *) pptr + point_size);
	  }
	STATUS_COUNT_CHECK(lab2a, lab2b, POINT_SIZE + 1);
	pptr --;

#endif	/* sparc */

	break;

	case VEC_OP(MF2D, LF2D):
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	*addr = ((PATH_POINT *) pptr)->b.y;
	*(addr - 1) = ((PATH_POINT *) pptr)->b.x;
	pptr += POINT_SIZE;
	goto lab2;

	case VEC_OP(LSEQ, LF2D):
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	goto lab2;

	case VEC_OP(MB3D, LB3D):
	addr = (Sgn32 *) &(tec->tec_BLINEABSZ);
	*addr = ((PATH_POINT *) pptr)->b.z;
	*(addr - 1) = ((PATH_POINT *) pptr)->b.y;
	*(addr - 2) = (((PATH_POINT *) pptr))->b.x;
	pptr += POINT_SIZE;
	goto lab3;

	case VEC_OP(LSEQ, LB3D):
	addr = (Sgn32 *) &(tec->tec_BLINEABSZ);
lab3:	point_size = sizeof(PATH_POINT) - 2 * sizeof(Sgn32);
	count = ((LEGO_POINT *) pptr)->b.count; --count;
	++pptr;
	x = *pptr++; y = *pptr++; z = *pptr;

#ifdef	sparc

	do
	  {
	   do
	     {
	      count--;
	      *addr = z; *(addr - 1) = y; *(addr - 2) = x;
	      pptr = (Sgn32 *) ((char *) pptr + point_size);
	      x = *pptr++; y = *pptr++; z = *pptr;
	     } while (((status = *statp) | count) >= 0);
	   while (status & FBC_DRAW_STATUS_FULL) status = *statp;
	  } while ((status | count) >= 0);
	pptr -= 3;
        if (status < 0)
	  {
	    pptr -= POINT_SIZE;
	    goto out;
	  }

#else	/* sparc */

	*addr = z; *(addr - 1) = y; *(addr - 2) = x;
	pptr = (Sgn32 *) ((char *) pptr + point_size);
	while (--count != -1)
	  {
	   x = *pptr++; y = *pptr++; z = *pptr;
	   if (*statp < 0) goto lab3a;
lab3b: 	   *addr = z; *(addr - 1) = y; *(addr - 2) = x;
	   pptr = (Sgn32 *) ((char *) pptr + point_size);
	  }
	STATUS_COUNT_CHECK(lab3a, lab3b, POINT_SIZE + 1);
	pptr --;

#endif	/* sparc */

	break;

	case VEC_OP(MF3D, LF3D):
	addr = (Sgn32 *) &(tec->tec_FLINEABSZ);
	*addr = ((PATH_POINT *) pptr)->b.z;
	*(addr - 1) = ((PATH_POINT *) pptr)->b.y;
	*(addr - 2) = ((PATH_POINT *) pptr)->b.x;
	pptr += POINT_SIZE;
	goto lab3;

	case VEC_OP(LSEQ, LF3D):
	addr = (Sgn32 *) &(tec->tec_FLINEABSZ);
	goto lab3;

	case AREA_OP(MB3D, LB3D, SINGLE):
	addr = (Sgn32 *) &(tec->tec_BLINEABSZ);
l3s:	
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.z;
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.y;
	   *(addr - 2) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;
	   x = *pptr++; y = *pptr++; z = *pptr;
	   pptr += POINT_SIZE - 3;
	   *addr = z; *(addr - 1) = y; *(addr - 2) = x;
	   STATUS_CHECK(POINT_SIZE);
	  }
	break;

	case AREA_OP(MF3D, LF3D, SINGLE):
	addr = (Sgn32 *) &(tec->tec_FLINEABSZ);
	goto l3s;

	case AREA_OP(MF2D, LF2D, SINGLE):
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	goto l2s;

	case AREA_OP(MB2D, LB2D, SINGLE):
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
l2s:
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.y;
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;
	   x = *pptr++; y = *pptr;
	   pptr += POINT_SIZE - 2;
	   *addr = y; *(addr - 1) = x;
	   STATUS_CHECK(POINT_SIZE);
	  }
	break;

	case AREA_OP(MF2D, LF2D, TRI):
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	goto l2t;

	case AREA_OP(MB2D, LB2D, TRI):
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
l2t:
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.y;	/* move */
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;
	   x = *pptr++; y = *pptr;		/* get 1st line */
	   *addr = y; *(addr - 1) = x;		/* load 1st line */
	   pptr += POINT_SIZE - 1;		/* -> X of 2nd */
	   x = *pptr++; y = *pptr;		/* get 2nd line */
	   STATUS_CHECK(2);			/* check status for 1st */
	   *addr = y; *(addr - 1) = x;		/* load 2nd line */
	   pptr += POINT_SIZE - 2;		/* -> next point */
	   STATUS_CHECK(POINT_SIZE);		/* check status for 2nd */
	  }
	break;

	case AREA_OP(MF3D, LF3D, TRI):
	addr = (Sgn32 *) &(tec->tec_FLINEABSZ);
	goto l2t;

	case AREA_OP(MB3D, LB3D, TRI):
	addr = (Sgn32 *) &(tec->tec_BLINEABSZ);
l3t:
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.z;	/* move */
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.y;
	   *(addr - 2) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;		/* -> X of 1st line */
	   x = *pptr++; y = *pptr++; z = *pptr; /* get 1st line */
	   *addr = z;				/* load 1st line */
           *(addr - 1) = y; *(addr - 2) = x;
	   pptr += POINT_SIZE - 2;		/* -> X of 2nd  */
	   x = *pptr++; y = *pptr++; z = *pptr; /* get 2nd line */
	   STATUS_CHECK(3);			/* check status for 1st */
	   *addr = z;				/* load 2nd line */
           *(addr - 1) = y; *(addr - 2) = x;
	   pptr += POINT_SIZE - 3;		/* -> next point */
	   STATUS_CHECK(POINT_SIZE);		/* check status for 2nd */
	  }
	break;

	case AREA_OP(MF2D, LF2D, QUAD):
	addr = (Sgn32 *) &(tec->tec_FLINEABSY);
	goto l2q;

	case AREA_OP(MB2D, LB2D, QUAD):
	addr = (Sgn32 *) &(tec->tec_BLINEABSY);
l2q:
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.y;	/* move */
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;
	   x = *pptr++; y = *pptr;		/* get 1st line */
	   *addr = y; *(addr - 1) = x;		/* load 1st line */
	   pptr += POINT_SIZE - 1;		/* -> X of 2nd */
	   x = *pptr++; y = *pptr;		/* get 2nd line */
	   STATUS_CHECK(2);			/* check status for 1st */
	   *addr = y; *(addr - 1) = x;		/* load 2nd line */
	   pptr += POINT_SIZE - 1;		/* -> X of 3rd */
	   x = *pptr++; y = *pptr;		/* get 3rd line */
	   STATUS_CHECK(2);			/* check status for 2nd */
	   *addr = y; *(addr - 1) = x;		/* load 3rd line */
	   pptr += POINT_SIZE - 2;		/* -> next point */
	   STATUS_CHECK(POINT_SIZE);		/* check status for 32d */
	  }
	break;

	case AREA_OP(MF3D, LF3D, QUAD):
	addr = (Sgn32 *) &(tec->tec_FLINEABSZ);
	goto l3q;

	case AREA_OP(MB3D, LB3D, QUAD):
	addr = (Sgn32 *) &(tec->tec_BLINEABSZ);
l3q:	
	count = ((LEGO_POINT *) pptr)->b.count;
	while( --count != -1)
	  {
	   *addr = ((PATH_POINT *) pptr)->b.z;	/* move */
	   *(addr - 1) = ((PATH_POINT *) pptr)->b.y;
	   *(addr - 2) = ((PATH_POINT *) pptr)->b.x;
	   pptr += POINT_SIZE + 1;		/* -> X of 1st line */
	   x = *pptr++; y = *pptr++; z = *pptr; /* get 1st line */
	   *addr = z;				/* load 1st line */
           *(addr - 1) = y; *(addr - 2) = x;
	   pptr += POINT_SIZE - 2;		/* -> X of 2nd  */
	   x = *pptr++; y = *pptr++; z = *pptr; /* get 2nd line */
	   STATUS_CHECK(3);			/* check status for 1st */
	   *addr = z;				/* load 2nd line */
           *(addr - 1) = y; *(addr - 2) = x;
	   pptr += POINT_SIZE - 2;		/* -> X of 3rd  */
	   x = *pptr++; y = *pptr++; z = *pptr; /* get 3rd line */
	   STATUS_CHECK(3);			/* check status for 2nd */
	   *addr = z;				/* load 3rd line */
           *(addr - 1) = y; *(addr - 2) = x;
	   pptr += POINT_SIZE - 3;		/* -> next point */
	   STATUS_CHECK(POINT_SIZE);		/* check status for 3rd */
	  }
	break;

	case AREA_OP(MB2D, LRB2D, QUAD):
	case AREA_OP(MB2D, LRB3D, QUAD):
	case AREA_OP(MB2D, LRF2D, QUAD):
	case AREA_OP(MB2D, LRF3D, QUAD):
	case AREA_OP(MF2D, LRB2D, QUAD):
	case AREA_OP(MF2D, LRB3D, QUAD):
	case AREA_OP(MF2D, LRF2D, QUAD):
	case AREA_OP(MF2D, LRF3D, QUAD):
	case AREA_OP(MB3D, LRB2D, QUAD):
	case AREA_OP(MB3D, LRB3D, QUAD):
	case AREA_OP(MB3D, LRF2D, QUAD):
	case AREA_OP(MB3D, LRF3D, QUAD):
	case AREA_OP(MF3D, LRB2D, QUAD):
	case AREA_OP(MF3D, LRB3D, QUAD):
	case AREA_OP(MF3D, LRF2D, QUAD):
	case AREA_OP(MF3D, LRF3D, QUAD):

	case AREA_OP(MB2D, LRB2D, TRI):
	case AREA_OP(MB2D, LRB3D, TRI):
	case AREA_OP(MB2D, LRF2D, TRI):
	case AREA_OP(MB2D, LRF3D, TRI):
	case AREA_OP(MF2D, LRB2D, TRI):
	case AREA_OP(MF2D, LRB3D, TRI):
	case AREA_OP(MF2D, LRF2D, TRI):
	case AREA_OP(MF2D, LRF3D, TRI):
	case AREA_OP(MB3D, LRB2D, TRI):
	case AREA_OP(MB3D, LRB3D, TRI):
	case AREA_OP(MB3D, LRF2D, TRI):
	case AREA_OP(MB3D, LRF3D, TRI):
	case AREA_OP(MF3D, LRB2D, TRI):
	case AREA_OP(MF3D, LRB3D, TRI):
	case AREA_OP(MF3D, LRF2D, TRI):
	case AREA_OP(MF3D, LRF3D, TRI):

	case AREA_OP(MB2D, LRB2D, SINGLE):
	case AREA_OP(MB2D, LRB3D, SINGLE):
	case AREA_OP(MB2D, LRF2D, SINGLE):
	case AREA_OP(MB2D, LRF3D, SINGLE):
	case AREA_OP(MF2D, LRB2D, SINGLE):
	case AREA_OP(MF2D, LRB3D, SINGLE):
	case AREA_OP(MF2D, LRF2D, SINGLE):
	case AREA_OP(MF2D, LRF3D, SINGLE):
	case AREA_OP(MB3D, LRB2D, SINGLE):
	case AREA_OP(MB3D, LRB3D, SINGLE):
	case AREA_OP(MB3D, LRF2D, SINGLE):
	case AREA_OP(MB3D, LRF3D, SINGLE):
	case AREA_OP(MF3D, LRB2D, SINGLE):
	case AREA_OP(MF3D, LRB3D, SINGLE):
	case AREA_OP(MF3D, LRF2D, SINGLE):
	case AREA_OP(MF3D, LRF3D, SINGLE):

	case VEC_OP(MB2D, LRB2D):
	case VEC_OP(MB2D, LRB3D):
	case VEC_OP(MB2D, LRF2D):
	case VEC_OP(MB2D, LRF3D):
	case VEC_OP(MF2D, LRB2D):
	case VEC_OP(MF2D, LRB3D):
	case VEC_OP(MF2D, LRF2D):
	case VEC_OP(MF2D, LRF3D):
	case VEC_OP(MB3D, LRB2D):
	case VEC_OP(MB3D, LRB3D):
	case VEC_OP(MB3D, LRF2D):
	case VEC_OP(MB3D, LRF3D):
	case VEC_OP(MF3D, LRB2D):
	case VEC_OP(MF3D, LRB3D):
	case VEC_OP(MF3D, LRF2D):
	case VEC_OP(MF3D, LRF3D):

	default:
	addr = (Sgn32 *) tec;
	switch (((PATH_POINT *) pptr)->b.t)
	  {
	   case PT_MOVE_B2D:	PT_ABS_B2D_NC(pptr, addr); break;
	   case PT_MOVE_B3D:	PT_ABS_B3D_NC(pptr, addr); break;
	   case PT_MOVE_F2D:	PT_ABS_F2D_NC(pptr, addr); break;
	   case PT_MOVE_F3D:	PT_ABS_F3D_NC(pptr, addr); break;
	   case PT_MOVEREL_B2D:	PT_REL_B2D_NC(pptr, addr); break;
	   case PT_MOVEREL_B3D:	PT_REL_B3D_NC(pptr, addr); break;
	   case PT_MOVEREL_F2D:	PT_REL_F2D_NC(pptr, addr); break;
	   case PT_MOVEREL_F3D:	PT_REL_F3D_NC(pptr, addr); break;
	   case PT_LINE_B2D:	VEC_ABS_B2D(pptr, addr, out); break;
	   case PT_LINE_B3D:	VEC_ABS_B3D(pptr, addr, out); break;
	   case PT_LINE_F2D:	VEC_ABS_F2D(pptr, addr, out); break;
	   case PT_LINE_F3D:	VEC_ABS_F3D(pptr, addr, out); break;
	   case PT_LINEREL_B2D:	VEC_REL_B2D(pptr, addr, out); break;
	   case PT_LINEREL_B3D:	VEC_REL_B3D(pptr, addr, out); break;
	   case PT_LINEREL_F2D:	VEC_REL_F2D(pptr, addr, out); break;
	   case PT_LINEREL_F3D:	VEC_REL_F3D(pptr, addr, out); break;

	   case PT_CURVE_B3D:
	   case PT_CURVE_B3H:
	   case PT_CURVE_F3D:
	   case PT_CURVE_F3H:
	   case PT_CURVE_B2D:
	   case PT_CURVE_B2H:
	   case PT_CURVE_F2D:
	   case PT_CURVE_F2H:
	   if ((PATH_POINT *) pptr > clipstart)
	     {
	      if ((status = *cliprect++) != X_EOL) goto clipx;
	      if ((status = *cliprect++) != Y_EOL) goto clipy;
	     }
	   FB_pen.x = *SCR_trans_x(ras->ras_screen) + FB_xorg;
	   FB_pen.y = *SCR_trans_y(ras->ras_screen) + FB_yorg;
	   if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	       CLEAR_EXCEPTION(addr);
	   FBC_ST_RASOFFXY(tec, lfloorfr(FB_xorg), lfloorfr(FB_yorg));
	   if (!(pptr = (Sgn32 *) (*FB_curve_pipe)(ctx, pptr)))
	     {
	       FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	       return (NULL);
	     }
	   FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	   clipstart = (PATH_POINT *) pptr;
	   ctx->CTX_RASTER_PEN.x = *SCR_trans_x(ras->ras_screen);
	   ctx->CTX_RASTER_PEN.y = *SCR_trans_y(ras->ras_screen);
	   if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	       CLEAR_EXCEPTION(addr);
          {
           FAST ENTRY *sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	   FBC_ST(addr, fbc_CLIPMINY, ((Sgn32) *sptr++ - ras->ras_base.y));
	   FBC_ST(addr, fbc_CLIPMAXY, ((Sgn32) *sptr++ - 1 - ras->ras_base.y));
	   FBC_ST(addr, fbc_CLIPMINX, ((Sgn32) *sptr++ - ras->ras_base.x));
	   FBC_ST(addr, fbc_CLIPMAXX, ((Sgn32) *sptr++ - 1 - ras->ras_base.x));
	   cliprect = sptr;
          }
	   break;
/*
 * Colors: load to FBC
 */
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   ctx->CTX_COLOR = *((COLOR *) pptr);
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	   FBC_ST_FCOLOR(addr, FB_col);

	   case PATH_CLOSE:
	   break;

	   UNSUPPORTED_POINTS
	   default:
	   Error_Internal(SH_RND_BAD_PATH, "Render(vec_A): Illegal path item.");
	   return (NULL);
/*
 * End of path.
 * If there are rectangles left in the clip list, store the next
 * clip rectangle in the FBC clip window and reprocess the path.
 * clipstart -> first path item which needs to be reclipped
 * CTX_RASTER_PEN = pen position at first unclipped item
 * When the path has been clipped to all rectangles,
 * restore pen position from TEC (raster coordinates) and return
 */
	   case PATH_END: 
	   addr = (Sgn32 *) tec;
	   if ((status = *cliprect++) == X_EOL)	/* end of X list? */
	     {
	      if ((status = *cliprect++) == Y_EOL)	/* end of clip list? */
	        {
	         ctx->CTX_RASTER_PEN.x = *SCR_trans_x(ras->ras_screen);
	         ctx->CTX_RASTER_PEN.y = *SCR_trans_y(ras->ras_screen);
	         if (TEC_RD(addr, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	             CLEAR_EXCEPTION(addr);
	         return (NULL);
	        }
clipy:	      FBC_ST(addr,fbc_CLIPMINY,((Sgn32)status - ras->ras_base.y));
	      FBC_ST(addr,fbc_CLIPMAXY,((Sgn32)*(cliprect++)-1-ras->ras_base.y));
	      status = *cliprect++;
	     }
clipx:	   FBC_ST(addr,fbc_CLIPMINX,((Sgn32)status - ras->ras_base.x));
	   FBC_ST(addr,fbc_CLIPMAXX,((Sgn32)*(cliprect++)-1-ras->ras_base.x));
	   SET_PEN_2D(addr, &(ctx->CTX_RASTER_PEN));
	   pptr = (Sgn32 *) clipstart;		/* -> stuff to be reclipped */
	   continue;				/* process path again */

	   case PATH_CURVE:
	   ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	   ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	   if ((FB_curve_form != ctx->ctx_curve_form) ||
	       (FB_curve_order != ctx->ctx_curve_order))
	      FB_curve_pipe = sh_lg_curve_vec_disp;
	   break;

	   case PATH_CLOSE_SUB:
	   case PATH_SURFACE:
	   case PT_VTXNORM_F3D:
	   case PT_AREANORM_F3D:
	   case PT_VTXNORM_B3D:
	   case PT_AREANORM_B3D:
	   break;
	  }			    /* switch t */
	pptr += POINT_SIZE;
       }			   /* FOREVER switch dd */
/*
 * LEGO exception handling
 * If we get a FBC_DRAW_SOFTWARE exception, draw the vector in
 * software and continue on. Otherwise, call generic pipeline.
 */
out:	if (status & FBC_DRAW_SOFTWARE)
	  {
	   sh_lg_L2Ds(ras);
	   pptr += POINT_SIZE;
	   CLEAR_EXCEPTION(tec);
	   goto loop;
	  }
/*	if (((PATH_POINT *) pptr)->b.t & PT_REL)
	   if (ctx->ctx_pipe_disp & FB_PIPE_3D)
              TecExcRel(ctx, start, pptr, sh_fb_hol_pipe_f3d);
	   else TecExcRel(ctx, start, pptr, sh_fb_hol_pipe_f2d);
	   else if (ctx->ctx_pipe_disp & FB_PIPE_3D)
	      TecExcAbs(ctx, pptr, sh_fb_hol_pipe_f3d);
	   else TecExcAbs(ctx, pptr, sh_fb_hol_pipe_f2d);
*/
bad:	return (NULL);
}

/****
 *
 * sh_lg_hol_A(ctx, pptr, tec)
 * Render analyzed path as thin vectors. Assumes:
 *	CTX_SHADE_HOLLOW (hollow, closure observed)
 *	CTX_LINE_STYLE = NULL (not patterned lines)
 *	CTX_LINE_SIZE = 0 (thin vectors)
 *	CTX_AREA_STYLE = CTX_CLOSE_MOVE
 *	Clip to rectangle
 *	CTX_CLIP_PLANES = 0 (View clipping disabled)
 * This make use of the TEC to FBC Autoload feature and use teh
 * FBC RASTEROFFSET registers.
 *
 ****/
PATH_POINT *
sh_lg_hol_A(ctx, pptr)
	CONTEXT	ctx;
FAST	LEGO_POINT *pptr;
{
/*    --uses--			 */
FAST	FBC_PTR	tec = SCR_FBC(ctx->CTX_RASTER->ras_screen);
FAST	Sgn16	count;
FAST	Unsgn8	cm, closefg=0;
FAST	Sgn32	status;
FAST	Sgn32	x, y, z;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	ENTRY  *cliprect;	/* current clipping rectangle */
FAST	Unsgn32		*tx = SCR_trans_x(ctx->CTX_RASTER->ras_screen);
FAST	Unsgn32		*ty = SCR_trans_y(ctx->CTX_RASTER->ras_screen);
	LEGO_POINT *start = pptr;

        SCR_ras_ofs_on(ras->ras_screen) = 1;
        FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	LEGO_AUTOLOAD_EN(tec);
	FB_hol_move.x -= FB_xorg; 
	FB_hol_move.y -= FB_yorg;
	cm = (FB_hol_close & HOL_CM)? 1 : 0;
	cliprect  = Get_Shape(&(ras->ras_clip_shape), shape_data);

loop:	FOREVER switch (pptr->b.dd)
       {

	case AREA_OP(MB2D, LB2D, SINGLE):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   VEC_ABS_B2D((pptr+1), tec, out);
	   pptr += 2;
	  }
	closefg = 0;
	continue;

	case AREA_OP(MB2D, LB2D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   VEC_ABS_B2D((pptr+1), tec, out);
	   VEC_ABS_B2D((pptr+2), tec, out);
	   if (cm) VEC_ABS_B2D(pptr, tec, out);
	   pptr += 3;
	  }
	closefg = 0;
	continue;

	case AREA_OP(MB2D, LB2D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   VEC_ABS_B2D((pptr+1), tec, out);
	   VEC_ABS_B2D((pptr+2), tec, out);
	   VEC_ABS_B2D((pptr+3), tec, out);
	   if (cm) VEC_ABS_B2D(pptr, tec, out);
	   pptr += 4;
	 }
	closefg = 0;
	continue;

	case AREA_OP(MF3D, LF3D, SINGLE):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   VEC_ABS_F3D((pptr+1), tec, out);
	   pptr += 2;
	  }
	closefg = 0;
	continue;

	case AREA_OP(MF3D, LF3D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   VEC_ABS_F3D((pptr+1), tec, out);
	   VEC_ABS_F3D((pptr+2), tec, out);
	   if (cm) VEC_ABS_F3D(pptr, tec, out);
	   pptr += 3;
	  }
	closefg = 0;
	continue;

	case AREA_OP(MF3D, LF3D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   VEC_ABS_F3D((pptr+1), tec, out);
	   VEC_ABS_F3D((pptr+2), tec, out);
	   VEC_ABS_F3D((pptr+3), tec, out);
	   if (cm) VEC_ABS_F3D(pptr, tec, out);
	   pptr += 4;
	 }
	closefg = 0;
	continue;

	case VEC_OP(MB2D, LB2D):
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTABSY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTABSX, (pptr++)->b.x);
	count = (pptr->b.count) - 1;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	do
	  {
lb2d:	   TEC_ST(tec, tec_BLINEABSY, pptr->b.y);
	   TEC_ST(tec, tec_BLINEABSX, (pptr++)->b.x);
	   FBC_DRAWCHECK(tec, out);
	  }
	while (--count != -1);
	break;

	case VEC_OP(LSEQ, LB2D):
	count = (pptr->b.count) - 1;
	goto lb2d;

	case VEC_OP(MB3D, LB3D):
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTABSZ, pptr->b.z);
	TEC_ST(tec, tec_BPOINTABSY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTABSX, (pptr++)->b.x);
	count = (pptr->b.count)-1;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	do
	  {
lb3d:	   TEC_ST(tec, tec_BLINEABSY, pptr->b.z);
	   TEC_ST(tec, tec_BLINEABSY, pptr->b.y);
	   TEC_ST(tec, tec_BLINEABSX, (pptr++)->b.x);
	   FBC_DRAWCHECK(tec, out);
	  }
	while (--count != -1);
	FBC_DRAWCHECK(tec, out);
	break;

	case VEC_OP(LSEQ, LB3D):
	count = (pptr->b.count)-1;
	goto lb3d;


	case VEC_OP(MF2D, LF2D):
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_FPOINTABSY, pptr->f.y);
	TEC_ST(tec, tec_FPOINTABSX, (pptr++)->f.x);
	count = (pptr->b.count)-1;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;

	do
	  {
	   x = pptr->b.x; y = (pptr++)->b.y;
	   FBC_DRAWCHECK(tec, out);
lf2d:	   TEC_ST(tec, tec_FLINEABSY, y);
	   TEC_ST(tec, tec_FLINEABSX, x);
	  }
	while (--count != -1);
	FBC_DRAWCHECK(tec, out);
	break;

	case VEC_OP(LSEQ, LF2D):
	count = (pptr->b.count)-1;
	x = pptr->b.x; y = (pptr++)->b.y;
	goto lf2d;

	case VEC_OP(MF3D, LF3D):
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_FPOINTABSZ, pptr->f.z);
	TEC_ST(tec, tec_FPOINTABSY, pptr->f.y);
	TEC_ST(tec, tec_FPOINTABSX, (pptr++)->f.x);
	count = (pptr->b.count)-1;
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	do
	  {
	   x = pptr->b.x; y = (pptr)->b.y; z = (pptr++)->b.z;
	   FBC_DRAWCHECK(tec, out);
lf3d:	   TEC_ST(tec, tec_FLINEABSZ, z);
	   TEC_ST(tec, tec_FLINEABSY, y);
	   TEC_ST(tec, tec_FLINEABSX, x);
	  }
	while (--count != -1);
	FBC_DRAWCHECK(tec, out);
	break;

	case VEC_OP(LSEQ, LF3D):
	count = (pptr->b.count)-1;
	x = pptr->b.x; y = (pptr)->b.y; z = (pptr++)->b.z;
	goto lf3d;

	case VEC_OP(MB2D, LRB2D):
	case VEC_OP(MB2D, LRB3D):
	case VEC_OP(MB2D, LRF2D):
	case VEC_OP(MB2D, LRF3D):
	case VEC_OP(MF2D, LRB2D):
	case VEC_OP(MF2D, LRB3D):
	case VEC_OP(MF2D, LRF2D):
	case VEC_OP(MF2D, LRF3D):
	case VEC_OP(MB3D, LRB2D):
	case VEC_OP(MB3D, LRB3D):
	case VEC_OP(MB3D, LRF2D):
	case VEC_OP(MB3D, LRF3D):
	case VEC_OP(MF3D, LRB2D):
	case VEC_OP(MF3D, LRB3D):
	case VEC_OP(MF3D, LRF2D):
	case VEC_OP(MF3D, LRF3D):

	default:
	switch ((pptr)->b.t)
       {
	case PT_MOVE_B2D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTABSY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTABSX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;

	case PT_MOVE_B3D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTABSZ, pptr->b.z);
	TEC_ST(tec, tec_BPOINTABSY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTABSX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;


	case PT_MOVE_F2D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_FPOINTABSY, pptr->f.y);
	TEC_ST(tec, tec_FPOINTABSX, (pptr++)->f.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;


	case PT_MOVE_F3D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_FPOINTABSZ, pptr->f.z);
	TEC_ST(tec, tec_FPOINTABSY, pptr->f.y);
	TEC_ST(tec, tec_FPOINTABSX, (pptr++)->f.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;


	case PT_MOVEREL_B2D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTRELY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTRELX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;

	case PT_MOVEREL_B3D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTRELZ, pptr->b.z);
	TEC_ST(tec, tec_BPOINTRELY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTRELX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;

	case PT_MOVEREL_F2D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTRELY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTRELX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;

	case PT_MOVEREL_F3D:
	LG_CHECK_CLOSE_ON_MOVE(tec, out);
	TEC_ST(tec, tec_BPOINTRELZ, pptr->b.z);
	TEC_ST(tec, tec_BPOINTRELY, pptr->b.y);
	TEC_ST(tec, tec_BPOINTRELX, (pptr++)->b.x);
	FB_hol_move.x = *tx;
	FB_hol_move.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	closefg = 1;
	continue;

	case PT_LINE_B2D: VEC_ABS_B2D(pptr, tec, out); break;
	case PT_LINE_B3D: VEC_ABS_B3D(pptr, tec, out); break;
	case PT_LINE_F2D: VEC_ABS_F2D(pptr, tec, out); break;
	case PT_LINE_F3D: VEC_ABS_F3D(pptr, tec, out); break;
	case PT_LINEREL_B2D: VEC_REL_B2D(pptr, tec, out); break;
	case PT_LINEREL_B3D: VEC_REL_B3D(pptr, tec, out); break;
	case PT_LINEREL_F2D: VEC_REL_F2D(pptr, tec, out); break;
	case PT_LINEREL_F3D: VEC_REL_F3D(pptr, tec, out); break;

	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:

	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	if ((PATH_POINT *) pptr > clipstart)
	  {
	   if ((status = *cliprect++) != X_EOL) goto clipx;
	   if ((status = *cliprect++) != Y_EOL) goto clipy;
	  }
	FB_pen.x = *tx + FB_xorg;
	FB_pen.y = *ty + FB_yorg;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	FBC_ST_RASOFFXY(tec, lfloorfr(FB_xorg), lfloorfr(FB_yorg));
	if (!(pptr = (LEGO_POINT *) (*FB_curve_pipe)(ctx, pptr)))
	  {
	    FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	    return (NULL);
	  }
	FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	clipstart = (PATH_POINT *) pptr;
	ctx->CTX_RASTER_PEN.x = *tx;
	ctx->CTX_RASTER_PEN.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
       {
        FAST ENTRY *sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
	FBC_ST(tec, fbc_CLIPMINY, ((Sgn32) *sptr++ - ras->ras_base.y));
	FBC_ST(tec, fbc_CLIPMAXY, ((Sgn32) *sptr++ - 1 - ras->ras_base.y));
	FBC_ST(tec, fbc_CLIPMINX, ((Sgn32) *sptr++ - ras->ras_base.y));
	FBC_ST(tec, fbc_CLIPMAXX, ((Sgn32) *sptr++ - 1 - ras->ras_base.y));
	cliprect = sptr;
       }
	closefg = 1;
	continue;

/*
 * End of path.
 * If there are rectangles left in the clip list, store the next
 * clip rectangle in the FBC clip window and reprocess the path.
 * clipstart -> first path item which needs to be reclipped
 * CTX_RASTER_PEN = pen position at first unclipped item
 * When the path has been clipped to all rectangles,
 * restore pen position from TEC (raster coordinates) and return
 */
	case PATH_END: 
	if ((status = *cliprect++) == X_EOL)	/* end of X list? */
	  {
	   if ((status = *cliprect++) == Y_EOL)	/* end of clip list? */
	     {
	      ctx->CTX_RASTER_PEN.x = *tx;
	      ctx->CTX_RASTER_PEN.y = *ty;
	      if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	         CLEAR_EXCEPTION(tec);
	      return (NULL);
	     }
clipy:	   FBC_ST(tec, fbc_CLIPMINY, ((Sgn32)status - ras->ras_base.y));
	   FBC_ST(tec, fbc_CLIPMAXY, ((Sgn32)*(cliprect++)-1-ras->ras_base.y));
	   status = *cliprect++;
	  }
clipx:	FBC_ST(tec, fbc_CLIPMINX, ((Sgn32)status - ras->ras_base.x));
	FBC_ST(tec, fbc_CLIPMAXX, ((Sgn32) *(cliprect++)-1-ras->ras_base.x));
	SET_PEN_2D(tec, &(ctx->CTX_RASTER_PEN));
	pptr = (LEGO_POINT *) clipstart;	/* -> stuff to be reclipped */
	continue;				/* process path again */

	case COL_RGB:
	case COL_HSV:
	case COL_INDEX:
	ctx->CTX_COLOR = *((COLOR *) pptr);
        FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	FBC_ST_FCOLOR(tec, FB_col);
	break;

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_vec_disp;
	break;

	case PATH_CLOSE:
	case PATH_CLOSE_SUB:
	case PATH_SURFACE:
	if (closefg)
	  {
	   LG_CLOSE_HOLLOW(tec, out);
	   closefg = 0;
	  }
	FB_hol_close &= ~HOL_MV;
        *tx = FB_hol_move.x;
        *ty = FB_hol_move.y;
	break;

	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	break;

	UNSUPPORTED_POINTS
	default:
	LG_CLOSE_HOLLOW(tec, out);
	Error_Internal(SH_RND_BAD_PATH,
		"Render(hol_A): Illegal path item.");
	return ((PATH_POINT *) ERR);
       }    /* switch t */
	pptr++;
	closefg = 1;
       }   /* FOREVER switch dd */
/*
 * LEGO exception handling
 * If we get a FBC_DRAW_SOFTWARE exception, draw the vector in
 * software and continue on. Otherwise, call generic pipeline.
 */
out:	if (status & FBC_DRAW_SOFTWARE)
	  {
	   sh_lg_L2Ds(ras);
	   pptr++;
	   CLEAR_EXCEPTION(tec);
	   goto loop;
	  }
	if (((PATH_POINT *) pptr)->b.t & PT_REL)
/*	   if (ctx->ctx_pipe_disp & FB_PIPE_3D)
              TecExcRel(ctx, start, pptr, sh_fb_hol_pipe_f3d);
	   else TecExcRel(ctx, start, pptr, sh_fb_hol_pipe_f2d);
	   else if (ctx->ctx_pipe_disp & FB_PIPE_3D)
	      TecExcAbs(ctx, pptr, sh_fb_hol_pipe_f3d);
	   else TecExcAbs(ctx, pptr, sh_fb_hol_pipe_f2d);
*/
bad:	return (NULL);
}

/****
 *
 * sh_lg_area_A(ctx, pptr)
 * Render analyzed path as solid filled area. Assumes:
 *
 *	CTX_CLOSE_MOVE set (no polygons with holes)
 *	Clip to rectangle
 *	CTX_CLIP_PLANES = 0 (View clipping disabled)
 *
 ****/
PATH_POINT *
sh_lg_area_A(ctx, pptr)
	CONTEXT ctx;
FAST	LEGO_POINT *pptr;
{
/*	--calls--		*/
extern	LEGO_POINT *sh_lg_area_2GSM();
extern	LEGO_POINT *sh_lg_area_3GSM();
extern	PATH_FUNC  *sh_lg_area_surf();

/*	--uses--		*/
FAST	Sgn32	status, count;
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
FAST	FBC_PTR	tec = SCR_FBC(ras->ras_screen);
FAST	Unsgn32		*tx = SCR_trans_x(ras->ras_screen);
FAST	Unsgn32		*ty = SCR_trans_y(ras->ras_screen);
FAST	Unsgn32		*tz = SCR_trans_z(ras->ras_screen);
	PATH_POINT *start = (PATH_POINT *) pptr;
	LEGO_POINT p;

        SCR_ras_ofs_on(ras->ras_screen) = 1;
        FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
	LEGO_AUTOLOAD_EN(tec);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ctx->CTX_RASTER_PEN.x);
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ctx->CTX_RASTER_PEN.y);
	FOREVER switch (pptr->b.dd)
       {
/*
 * Special case for MOVE followed by less than 3 LINE or LINEREL
 */

/* Nothing is rendered for a polygon with just one edge, this is
 * consistent with the generic codes.
 */
	case AREA_OP(MB2D, LB2D, SINGLE):
	case AREA_OP(MB3D, LB3D, SINGLE):
	case AREA_OP(MF2D, LF2D, SINGLE):
	case AREA_OP(MF3D, LF3D, SINGLE):
	case AREA_OP(MB2D, LRB2D, SINGLE):
	case AREA_OP(MF3D, LRF3D, SINGLE):
	  count = pptr->b.count;
	  while( --count != -1) pptr += 2;
	  continue;
	
	case AREA_OP(MB2D, LB2D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   QUAD_ABS_B2D((pptr+1), tec);
	   QUAD_ABS_B2D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MB3D, LB3D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B3D_NC(pptr, tec);
	   QUAD_ABS_B3D((pptr+1), tec);
	   QUAD_ABS_B3D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MF2D, LF2D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F2D_NC(pptr, tec);
	   QUAD_ABS_F2D((pptr+1), tec);
	   QUAD_ABS_F2D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MF3D, LF3D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   QUAD_ABS_F3D((pptr+1), tec);
	   QUAD_ABS_F3D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MB2D, LB2D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   QUAD_ABS_B2D((pptr+1), tec);
	   QUAD_ABS_B2D((pptr+2), tec);
	   QUAD_ABS_B2D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MB3D, LB3D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B3D_NC(pptr, tec);
	   QUAD_ABS_B3D((pptr+1), tec);
	   QUAD_ABS_B3D((pptr+2), tec);
	   QUAD_ABS_B3D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MF2D, LF2D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F2D_NC(pptr, tec);
	   QUAD_ABS_F2D((pptr+1), tec);
	   QUAD_ABS_F2D((pptr+2), tec);
	   QUAD_ABS_F2D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MF3D, LF3D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   QUAD_ABS_F3D((pptr+1), tec);
	   QUAD_ABS_F3D((pptr+2), tec);
	   QUAD_ABS_F3D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MB2D, LRB2D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   QUAD_REL_B2D(((pptr+1)), tec);
	   QUAD_REL_B2D(((pptr+2)), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MB3D, LRB3D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B3D_NC(pptr, tec);
	   QUAD_REL_B3D(((pptr+1)), tec);
	   QUAD_REL_B3D(((pptr+2)), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;


	case AREA_OP(MF2D, LRF2D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F2D_NC(pptr, tec);
	   QUAD_REL_F2D((pptr+1), tec);
	   QUAD_REL_F2D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MF3D, LRF3D, TRI):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   QUAD_REL_F3D((pptr+1), tec);
	   QUAD_REL_F3D((pptr+2), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 3;
	  }
	continue;

	case AREA_OP(MB2D, LRB2D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B2D_NC(pptr, tec);
	   QUAD_REL_B2D((pptr+1), tec);
	   QUAD_REL_B2D((pptr+2), tec);
	   QUAD_REL_B2D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MB3D, LRB3D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_B3D_NC(pptr, tec);
	   QUAD_REL_B3D((pptr+1), tec);
	   QUAD_REL_B3D((pptr+2), tec);
	   QUAD_REL_B3D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MF2D, LRF2D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F2D_NC(pptr, tec);
	   QUAD_REL_F2D((pptr+1), tec);
	   QUAD_REL_F2D((pptr+2), tec);
	   QUAD_REL_F2D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	case AREA_OP(MF3D, LRF3D, QUAD):
	count = pptr->b.count;
	while( --count != -1)
	  {
	   PT_ABS_F3D_NC(pptr, tec);
	   QUAD_REL_F3D((pptr+1), tec);
	   QUAD_REL_F3D((pptr+2), tec);
	   QUAD_REL_F3D((pptr+3), tec);
	   FBC_DRAWCHECK(tec, out);
	   pptr += 4;
	  }
	continue;

	default:
	switch(pptr->b.t)
       {
	case COL_INDEX:
	case COL_RGB:
	case COL_HSV:
	ctx->CTX_COLOR = *((COLOR *) pptr);
        FB_col = APPLY_CMAP_8(ras->RAS_CMAP, (COLOR *) pptr);
	FBC_ST_FCOLOR(tec, FB_col);

	case PATH_CLOSE_SUB:
	case PATH_CLOSE:
	case PT_VTXNORM_F3D:
	case PT_AREANORM_F3D:
	case PT_VTXNORM_B3D:
	case PT_AREANORM_B3D:
	++pptr;
	break;

	case PATH_SURFACE:
	if (!(pptr = (LEGO_POINT *) (*sh_lg_area_surf(ctx, pptr))(ctx)))
	   return (NULL);
	break;

	case PATH_CURVE:
	ctx->ctx_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	ctx->ctx_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	if ((FB_curve_form != ctx->ctx_curve_form) ||
	    (FB_curve_order != ctx->ctx_curve_order))
	   FB_curve_pipe = sh_lg_curve_area_disp;
	++pptr;
	break;

	UNSUPPORTED_POINTS
	default:
	Error_Internal(SH_RND_BAD_PATH,
		"Render(area_A): Illegal path item.");
	return (NULL);

	case PATH_END:
	ctx->CTX_RASTER_PEN.x = *tx;
	ctx->CTX_RASTER_PEN.y = *ty;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
	return (NULL);
/* 
 * The first MOVE of the polygon is handled in this routine because
 * lg_area_3GSM or lg_area_2GSM returned upon a MOVE.
 */
	case PT_MOVE_F2D:
	XFORM_ABS_F2D(pptr, &p, tec, out, tx,ty); pptr++; goto bound;

	case PT_MOVE_F3D:
	XFORM_ABS_F3D(pptr, &p, tec, out, tx, ty, tz); pptr++; goto bound;

	case PT_MOVE_B2D:
	XFORM_ABS_B2D(pptr, &p, tec, out, tx,ty); pptr++; goto bound;

	case PT_MOVE_B3D:
	XFORM_ABS_B3D(pptr, &p, tec, out, tx, ty, tz); pptr++; goto bound;

	case PT_MOVEREL_F2D:
	XFORM_REL_F2D(pptr, &p, tec, out, tx,ty); pptr++; goto bound;

	case PT_MOVEREL_F3D:
	XFORM_REL_F3D(pptr, &p, tec, out, tx, ty, tz); pptr++; goto bound;

	case PT_MOVEREL_B2D:
	XFORM_REL_B2D(pptr, &p, tec, out, tx,ty); pptr++; goto bound;

	case PT_MOVEREL_B3D:
	XFORM_REL_B3D(pptr, &p, tec, out, tx, ty, tz); pptr++; goto bound;

	case PT_LINE_F2D:
	case PT_LINE_B2D:
	case PT_LINEREL_F2D:
	case PT_LINEREL_B2D:
	case PT_CURVE_B2D:
	case PT_CURVE_B2H:
	case PT_CURVE_F2D:
	case PT_CURVE_F2H:
	case PT_CURVE_B3D:
	case PT_CURVE_B3H:
	case PT_CURVE_F3D:
	case PT_CURVE_F3H:
	case PT_LINE_F3D:
	case PT_LINE_B3D:
	case PT_LINEREL_F3D:
	case PT_LINEREL_B3D:
/*
 * Polygon which must be handled by generic pipeline.
 * Convert pen position in TEC from raster to screen coordinates.
 * Draw polygon with generic pipeline.
 * Restore pen and raster offset.
 */
bound:
        FB_pen.x = *tx + FB_xorg;
        FB_pen.y = *ty + FB_yorg;
	if (TEC_RD(tec, fbc_STATUS) & FBC_DRAW_STATUS_TEC_EX)
	    CLEAR_EXCEPTION(tec);
        FBC_ST_RASOFFXY(tec, 0, 0);
        LEGO_AUTOLOAD_DIS(tec);
	if (ctx->ctx_pipe_disp & FB_PIPE_3D)
	  {
           if (!(pptr = sh_lg_area_3GSM(ctx, pptr, Get_Et(FB_et, ET_CUR))))
	      return (NULL);
	  }
	else
	  {
           if (!(pptr = sh_lg_area_2GSM(ctx, pptr, Get_Et(FB_et, ET_CUR))))
	      return (NULL);
	  }
        FBC_ST_RASOFFXY(tec, FB_xoff, FB_yoff);
/*
 * Store in MV_V_RD_LOC also in case the last point is just
 * a LINE, without going through a MOVE first.  This is
 * so that the FB_pen will be correctly read from the TEC 
 */
        TEC_DATA_ST(tec, LEGO_MV_V_RD_LOC, (FB_pen.x - FB_xorg));
        TEC_DATA_ST(tec, LEGO_MV_V_RD_LOC+1, (FB_pen.y - FB_yorg));
       }		/* switch Path_Item_Type */
	break;
       }		/* forever switch dd */
/*
 * LEGO exception handling
 * If Lego cannot draw the object, we draw it in software. 
 * If we get here, we are pointing at the MOVE opcode.
 */
out:	if (status & FBC_DRAW_SOFTWARE) goto bound;
/*	if (((PATH_POINT *) pptr)->b.t & PT_REL)
	   TecExcRel(ctx, start, pptr, sh_fb_hol_pipe_f3d);
	else TecExcAbs(ctx, pptr, sh_fb_hol_pipe_f3d);
*/
bad:	return (NULL);
}

#endif	NO_RTM
#endif	NO_PATH_ANALYSIS
