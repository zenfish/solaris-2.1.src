#ifndef lint 
static char sccsid[] = "@(#)cg6Surf.c 23.6 91/03/13 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@@   @@@@   @@@@   @@@@  @   @  @@@@   @@@@@
 *	@      @      @      @      @   @  @   @  @    
 *	@      @ @@@  @@@@    @@@   @   @  @@@@   @@@@ 
 *	@      @   @  @   @      @  @   @  @   @  @    
 *	 @@@@   @@@@   @@@   @@@@    @@@   @   @  @    
 *
 *	CG6 Surface Pipeline Path Render Functions
 *
 ****/

#include <stdio.h>
#include <math.h>
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "di/sh_ET.h"
#include "di/path.h"
#include "di/shape.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#include "lg_SCR.h"
#include "ctx.h"
#include "ras.h" /* for FBC_DRAW_STATUS_FULL */
#include "lg_trans.h"

#ifndef	SH_SMALL

/*
 * Surface function index bits
 */
#define	SF_SHAPE 1	/* if set, clip is to an arbitrary shape */
#define	SF_DIR	2	/* if set, direct color model (default indexed) */
#define	SF_NORM	4	/* if set, normals are used instead of colors */
#define	SF_BIN	8	/* if set, coordinates are in fract (default float) */
#define	SF_BAD	0x10	/* index for error function case */

/*
 * Surface function globals
 * These values are set by sh_lg_area_surf and immediately used
 * afterwards by the surface rendering function. They are NOT
 * valid across calls.
 */
static	int	surf_tdim;	/* T dimension of surface */
static	int	surf_sdim;	/* S dimension of surface */
static	int	surf_cofs = 0;  /* offset of indexed color */
static	int	surf_index;	/* function table index */
static	PATH_POINT *surf_pptr;	/* saved pptr */

#define	POINT_SIZE	(sizeof(PATH_POINT) / sizeof(Sgn32))

#define	OFS(a,b) ((int *) &((FBC_PTR) 0)->a - (int *) &((FBC_PTR) 0)->b)

/*
 * NEXT_POINT(pptr)
 * Fast macro to get to the next point in a path. "path_point"
 * is a register variable that is loaded with the size of a
 * path item - sizeof(PATH_POINT). It is added to pptr to skip
 * to the next item. This generates faster code on the 68020
 * than the more straightforward "++pptr".
 *      addl path_point,pptr   vs.   lea PATH_POINT(pptr),pptr
 */
#define NEXT_POINT(pptr) (pptr = (Sgn32 *) ((char *) pptr + path_point))

#define APPLY_CMAP_IND_8(tec, c, o) (*(tec) = o + Get_Col_Index(c))

#define	STATUS_CHECK(statp, lab)	{		\
	if ((status = *statp) < 0)			\
	  {						\
	   while (status & FBC_DRAW_STATUS_FULL)	\
	      status = *statp;				\
	   if (status < 0) goto lab;			\
	} }


/****
 *
 * sh_lg_area_surf(ctx, pptr)
 * Process PATH_SURFACE opcode. Only handles order 2 (bi-linear)
 * surfaces (quadrilateral meshes).
 *
 * returns:
 *   Pointer to the function to render the surface.
 *
 * notes:
 * The surface rendering function is selected based on
 * a table of functions indexed by the following bits:
 *   SF_SHAPE	if set, clip is to an arbitrary shape
 *   SF_DIR	if set, direct color model (default indexed)
 *   SF_NORM	if set, normals are used instead of colors
 *   SF_BIN	if set, surface coordinates are in fract (default float)
 *   SF_BAD	if set, surface format incorrect
 *
 * Correct calling convention from drawing pipeline:
 * if (!(pptr = (*sh_lg_area_surf(ctx, pptr))(ctx)))
 *   return ((PATH_POINT *) NULL);
 *
 ****/
PATH_FUNC
sh_lg_area_surf(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
/*    --uses--			 */
local	PATH_FUNC surf_tab[];	/* surface rendering function dispatch table */
local	int	surf_tdim;	/* T dimension */
local	int	surf_sdim;	/* S dimension */
local	int	surf_index;	/* function table index */

	surf_index = 0;
	if ((((PATH_ITEM_SURF *) pptr)->sorder != 2) ||
	    (((PATH_ITEM_SURF *) pptr)->torder != 2))
	   return (surf_tab[SF_BAD]);
	surf_sdim = ((PATH_ITEM_SURF *) pptr)->sdim - 2;
	surf_tdim = ((PATH_ITEM_SURF *) pptr)->tdim - 2;
	if (!(SCR_ras_ofs_on(ctx->CTX_RASTER->ras_screen)))
	   surf_index |= SF_SHAPE;
	switch ((++pptr)->b.t)
	  {
/*
 * RGB or HSV color
 */
	   case COL_RGB:
	   case COL_HSV:
	   surf_index |= SF_DIR;
	   goto pt;
/*
 * Indexed color specified.
 */
	   case COL_INDEX:
pt:	   switch (Point_Type(pptr + 1))
	     {
	      case PT_FLT3D: break;
	      case PT_BIN3D: surf_index |= SF_BIN; break;
	      default: surf_index = SF_BAD; break;
	     }
	   break;
/*
 * Normals specified.
 */
	   case PT_AREANORM_F3D:
	   case PT_VTXNORM_F3D:
	   surf_index |= SF_NORM;
	   break;
/*
 * No normals or colors specified. Compute the normals from
 * the polygon mesh.
 */
	   case PT_MOVE_F3D:
	   case PT_LINE_F3D:
	   case PT_CURVE_F3D:
	   surf_index |= SF_DIR | SF_NORM;
	   break;
/*
 * Fract cases not supported yet
 */
	   case PT_LINE_B3D:
	   case PT_MOVE_B3D:
	   case PT_CURVE_B3D:
	   case PT_AREANORM_B3D:
	   case PT_VTXNORM_B3D:
	   surf_index |= SF_DIR | SF_NORM | SF_BIN;
	   break;

	   default:
	   surf_index = SF_BAD;
	  }
	surf_pptr = pptr;
	return (surf_tab[surf_index]);
}

/****
 *
 * surf_bad(ctx)
 * Error return; bad surface parameters
 *
 ****/
static PATH_POINT *
surf_bad(ctx)
/*    --needs--			 */
	CONTEXT	ctx;
{
	Error_Internal(SH_RND_BAD_PATH,
		"Render(surf_pipe): Illegal surface format.");
	return ((PATH_POINT *) NULL);
}

/****
 *
 * surf_RIF(ctx)
 * Process PATH_SURFACE opcode. Handles order 2 (bi-linear)
 * surfaces (quadrilateral meshes) of floating 3D coordinates
 * clipped to a rectangle using an indexed color model.
 *
 * Flat shaded order 2 quad mesh with indexed color
 * Process surface input stream. Looks like:
 * N,P  N1,P1  N2,P2 ... Nw,Pw ... Nw+1,Pw+1 ...
 * The mesh is a linear stream of (normal,vertex) pairs.
 * It is assumed that the ith polygon in the mesh is composed
 * of the edges Pj -> Pj+1 -> Pw+j+1 -> Pw+j -> Pj.
 * The normal of the polygon is Nj (the normal preceding Pj).
 * We have 2 pointers P and Q where Qj is Pj+w. The edges of
 * the quad are Pj -> Pj+1 -> Qj+1 ->Qj.
 *
 ****/
static PATH_POINT *
surf_RIF(ctx)
/*    --needs--			 */
	CONTEXT	ctx;
{
	Sgn32	*pptr = (Sgn32 *) surf_pptr;
FAST	Sgn32	*tecp, *statp;
FAST	Sgn32	*qptr;	/* -> next row in path */
FAST    Sgn32   status;
FAST	int	path_point = (2 * sizeof(PATH_POINT) - 2 * sizeof(int));
FAST	int	x, y, z;
FAST	short	s;
FAST	int	ofs = surf_cofs;
	FBC_PTR	tec = SCR_FBC(ctx->CTX_RASTER->ras_screen);

	tecp = (Sgn32 *) &(tec->tec_FTRIABSZ);
	statp = (Sgn32 *) &(tec->fbc_DRAWSTATUS);
	pptr += POINT_SIZE + 1;
	qptr = pptr + (surf_sdim + 2) * 2 * POINT_SIZE;
	do
	  {
/*
 * Establish the first 2 vertices of the first triangle in the row
 */
	   s = surf_sdim;			/* qptr -> Qj+1 (Pj+w+1) */
	   x = *qptr++; y = *qptr++; z = *qptr;	/* qptr -> Z */
	   *(tecp + OFS(tec_FPOINTABSZ, tec_FTRIABSZ)) = z;
	   *(tecp + OFS(tec_FPOINTABSY, tec_FTRIABSZ)) = y;
	   *(tecp + OFS(tec_FPOINTABSX, tec_FTRIABSZ)) = x;
	   NEXT_POINT(qptr);			/* qptr -> X */
	   x = *pptr++; y = *pptr++; z = *pptr;	/* pptr -> Z */
	   *tecp = z; *(tecp - 1) = y; *(tecp - 2) = x;
	   NEXT_POINT(pptr);			/* pptr -> X */

	   APPLY_CMAP_IND_8(tecp + OFS(fbc_FCOLOR, tec_FTRIABSZ),
			((COLOR *) (pptr - 3 * POINT_SIZE - 1)), ofs);
	   x = *qptr++; y = *qptr++; z = *qptr;	/* qptr -> Z */
	   *tecp = z; *(tecp - 1) = y; *(tecp - 2) = x;
	   NEXT_POINT(qptr);			/* qptr -> X */
	   x = *pptr++; y = *pptr++; z = *pptr;	/* pptr -> Z */
	   NEXT_POINT(pptr);			/* pptr -> X */
	   STATUS_CHECK(statp, out);
	   *tecp = z; *(tecp - 1) = y; *(tecp - 2) = x;
/*
 * Draw the triangle strip, 2 triangles per quad, in the T direction.
 * Each vertext has a normal and a position. Pj is the normal/color and
 * Pj+1 is the position.
 *
 * --- Pj,Pj+1 --- Pj+2,Pj+3 ---
 *         |               |
 * --- Qj,Qj+1 --- Qj+2,Qj+3 ---
 */
	   while (--s != -1)
	     {
	      x = *qptr++; y = *qptr++; z = *qptr; /* qptr -> Z */
	      STATUS_CHECK(statp, out);
	      *tecp = z; *(tecp - 1) = y; *(tecp - 2) = x; NEXT_POINT(qptr);
	      x = *pptr++; y = *pptr++; z = *pptr; /* pptr -> Z */
	      APPLY_CMAP_IND_8(tecp + OFS(fbc_FCOLOR, tec_FTRIABSZ),
			       ((COLOR *) (pptr - 3 * POINT_SIZE - 3)), ofs);
	      if (*statp < 0) goto lab2a;
lab2b:	      *tecp = z; *(tecp - 1) = y; *(tecp - 2) = x;
	      NEXT_POINT(pptr);			   /* pptr -> X */
	     }
	   if (*statp < 0)
	     {
lab2a:	      while ((status = *statp) & FBC_DRAW_STATUS_FULL)
		 ;
	      if (status < 0) goto out;
	      if (s >= 0) goto lab2b;
	     }
          }
	while (--surf_tdim != -1);		/* next row down */
	ctx->CTX_COLOR = *((COLOR *) (pptr - 1 - POINT_SIZE));
	return ((PATH_POINT *) (pptr - 1));
out:	return ((PATH_POINT *) NULL);
}

/****
 *
 * surf_SDF(ctx)
 * Process PATH_SURFACE opcode. Handles order 2 (bi-linear)
 * surfaces (quadrilateral meshes) of floating 3D coordinates
 * clipped to a shape using an indexed or direct color model.
 *
 * notes:
 * Set raster offset & enable autoload
 * For each rectangle in clip list
 *   For each column (Y)
 *      For each quad in row (X)
 *	   Render triangle
 *	   Render triangle
 * Clear raster offset & disable autoload
 *
 ****/
static PATH_POINT *
surf_SDF(ctx)
/*    --needs--			 */
	CONTEXT	ctx;
{
/*    --uses--			 */
local	int	surf_sdim;	/* S dimension */
local	int	surf_tdim;	/* T dimension */
local	int	surf_cofs;	/* color offset */
local	int	surf_index;	/* surface function table index */

FAST	PATH_POINT *pptr;
FAST	FBC_PTR	tec = SCR_FBC(ctx->CTX_RASTER->ras_screen);
FAST	PATH_POINT *qptr;
FAST	Sgn32	status;
FAST	char	rgb = surf_index & SF_DIR;
FAST	short	s, t;
FAST	Sgn16	*cliprect;

	surf_cofs = 0;
	cliprect = Get_Shape(&(ctx->CTX_RASTER->ras_clip_shape), shape_data);
	LEGO_AUTOLOAD_EN(tec);
/*
 * Iterate thru clip rectangles
 */
	while (*cliprect != Y_EOL)
	  {
	   FBC_ST(tec, fbc_CLIPMINY, *cliprect++);
	   FBC_ST(tec, fbc_CLIPMAXY, *(cliprect++)-1);
	   while (*cliprect != X_EOL)
	     {
	      FBC_ST(tec, fbc_CLIPMINX, *cliprect++);
	      FBC_ST(tec, fbc_CLIPMAXX, *(cliprect++)-1);
/*
 * Draw entire surface
 */
	      t = surf_tdim;
	      pptr = surf_pptr + 1;
	      qptr = pptr + (surf_sdim + 2) * 2;
	      do
	        {
/*
 * Establish the first 2 vertices of the first triangle in the row
 */
	         s = surf_sdim;
	         PT_ABS_F3D_NC(qptr, tec);	/* qptr -> Qj+1 (Pj+w+1) */
	         qptr += 2;
	         TRI_ABS_F3D(pptr, tec);	/* pptr -> Pj+1 */
	         pptr += 2;
/*
 * Draw the triangle strip, 2 triangles per quad, in the T direction.
 * Each vertext has a normal and a position. Pj is the normal/color and
 * Pj+1 is the position.
 *
 * --- Pj,Pj+1 --- Pj+2,Pj+3 ---
 *         |               |
 * --- Qj,Qj+1 --- Qj+2,Qj+3 ---
 */
	         do
	           {
	            FBC_ST_FCOLOR(tec, surf_cofs + Get_Col_Index(pptr - 3));
	            TRI_ABS_F3D(qptr, tec);	/* first triangle */
	            qptr += 2;
	            FBC_DRAWCHECK(tec, out);
	            TRI_ABS_F3D(pptr, tec);	/* second triangle */
	            pptr += 2;
	            FBC_DRAWCHECK(tec, out);
	           }
	         while (--s != -1);		/* next quad across */
	        }
	      while (--t != -1);		/* next row down */
	     }
	   ++cliprect;
	  }
/*
 * Out of clip rectangles, exit
 */
	ctx->CTX_COLOR = *((COLOR *) (pptr - 1 - POINT_SIZE));
exit:	LEGO_AUTOLOAD_DIS(tec);
	return ((PATH_POINT *) (pptr - 1));

out:	pptr = NULL;
	goto exit;
}

/*
 * surf_tab[] - table of surface rendering functions.
 * The surface rendering function is selected based on
 * a table of functions indexed by the following bits:
 *   SF_SHAPE	if set, clip is to an arbitrary shape
 *   SF_DIR	if set, direct color model (default indexed)
 *   SF_NORM	if set, normals are used instead of colors
 *   SF_BIN	if set, surface coordinates are in fract (default float)
 * If both SF_NORM and SF_DIR are set, the surface has no normals.
 * They should be computed from the polygon mesh. SF_BAD is the
 * index for illegal parameters.
 *
 * The functions in this table have a single parameter - the
 * graphics context. Other information has been previously set up
 * in the surf_ static variables in this module by sh_lg_area_surf.
 */
#define	surf_SIF	surf_SDF
#define	surf_RDF	surf_SDF
#define	surf_RNF	surf_bad
#define	surf_SNF	surf_bad
#define	surf_RCF	surf_bad
#define	surf_SCF	surf_bad
#define	surf_RIB	surf_bad
#define	surf_SIB	surf_bad
#define	surf_RDB	surf_bad
#define	surf_SDB	surf_bad
#define	surf_RNB	surf_bad
#define	surf_SNB	surf_bad
#define	surf_RCB	surf_bad
#define	surf_SCB	surf_bad

static	PATH_FUNC surf_tab[] = {
	surf_RIF,		/* rect, indexed, float */
	surf_SIF,		/* shape, indexed, float */
	surf_RDF,		/* rect, direct, float */
	surf_SDF,		/* shape, direct, float */
	surf_RNF,		/* rect, normals, float */
	surf_SNF,		/* shape, normals, float */
	surf_RCF,		/* rect, compute, float */
	surf_SCF,		/* shape, compute, float */

	surf_RIB,		/* rect, indexed, fract */
	surf_SIB,		/* shape, indexed, fract */
	surf_RDB,		/* rect, direct, fract */
	surf_SDB,		/* shape, direct, fract */
	surf_RNB,		/* rect, normals, fract */
	surf_SNB,		/* shape, normals, fract */
	surf_RCB,		/* rect, compute, fract */
	surf_SCB,		/* shape, compute, fract */

	surf_bad,		/* none of the above, error */
};

#endif	/* SH_SMALL */
