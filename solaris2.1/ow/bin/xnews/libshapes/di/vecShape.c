#ident "@(#)vecShape.c	23.5 91/07/07 LIBSHAPES_DI SMI"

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


/****
 *
 *	@   @  @@@@@   @@@   @@@   @   @   @@@   @@@@   @@@@@
 *	@   @  @      @     @      @   @  @   @  @   @  @
 *	@   @  @@@@   @      @@@   @@@@@  @@@@@  @@@@   @@@@
 *	 @ @   @      @         @  @   @  @   @  @      @
 *	  @    @@@@@   @@@   @@@   @   @  @   @  @      @@@@@
 *
 *      Draw vector into SHAPE object.
 *
 ****/
#include "di/shapes.h" 
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "mem/vec_typ.h"

#define CLIP_LEFT	0x08
#define CLIP_RIGHT	0x04
#define CLIP_TOP	0x02
#define CLIP_BOTTOM	0x01

#define TRIVIAL_ACCEPT	1
#define DO_CLIP		2

#ifdef NEWSHAPE
#undef lfloorfr
#define lfloorfr(x) ((int)(x))
#undef floorfr
#define floorfr(x) ((int)(x))
#endif

/****
 *
 * sh_fb_L2Ds(raster, p)
 * Create a SHAPE description for a vector connecting
 * the current pen position specified in the graphics
 * context to point "p".
 *
 * The routine uses a modified general brezenham line algorithm.
 *
 * This algorithm will clip the vector against 
 * the rectangular region defined by the extents of the
 * clip shape - not against the entire clip shape. This will
 * be done prior to rendering.
 *
 ****/
void
sh_fb_L2Ds(raster, p)
/*    --needs--			 */
	RASTER		raster;	/* raster to draw into */
	POINT_2D	*p;	/* vector endpoint */
{
	CONTEXT	fb = FB_ctx;
extern	SHAPE	sh_shape_temp;
extern	SHAPE	sh_shape_temp1;
	BRES_CB	cb;
	ENTRY	xstart,ystart;
	Sgn32	dx_save,dy_save;
	int	rc;

       {
	FAST Sgn32	dx,dy;
       {
	FAST ENTRY	x1,y1,x2,y2;
	FAST SHAPE	ptr;
/*
 * perform fract -> int conversion while init'ing globals
 */
	x1 = lfloorfr(FB_pen.x);
	y1 = lfloorfr(FB_pen.y);
	x2 = lfloorfr(p->x);
	y2 = lfloorfr(p->y);
	if (y2 < y1)
	  {
	   swap_coord(y1, y2, dx);
	   swap_coord(x1, x2, dx);
	  }
	xstart = x1;
	ystart = y1;
/*
 * get clipping retangle and adjust to (xstart,ystart)
 */
	ptr = Get_Raster(raster, ras_clip_shape);
	cb.xmin = ptr->SHAPE_XMIN - x1;
	cb.ymin = ptr->SHAPE_YMIN - y1;
	cb.xmax = ptr->SHAPE_XMAX - x1 - 1;
	cb.ymax = ptr->SHAPE_YMAX - y1 - 1;
	if ((cb.xmin > cb.xmax) || (cb.ymin > cb.ymax))
	   return;
	dx = x2 - x1;
	dy = y2 - y1;
       }
/*
 * Do clip code calculations
 */
       {
	FAST Unsgn8	c1,c2;

	if (0 < cb.xmin)
	   c1 = CLIP_LEFT;
	else if (0 > cb.xmax)
	   c1 = CLIP_RIGHT;
	else c1 = 0;
	if (0 < cb.ymin)
	   c1 += CLIP_TOP;
	else if (0 > cb.ymax)
	   c1 += CLIP_BOTTOM;
	if (dx < cb.xmin)
	   c2 = CLIP_LEFT;
	else if (dx > cb.xmax)
	   c2 = CLIP_RIGHT;
	else c2 = 0;
	if (dy < cb.ymin)
	   c2 += CLIP_TOP;
	else if (dy > cb.ymax)
	   c2 += CLIP_BOTTOM;
/*
 * trivial accept or trivial reject
 */
	if (c1 == 0 && c2 == 0)
	   rc = TRIVIAL_ACCEPT;
	else if (c1 & c2)
	   return;
	else rc = DO_CLIP;
       }

/*
 * split into 4 cases
 * 1) 1 pixel case
 * 2) vertical case
 * 3) horizontal case
 * 4) other
 */
	if (dx == 0)
	  {
	   if (dy == 0)
	     goto vec_1pix;
	   else
	     goto vec_vert;
	  }
	else if (dy == 0)
	  goto vec_hori;
	else
	  goto vec_general;
/*
 * 1PIXEL CASE
 */
vec_1pix:
	goto vec_vert;
/*
 * VERTICAL CASE
 */
vec_vert:
       {
	FAST ENTRY	ytop, ybottom;
	FAST SHAPE	r_ptr;
	FAST ENTRY	*s_ptr;

	ytop = ystart + max_coord(0, cb.ymin);
	ybottom = ystart + min_coord(dy, cb.ymax);
/*
 * Initialize the header block for the shape to be built.
 * A horizontal line can be represented by a single pixel
 * wide rectangle.
 */ 
	if (!(r_ptr = Size_Shape(sh_shape_temp,  SHAPE_RECT_SIZE)))
	   return;	/* OOM OK - non-destructive */
	sh_shape_temp = r_ptr;
	r_ptr->SHAPE_XMIN = xstart;		/* X min */
	r_ptr->SHAPE_YMIN = ytop;		/* Y min */
	r_ptr->SHAPE_XMAX = xstart + 1;		/* X max */
	r_ptr->SHAPE_YMAX = ybottom + 1;	/* Y max */
	goto fini;
       }
/*
 * HORIZONTAL CASE
 */
vec_hori:
       {
	FAST	SHAPE	r_ptr;
	FAST	ENTRY	*s_ptr;
	 	ENTRY	xleft, xright;

	if (dx >= 0)				/* Horizontal, ---> */
	  {
	   xleft = xstart + max_coord(0, cb.xmin);
	   xright = xstart + min_coord(dx, cb.xmax);
	  }
	else					/* Horizontal, <--- */
	  {
	   xleft = xstart + max_coord(dx, cb.xmin);
	   xright = xstart + min_coord(0, cb.xmax);
	  }
/*
 * Initialize the header block for the shape to be built.
 * A horizontal line can be represented by a single pixel
 * wide rectangle.
 */ 
	if (!(r_ptr = Size_Shape(sh_shape_temp, SHAPE_RECT_SIZE)))
	   return;	/* OOM OK - non-destrucive */
	sh_shape_temp = r_ptr;
	r_ptr->SHAPE_XMIN = xleft;		/* X min */
	r_ptr->SHAPE_YMIN = ystart;		/* Y min */
	r_ptr->SHAPE_XMAX = xright + 1;		/* X max */
	r_ptr->SHAPE_YMAX = ystart + 1;		/* Y max */
	goto fini;
       }
/*
 * GENERAL CASE
 */
vec_general:
	if (dx >= 0)
	  {
	   if (dx >= dy)
	      cb.oct = 1;
	   else
	      cb.oct = 2;
	  }
	else
	  {
	   if (-dx >= dy)
	      cb.oct = 4;
	   else
	      cb.oct = 3;
	  }
	dx_save = dx;
	dy_save = dy;
       }
/*
 * Generate the general case
 */
       {
	FAST int	err,erra,errb;
	FAST int	count;
       {
	FAST Sgn32	dx = dx_save;
	FAST Sgn32	dy = dy_save;

	if (dx < 0)
	   dx = -dx;
/*
 * calc params
 */
	switch(cb.oct)
	  {
	   case 1:
	   count = dx + 1;
	   erra = 2 * dy;
	   errb = 2 * dx;
	   err = -dx;
	   break;

	   case 2:
	   count = dy + 1;
	   erra = 2 * dx;
	   errb = 2 * dy;
	   err = -dy;
	   break;

	   case 3:
	   count = dy + 1;
	   erra = 2 * dx;
	   errb = 2 * dy;
	   err = -dy;
	   err -= 1;	/* REMIND: round it to right ??? */
	   break;

	   case 4:
	   count = dx + 1;
	   erra = 2 * dy;
	   errb = 2 * dx;
	   err = -dx;
	   break;
	  }
/*
 * if not trivial accept do clip
 */
	if (rc == DO_CLIP)
	  {
	   cb.dx = dx;
	   cb.dy = dy;
	   if (sh_clip_vec2d(&cb) == VECTOR_REJECT)
		return;
	   count = cb.count;
	   err = cb.err;
	   xstart += cb.x1;
	   ystart += cb.y1;
	  }
       }
/*
 * LOOP
 */
       {
	FAST	ENTRY	x = xstart, y = ystart;
	FAST	SHAPE	r_ptr;
	FAST	ENTRY   *s_ptr;
		ENTRY	xsave, ysave;
		int	n;
/*
 * allocate space for rectangles
 */
	if (dx_save < 0)
		dx_save = -dx_save;
	n = min_coord(dx_save, dy_save) + 1;

	if (!(r_ptr = Size_Shape(sh_shape_temp, sizeof(ENTRY) * n * 5 + 100)))
	   return;	/* OOM OK - non-destructive */

	r_ptr->SHAPE_YMIN = ystart;		/* Y min */
	r_ptr->SHAPE_YMAX = ystart + count;	/* Y max */	

	assert(r_ptr->SHAPE_YMIN <= r_ptr->SHAPE_YMAX);

/*
 * Get pointer to start of data area
 */
	assert(ShapeHasData(r_ptr));
	s_ptr = Get_Shape(r_ptr, shape_start);
	xsave = x;
	ysave = y;

	switch (cb.oct)
	  {
	   case 1:
	   r_ptr->SHAPE_XMIN = xstart;		/* X min */
	   r_ptr->SHAPE_XMAX = xstart + count;	/* X max */
	   assert(r_ptr->SHAPE_XMIN <= r_ptr->SHAPE_XMAX);

	   while (--count)
	     {
	      if ((err += erra) >= 0)
		{
		 err -= errb;
		 RECT_DATA(s_ptr, xsave, x, y, y);
		 y += 1;
		 xsave = x + 1;
		}
	      x++;
	     }
	   RECT_DATA(s_ptr, xsave, x, y, y);
	   break;

	   case 2:
	   r_ptr->SHAPE_XMIN = xstart;		/* X min */
	   r_ptr->SHAPE_XMAX = xstart + count;	/* X max */
	   assert(r_ptr->SHAPE_XMIN <= r_ptr->SHAPE_XMAX);

	   while (--count)
	     {
	      if ((err += erra) >= 0)
		{
		 err -= errb;
		 RECT_DATA(s_ptr, x, x, ysave, y);
		 x += 1;
		 ysave = y + 1;
		}
	      y++;
	     }
	   RECT_DATA(s_ptr, x, x, ysave, y);
	   break;
	   	
	   case 3:
	   r_ptr->SHAPE_XMIN = xstart - count;	/* X min */
	   r_ptr->SHAPE_XMAX = xstart; 		/* X max */
	   assert(r_ptr->SHAPE_XMIN <= r_ptr->SHAPE_XMAX);

	   while (--count)
	     {
	      if ((err += erra) >= 0)
		{
		 err -= errb;
		 RECT_DATA(s_ptr, x, x, ysave, y);
		 x -= 1;
		 ysave = y + 1;
		}
	      y++;
	     }
	   RECT_DATA(s_ptr, x, x, ysave, y);
	   break;
	   
	   case 4:
	   r_ptr->SHAPE_XMIN = xstart - count;	/* X min */
	   r_ptr->SHAPE_XMAX = xstart + 1;	/* X max */
	   assert(r_ptr->SHAPE_XMIN <= r_ptr->SHAPE_XMAX);

	   while (--count)
	     {
	      if ((err += erra) >= 0)
		{
		 err -= errb;
		 RECT_DATA(s_ptr, x, xsave, y, y);
		 y += 1;
		 xsave = x - 1;
		}
	      x--;
	     }
	   RECT_DATA(s_ptr, x, xsave, y, y);
	   break;

	   default:
	   break;
	  }
	END_DATA(s_ptr);
       }
       }
fini:
/*
 * if CAP_NOTLAST then remove the last point from the shape
 */
	if (Get_Context(fb, CTX_LINE_CAP) != CTX_CAP_NOTLAST)
	  {
	   RenderShape(raster, FB_attrs, Intersect_Shape(sh_shape_temp,
		Get_Raster(raster, ras_clip_shape), sh_shape_temp1));
	  }
	else
	  {
	   FAST	SHAPE	r_ptr;
	   FAST	ENTRY	*s_ptr;
		SHAPE	diffshape;
		ENTRY	xend = lfloorfr(p->x);
		ENTRY	yend = lfloorfr(p->y);

	   if ((r_ptr = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) == NULL)
	      return;
	   r_ptr->SHAPE_XMIN = xend;
	   r_ptr->SHAPE_YMIN = yend;
	   r_ptr->SHAPE_XMAX = xend + 1;
	   r_ptr->SHAPE_YMAX = yend + 1;
	   diffshape = Differ_Shape(sh_shape_temp, r_ptr, NULL);
	   Destroy_Obj(r_ptr);
	   if (Get_Shape(diffshape, SHAPE_EMPTY))
	     {
	      Destroy_Obj(diffshape);
	      return;
	     }
	   RenderShape(raster, FB_attrs, Intersect_Shape(diffshape,
		Get_Raster(raster, ras_clip_shape), sh_shape_temp1));

	   Destroy_Obj(diffshape);
	  }
}

/****
 *
 * sh_clip_vec2d(bres_cb)
 * Clip the vector x1,y1 -> x2,y2 to the rectangle xmin,xmax, ymin,ymax.
 * The initial error term and pixel count is returned in the control
 * block.
 *
 * Returns:
 *   VECTOR_REJECT if the vector is entirely clipped away.
 *   VECTOR_ACCEPT if part of the vector is still visible.
 *
 ****/
int
sh_clip_vec2d (cb)
FAST	BRES_CB	*cb;
{
FAST	Sgn32	x1,y1,x2,y2;
FAST	Sgn32	dx,dy;

	dx = cb->dx;
	dy = cb->dy;
	x1 = y1 = 0;
	x2 = dx;
	y2 = dy;
/*
 * flip the clip rectangle in x if oct==3-6
 */
	if (cb->oct >= 3 && cb->oct <= 6)
	  {
	   FAST ENTRY	tmp;

	   tmp = cb->xmin;
	   cb->xmin = -cb->xmax;
	   cb->xmax = -tmp;
	  }
/*
 * flip the clip rectangle in y if oct==5-8
 */
	if (cb->oct >= 5 && cb->oct <= 8)
	  {
	   FAST ENTRY	tmp;

	   tmp = cb->ymin;
	   cb->ymin = -cb->ymax;
	   cb->ymax = -tmp;
	  }

/*
 * Test against possible overflow conditions.
 * Shapes only allows input of short values (the
 * upper 16 bit of fracts. However, this allows
 * for a possible maximum dx or dy of 2*(1<<15 - 1).
 * While delta's are maintained as int's for this reason,
 * the lines below (eg cb->ymin*2*dx) can still
 * cause overflow. To eliminate this possibility,
 * dx's and dy's are scaled if they exceed 1<<15 - 1.
 */
	while ( (dx > floorfr(FRHUGE)) || (dx < -floorfr(FRHUGE)) || 
		(dy > floorfr(FRHUGE)) || (dy < -floorfr(FRHUGE)) )
	  {
	   dx /= 2;
	   dy /= 2;
	  }

/*
 * Clip endpoints agains the clipping rectangle
 */
	switch (cb->oct)
	  {
	   case 8:
	   case 5:
	   case 1:
	   case 4:
/*
 * clip point (x1,y1)
 */ 
	   if (x1 < cb->xmin)
	     {
	      x1 = cb->xmin;
	      y1 = (cb->xmin*2*dy + dx) / (2*dx);
	      cb->del_head = 1;
	     }
	   if (y1 < cb->ymin)
	     {
	      y1 = cb->ymin;
	      x1 = (cb->ymin*2*dx - dx + 2*dy - 1) / (2*dy);
	      cb->del_head = 1;
	     }
	   if (x1 > cb->xmax || y1 > cb->ymax)
	     return VECTOR_REJECT;
/*
 * clip point (x2,y2)
 */ 
	   if (x2 > cb->xmax)
	     {
	      x2 = cb->xmax;
	      y2 = (cb->xmax*2*dy + dx) / (2*dx);
	      cb->del_tail = 1;
	     }
	   if (y2 > cb->ymax)
	     {
	      y2 = cb->ymax;
	      x2 = (cb->ymax*2*dx + dx - 1) / (2*dy);
	      cb->del_tail = 1;
	     }
	   if (x1 < cb->xmin || y1 < cb->ymin)
	     return VECTOR_REJECT;
	   break;

	   case 2:
	   case 7:
/*
 * clip point (x1,y1)
 */ 
	   if (y1 < cb->ymin)
	     {
	      y1 = cb->ymin;
	      x1 = (cb->ymin*2*dx + dy) / (2*dy);
	      cb->del_head = 1;
	     }
	   if (x1 < cb->xmin)
	     {
	      x1 = cb->xmin;
	      y1 = (cb->xmin*2*dy - dy + 2*dx - 1) / (2*dx);
	      cb->del_head = 1;
	     }
	   if (y1 > cb->ymax || x1 > cb->xmax)
		return VECTOR_REJECT;
/*
 * clip point (x2,y2)
 */ 
	   if (y2 > cb->ymax)
	     {
	      y2 = cb->ymax;
	      x2 = (cb->ymax*2*dx + dy) / (2*dy);
	      cb->del_tail = 1;
	     }
	   if (x2 > cb->xmax)
	     {
	      x2 = cb->xmax;
	      y2 = (cb->xmax*2*dy + dy - 1) / (2*dx);
	      cb->del_tail = 1;
	     }
	   if (y1 < cb->ymin || x1 < cb->xmin)
	      return VECTOR_REJECT;
	   break;

	   case 3:
	   case 6:
/*
 * clip point (x1,y1)
 */ 
	   if (y1 < cb->ymin)
	     {
	      y1 = cb->ymin;
	      x1 = (cb->ymin*2*dx + dy - 1) / (2*dy);
	      cb->del_head = 1;
	     }
	   if (x1 < cb->xmin)
	     {
	      x1 = cb->xmin;
	      y1 = (cb->xmin*2*dy - dy + 2*dx) / (2*dx);
	      cb->del_head = 1;
	     }
	   if (y1 > cb->ymax || x1 > cb->xmax)
	      return VECTOR_REJECT;
/*
 * clip point (x2,y2)
 */ 
	   if (y2 > cb->ymax)
	     {
	      y2 = cb->ymax;
	      x2 = (cb->ymax*2*dx + dy - 1) / (2*dy);
	      cb->del_tail = 1;
	     }
	   if (x2 > cb->xmax)
	     {
	      x2 = cb->xmax;
	      y2 = (cb->xmax*2*dy + dy) / (2*dx);
	      cb->del_tail = 1;
	     }
	   if (y1 < cb->ymin || x1 < cb->xmin)
	      return VECTOR_REJECT;
	   break;
	  }

	switch (cb->oct)
	  {
	   case 1:
	   cb->err = -dx + x1*2*dy - y1*2*dx;
	   cb->x1 = x1;
	   cb->y1 = y1;
	   cb->count = x2 - x1 + 1;
	   break;

	   case 2:
	   cb->err = -dy + y1*2*dx - x1*2*dy;
	   cb->x1 = x1;
	   cb->y1 = y1;
	   cb->count = y2 - y1 + 1;
	   break;

	   case 3:
	   cb->err = (-dy - 1) + y1*2*dx - x1*2*dy;
	   cb->x1 = -x1;
	   cb->y1 = y1;
	   cb->count = y2 - y1 + 1;
	   break;

	   case 4:
	   cb->err = -dx + x1*2*dy - y1*2*dx;
	   cb->x1 = -x1;
	   cb->y1 = y1;
	   cb->count = x2 - x1 + 1;
	   break;

	   case 5:
	   cb->err = -dx + x1*2*dy - y1*2*dx;
	   cb->x1 = -x1;
	   cb->y1 = -y1;
	   cb->count = x2 - x1 + 1;
	   break;

	   case 6:
	   cb->err = (-dy - 1) + y1*2*dx - x1*2*dy;
	   cb->x1 = -x1;
	   cb->y1 = -y1;
	   cb->count = y2 - y1 + 1;
	   break;

	   case 7:
	   cb->err = -dy + y1*2*dx - x1*2*dy;
	   cb->x1 = x1;
	   cb->y1 = -y1;
	   cb->count = y2 - y1 + 1;
	   break;

	   case 8:
	   cb->err = -dx + x1*2*dy - y1*2*dx;
	   cb->x1 = x1;
	   cb->y1 = -y1;
	   cb->count = x2 - x1 + 1;
	   break;
	  }
	return VECTOR_ACCEPT;
}
