#ifndef lint
static char sccsid[] = "@(#)clipVec.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif

/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@  @      @@@  @@@@   @   @  @@@@@   @@@
 *	@     @       @   @   @  @   @  @      @
 *	@     @       @   @@@@   @   @  @@@@   @
 *	@     @       @   @       @ @   @      @
 *	 @@@  @@@@@  @@@  @        @    @@@@@   @@@
 *
 * Vector clipping to context view volume/area. 2D context view
 * area clipping is be based on the Cohen - Sutherland algorithm
 * possibly changing to the Nicholl-Lee algorithm in the future
 * (see "An Efficient New Algorithm for 2D Line Clipping",
 * Nicholl-Lee, SIGGRAPH Conference Proceedings, 1987, pg 253).
 *
 ****/

#include "di/shapes.h"
#include "di/fb_render.h"
#include "di/clip.h"
#include "sh_CTX.h"
#include "sh_TRANS.h"

#ifndef	NO_VIEW_CLIP
/****
 *
 *  sh_clip_vec_2d(p, q, cp)
 *		clips line from point p to point q against context clip
 *		boundry as posted in global variables sh_{x,y}{min,max}.
 *
 * returns  0  if the whole vector is rejected,
 *          1  otherwise with the points clipped.
 *
 ****/
Sgn32
sh_clip_vec_2d (p1, p2, ctx)
FAST	POINT_F2D	*p1, *p2;	/* vertices of vector to be clipped */
FAST	CONTEXT	ctx;
{
FAST	CTX_clip_planes	cp = FB_clip_planes;

FAST	outcode	oc1, oc2;	/* out codes for points 1 & 2 */
FAST	float	x1 = p1->x,	/* coordinates of points 1 & 2 */
		y1 = p1->y, 
		x2 = p2->x,
		y2 = p2->y;
FAST	float	dy_over_dx;

	Vector_Outcode(x1, y1, cp, oc1);
	Vector_Outcode(x2, y2, cp, oc2);

	if (!(oc1 | oc2)) return 1;
	if (oc1 & oc2) return 0;

	dy_over_dx = (y2-y1)/(x2-x1);

	if (oc1 != CLIP_ACCEPT)
	  {
	   if (oc1 & CLIP_LEFT)
	     {
	      Clip_Vec_Vertical(x1, y1, x2, y2, FB_clip_xminf, x1, y1);
	      Vector_Outcode(x1, y1, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc1 & CLIP_RIGHT)
	     {
	      Clip_Vec_Vertical(x1, y1, x2, y2, FB_clip_xmaxf, x1, y1);
	      Vector_Outcode(x1, y1, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   if (oc1 & CLIP_TOP)
	     {
	      Clip_Vec_Horizontal(x1, y1, x2, y2, FB_clip_yminf, x1, y1);
	      Vector_Outcode(x1, y1, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc1 & CLIP_BOTTOM)
	     {
	      Clip_Vec_Horizontal(x1, y1, x2, y2, FB_clip_ymaxf, x1, y1);
	      Vector_Outcode(x1, y1, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	  }

	if (oc2 != CLIP_ACCEPT)
	  {
	   if (oc2 & CLIP_LEFT)
	     {
	      Clip_Vec_Vertical(x1, y1, x2, y2, FB_clip_xminf, x2, y2);
	      Vector_Outcode(x2, y2, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc2 & CLIP_RIGHT)
	     {
	      Clip_Vec_Vertical(x1, y1, x2, y2, FB_clip_xmaxf, x2, y2);
	      Vector_Outcode(x2, y2, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   if (oc2 & CLIP_TOP)
	     {
	      Clip_Vec_Horizontal(x1, y1, x2, y2, FB_clip_yminf, x2, y2);
	      Vector_Outcode(x2, y2, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc2 & CLIP_BOTTOM)
	     {
	      Clip_Vec_Horizontal(x1, y1, x2, y2, FB_clip_ymaxf, x2, y2);
	      Vector_Outcode(x2, y2, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	  }
   	p1->x = x1;
   	p1->y = y1;
   	p2->x = x2;
   	p2->y = y2;
	return 1;
}

/****
 *
 *  sh_clip_vec_3d(p, q, cp)
 *		clips line from point p to point q against context clip
 *		boundry as posted in global variables sh_{x,y}{min,max}.
 *
 * returns  0  if the whole vector is rejected,
 *          1  otherwise with the points clipped.
 *
 ****/
Sgn32
sh_clip_vec_3d (p1, p2, ctx)
FAST	POINT_F3D	*p1, *p2;	/* vertices of vector to be clipped */
FAST	CONTEXT	ctx;
{
FAST	CTX_clip_planes	cp = FB_clip_planes;

FAST	outcode	oc1, oc2;	/* out codes for points 1 & 2 */

FAST	float	dy_over_dx,	/* slope of the line */
		dz_over_dx,
		dz_over_dy;

	Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);

	if (!(oc1 | oc2)) return 1;
	if (oc1 & oc2) return 0;

	dy_over_dx = (p2->y - p1->y) / (p2->x - p1->x);
	dz_over_dx = (p2->z - p1->z) / (p2->x - p1->x);
	dz_over_dy = (p2->z - p1->z) / (p2->y - p1->y);

	if (oc1 != CLIP_ACCEPT)
	  {
	   if (oc1 & CLIP_LEFT)
	     {
	      Clip_Vec_Vertical_3D(p1->x, p1->y, p1->z, 
		p2->x, p2->y, p2->z, FB_clip_xminf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc1 & CLIP_RIGHT)
	     {
	      Clip_Vec_Vertical_3D(p1->x, p1->y, p1->z, 
		p2->x, p2->y, p2->z, FB_clip_xmaxf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   if (oc1 & CLIP_TOP)
	     {
	      Clip_Vec_Horizontal_3D(p1->x, p1->y, p1->z, 
		p2->x, p2->y, p2->z, FB_clip_yminf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc1 & CLIP_BOTTOM)
	     {
	      Clip_Vec_Horizontal_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_ymaxf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }

	   if (oc1 & CLIP_FRONT)
	     {
	      Clip_Vec_Z_3D(p1->x, p1->y, p1->z, 
		p2->x, p2->y, p2->z, FB_clip_zminf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc1 & CLIP_BACK)
	     {
	      Clip_Vec_Z_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_zmaxf, p1->x, p1->y, p1->z);
	      Vector_Outcode_3D(p1->x, p1->y, p1->z, cp, oc1);
	      if (oc1 & oc2) return 0;
	     }
	  }

	if (oc2 != CLIP_ACCEPT)
	  {
	   if (oc2 & CLIP_LEFT)
	     {
	      Clip_Vec_Vertical_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_xminf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc2 & CLIP_RIGHT)
	     {
	      Clip_Vec_Vertical_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_xmaxf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   if (oc2 & CLIP_TOP)
	     {
	      Clip_Vec_Horizontal_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_yminf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc2 & CLIP_BOTTOM)
	     {
	      Clip_Vec_Horizontal_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_ymaxf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   if (oc2 & CLIP_FRONT)
	     {
	      Clip_Vec_Z_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_zminf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	   else if (oc2 & CLIP_BACK)
	     {
	      Clip_Vec_Z_3D(p1->x, p1->y, p1->z,
		p2->x, p2->y, p2->z, FB_clip_zmaxf, p2->x, p2->y, p2->z);
	      Vector_Outcode_3D(p2->x, p2->y, p2->z, cp, oc2);
	      if (oc1 & oc2) return 0;
	     }
	  }
	return 1;
}


/****
 *
 *  sh_clip_vec_3h(p, q, ctx)
 *	clips line from point p to point q against the viewing pyramid.
 *
 * returns  0  if the whole vector is rejected,
 *          1  otherwise with the points clipped.
 *
 * The algorithm used here is based on the 'Window-Edge Coordinates', 
 * Section 23-1 of the book 'Principles of Interactive Computer
 * Graphics' by Newman & Sproull. 
 *
 ****/
Sgn32
sh_clip_vec_3h (p1, p2, ctx)
FAST	POINT_F3H	*p1, *p2;	/* vertices of vector to be clipped */
FAST	CONTEXT ctx;
{
FAST	CTX_clip_planes	cp = FB_clip_planes;
FAST	outcode	oc1, oc2;	/* out codes for points 1 & 2 */
FAST	float t1, t2, t;

	Vector_Outcode_3H(p1->x, p1->y, p1->z, p1->w, cp, oc1);
	Vector_Outcode_3H(p2->x, p2->y, p2->z, p2->w, cp, oc2);

	/* No clipping needed for both end points */
	if (!(oc1 | oc2)) goto div_vdc;

	/* Logical AND -- both points need to be clipped against the
	 * same plane, ie, either both need to be clipped on LEFT,
	 * or RIGHT, etc.   This indicates a trivial reject.
	 */
	if (oc1 & oc2) return 0;

	t1 = 0;
	t2 = 1.0;

	if (oc1 & CLIP_LEFT){
	   t = (p1->w + p1->x) / ((p1->w + p1->x) - (p2->w + p2->x));
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_LEFT){
	   t = (p1->w + p1->x) / ((p1->w + p1->x) - (p2->w + p2->x));
	   if (t2 > t) t2 = t;
	}

	if (oc1 & CLIP_RIGHT){
	   t = (p1->w - p1->x) / ((p1->w - p1->x) - (p2->w - p2->x));
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_RIGHT){
	   t = (p1->w - p1->x) / ((p1->w - p1->x) - (p2->w - p2->x));
	   if (t2 > t) t2 = t;
	}

	if (oc1 & CLIP_BOTTOM){
	   t = (p1->w + p1->y) / ((p1->w + p1->y) - (p2->w + p2->y));
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_BOTTOM){
	   t = (p1->w + p1->y) / ((p1->w + p1->y) - (p2->w + p2->y));
	   if (t2 > t) t2 = t;
	}

	if (oc1 & CLIP_TOP){
	   t = (p1->w - p1->y) / ((p1->w - p1->y) - (p2->w - p2->y));
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_TOP){
	   t = (p1->w - p1->y) / ((p1->w - p1->y) - (p2->w- p2->y));
	   if (t2 > t) t2 = t;
	}

	if (oc1 & CLIP_FRONT){
	   t =  p1->z / (p1->z - p2->z);
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_FRONT){
	   t =  p1->z / (p1->z - p2->z);
	   if (t2 > t) t2 = t;
	}

	if (oc1 & CLIP_BACK){
	   t = (p1->w - p1->z) / ((p1->w - p1->z) - (p2->w- p2->z));
	   if (t1 < t) t1 = t;
	}else
	if (oc2 & CLIP_BACK){
	   t = (p1->w - p1->z) / ((p1->w - p1->z) - (p2->w- p2->z));
	   if (t2 > t) t2 = t;
	}

	if (t2 < t1) return 0;

	/* Using the 't', we can calculate the X, Y, Z coordinate of the
	 * the clipped point.
	 */
	{
	/* We have to calculate dx, dy, dz, dw here because these
	 * may get changed after we clipped p2
	 */
	FAST	float dx = (p2->x - p1->x);
	FAST	float dy = (p2->y - p1->y);
	FAST	float dz = (p2->z - p1->z);
	FAST	float dw = (p2->w - p1->w);
	if (t2 != 1.0){
	    p2->x =  p1->x + t2 * dx;
	    p2->y =  p1->y + t2 * dy;
	    p2->z =  p1->z + t2 * dz;
	    p2->w =  p1->w + t2 * dw;
	}
	if(t1 != 0){
	    p1->x =  p1->x + t1 * dx;
	    p1->y =  p1->y + t1 * dy;
	    p1->z =  p1->z + t1 * dz;
	    p1->w =  p1->w + t1 * dw;
	}
	}

	/* The two end points of the vector are now clipped, we need
	 * to do the perspective divide and make the point goes
	 * through Inverse of the Normalize transform and the VDC transform.
	 * The product of these two transform is stored in ctx->ctx_Ncat.
	 * If the w is 0, we clipped the whole vector.
	 */
	if (p1->w == 0 || p2->w == 0) return 0;

div_vdc:
	 p1->x /= p1->w; p1->y /= p1->w; p1->z /= p1->w;
	 p2->x /= p2->w; p2->y /= p2->w; p2->z /= p2->w;

	/*
	 *        [X Y Z 1] * ctx->ctx_Ncat  = [X' Y' Z' 1]
	 * Since the Z value is always ignored when rendering to the screen,
	 * we only need to calculate the X and Y value.
	 */
	 {
	  FAST	float *mp;

	  mp = (float *) Get_Transform(ctx->ctx_Ncat,trans_mtx_flt);
	  t1 = p1->x * mp[0] + p1->y * mp[4] + p1->z * mp[8] + mp[12];
	  t2 = p1->x * mp[1] + p1->y * mp[5] + p1->z * mp[9] + mp[13];
	  p1->x = t1;
	  p1->y = t2;

	  t1 = p2->x * mp[0] + p2->y * mp[4] + p2->z * mp[8] + mp[12];
	  t2 = p2->x * mp[1] + p2->y * mp[5] + p2->z * mp[9] + mp[13];
	  p2->x = t1;
	  p2->y = t2;
	 }
	  return 1;
}

#endif /* NO_VIEW_CLIP */
