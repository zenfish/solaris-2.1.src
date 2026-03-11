#ifndef lint 
static char sccsid[] = "@(#)pipeSurf.c 23.2 91/02/26 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@@@@    @@@   @@@@   @@@@@   @@@@  @   @  @@@@   @@@@@
 *	@   @    @    @   @  @      @      @   @  @   @  @    
 *	@@@@     @    @@@@   @@@@    @@@   @   @  @@@@   @@@@ 
 *	@        @    @      @          @  @   @  @   @  @    
 *	@       @@@   @      @@@@@  @@@@    @@@   @   @  @    
 *
 *	Surface Pipeline Path Render Functions
 *
 ****/
#include <math.h>
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "di/fb_render.h"
#include "di/sh_ET.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/fb_trans.h"

#ifndef	SH_SMALL

#define	Transform_Next_Point(ptr,n)	{				\
	FAST POINT_F3D *pt = &p[n];					\
	if ((ptr->b.t < PT_MOVE_F3D) || (ptr->b.t > PT_CURVE_F3D))	\
	   goto bad;							\
	pt->x = ptr->f.x; pt->y = ptr->f.y; pt->z = ptr->f.z;		\
/*	if (trans_gen) XFORM_ABS_F3D(pt, matrix);			\
	else SCALE_ABS_F3D(pt, matrix);					\
*/	ptr += 2;							\
	pt->x += xorg; pt->y += yorg; }


/****
 *
 * sh_fb_area_surf(ctx, pptr)
 * Process PATH_SURFACE opcode. Only handles order 2 (bi-linear)
 * surfaces (quadrilateral meshes).
 *
 ****/
PATH_POINT *
sh_fb_area_surf(ctx, pptr)
/*    --needs--			 */
	CONTEXT	ctx;		/* graphics context */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
{
FAST	PATH_POINT *qptr;	/* -> next row in path */
FAST	MTX_FLT *matrix = (MTX_FLT *)
		Get_Transform(ctx->ctx_trans_render,trans_mtx_flt);
FAST	int	i, w, s;
FAST	Unsgn8	trans_gen = Trans_General(ctx->ctx_trans_render);
FAST	Unsgn8	normal;
FAST	float	xorg = floatfr(FB_xorg);
FAST	float	yorg = floatfr(FB_yorg);
	RASTER	ras = Get_Context(ctx, CTX_RASTER);
	int	tdim, sdim;
	POINT_F3D p[4];

	if ((((PATH_ITEM_SURF *) pptr)->sorder != 2) ||
	    (((PATH_ITEM_SURF *) pptr)->torder != 2))
	  {
	   Error_Internal(SH_RND_BAD_PATH,
		"Render(surf_pipe): Illegal surface item.");
	   return ((PATH_POINT *) NULL);
	  }
	qptr = pptr + (((PATH_ITEM_SURF *) pptr)->sdim * 2) + 2;
	sdim = ((PATH_ITEM_SURF *) pptr)->sdim - 2;
	tdim = ((PATH_ITEM_SURF *) pptr)->tdim - 2;
	switch ((++pptr)->b.t)
	  {
/*
 * Normals specified.
 */
	   case PT_AREANORM_F3D:
	   case PT_VTXNORM_F3D:
	   normal = 1;
	   break;
/*
 * Colors specified.
 */
	   case COL_INDEX:
	   case COL_RGB:
	   case COL_HSV:
	   normal = 0;
	   break;
/*
 * No normals or colors specified. Compute the normals from
 * the polygon mesh.
 */
	   case PT_MOVE_F3D:
	   case PT_LINE_F3D:
	   case PT_CURVE_F3D:
/*
 * Fract cases not supported yet
 */
	   case PT_LINE_B3D:
	   case PT_MOVE_B3D:
	   case PT_CURVE_B3D:
	   case PT_AREANORM_B3D:
	   case PT_VTXNORM_B3D:

	   default:
bad:	   Error_Internal(SH_RND_BAD_PATH,
		"Render(surf_pipe): Illegal surface format.");
	   return ((PATH_POINT *) NULL);
	  }

/*
 * Flat shaded order 2 quad mesh
 */
#ifndef	NO_VIEW_CLIP
	if (ctx->ctx_pipe_disp & FB_PIPE_CLIP)
	  {
	   FB_clip_xminf = ctx->ctx_clip_min.f.x + xorg;
	   FB_clip_yminf = ctx->ctx_clip_min.f.y + yorg;
	   FB_clip_xmaxf = ctx->ctx_clip_max.f.x + xorg;
	   FB_clip_ymaxf = ctx->ctx_clip_max.f.y + yorg;
	  }
#endif

/*
 * Process surface input stream. Looks like:
 * N,P  N1,P1  N2,P2 ... Nw,Pw ... Nw+1,Pw+1 ...
 * The mesh is a linear stream of (normal,vertex) pairs.
 * It is assumed that the ith polygon in the mesh is composed
 * of the edges Pj -> Pj+1 -> Pw+j+1 -> Pw+j -> Pj.
 * The normal of the polygon is Nj (the normal preceding Pj).
 * We have 2 pointers P and Q where Qj is Pj+w. The edges of
 * the quad are Pj -> Pj+1 -> Qj+1 ->Qj.
 */
	++pptr;
	do
	  {
/*
 * Establish the first 2 vertices of the first triangle in the row
 */
	   s = sdim;
	   Transform_Next_Point(qptr, 0);	/* qptr -> Qj+1 (Pj+w+1) */
	   Transform_Next_Point(pptr, 1);	/* pptr -> Pj+1 */
	   i = 1;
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
	      if (normal)
		 Coord_F3D(&(ctx->ctx_normal),
			(pptr - 3)->f.x, (pptr - 3)->f.y, (pptr - 3)->f.z);
	      else
		{
	         ctx->CTX_COLOR = *((COLOR *) pptr - 3);
	         Color_Raster(ras, pptr - 3);
		}
	      i = (i + 1) & 3;
	      Transform_Next_Point(qptr, i);
	      triangle(ras, p, i - 2);
	      i = (i + 1) & 3;
	      Transform_Next_Point(pptr, i)
	      triangle(ras, p, i - 2);		/* next j */
	     }
	   while (--s != -1);			/* next quad across */
          }
	while (--tdim != -1);			/* next row down */
	Clear_Et(FB_et);
	return ((PATH_POINT *) qptr - 1);
}

/****
 *
 * triangle(ras, p, i)
 * Draw a triangle given 3 vertices
 *
 ****/
static
triangle(ras, p, i)
/*    --needs--			 */
FAST	POINT_F3D *p;
FAST	int	i;
{
FAST	POLY_EDGE *ep;
FAST	ET	et = FB_et;

	Clear_Et(et);
	ep = Get_Et(et, ET_CUR);
	i &= 3;
	ep->edge_type = LINE_EDGE_TYPE_FLT;
	ep->xstart.f = p[i].x,
	ep->ystart.f = p[i].y,
	ep->zstart.f = p[i].z;
	i = (i + 1) & 3;
	ep->xend.f = p[i].x,
	ep->yend.f = p[i].y,
	ep->zend.f = p[i].z;
	Next_Et(et, ep);
	ep->edge_type = LINE_EDGE_TYPE_FLT;
	ep->xstart.f = p[i].x,
	ep->ystart.f = p[i].y,
	ep->zstart.f = p[i].z;
	i = (i + 1) & 3;
	ep->xend.f = p[i].x,
	ep->yend.f = p[i].y,
	ep->zend.f = p[i].z;
	Next_Et(et, ep);
	ep->edge_type = LINE_EDGE_TYPE_FLT;
	ep->xstart.f = p[i].x,
	ep->ystart.f = p[i].y,
	ep->zstart.f = p[i].z;
	i = (i - 2) & 3;
	ep->xend.f = p[i].x,
	ep->yend.f = p[i].y,
	ep->zend.f = p[i].z;
	Next_Et(et, ep);
	End_Et(et);
	sh_fb_Triangle_Shape(ras, Get_Et(et, ET_START));
}

#endif	/* SH_SMALL */
