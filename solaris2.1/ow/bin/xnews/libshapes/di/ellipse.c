#ident  "@(#)ellipse.c	23.15 92/10/08 LIBSHAPES_DI SMI"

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


#ifndef	NEWSHAPE
/****
 *
 *      @@@@@  @    @     @  @@@@  @@@@  @@@@@
 *      @      @    @     @  @  @  @     @
 *      @@@@   @    @     @  @@@@  @@@@  @@@@
 *      @      @    @     @  @        @  @
 *      @@@@@  @@@@ @@@@  @  @     @@@@  @@@@@
 *
 *	The following routines are found in this file:
 *
 *	sh_shape_ellipse - create a shape description of a filled ellipse
 *	sh_edge_ellipse - create a shape description of an ellipse boundary
 *
 ****/
#include "di/shapes.h"
#include "sh_class.h"
#include "sh_RAS.h"
#include "di/fb_render.h"


/* 
*These two defines exists to fix bugid#1044475. Circles with diameter above
*some threshold would be drawn distorted because the Bresenham's algorithm 
*blew up. 
*/

#define MAXINX  1024
#define MAXINY  1024

typedef struct
  {
   ENTRY el_ymin;
   ENTRY el_ymax;
   ENTRY el_xmin;
   ENTRY el_xmax;
   ENTRY el_xend;
  } ELENTRY;

typedef struct
  {
   ENTRY el_ymin;
   ENTRY el_ymax;
   ENTRY el_x1min;
   ENTRY el_x1max;
   ENTRY el_x2min;
   ENTRY el_x2max;
   ENTRY el_xend;
  } DELENTRY;

typedef union
  {
   ELENTRY *s;
   DELENTRY *d;
  } UELENTRY;

#define	EL_SIZ sizeof(ELENTRY)

#ifdef DEBUG
static Sgn32 sh_ellipse_dbg = 0;
#endif

/****
 *
 * sh_Shape_Ellipse(et);
 *
 * Create a shape description of the interior of
 * an ellipse.
 *
 * Returns ERR if cannot render shape due to an error condition.
 * returns NULL if cannot render because invalid shape (not an ellipse)
 * return a shape pointer if raster is null & ellipse is corrently rendered.
 * return a positve value if raster is valid & ellipse is correctly rendered.
 *
 * This algorithm is a bresenham ellipse walker as modified
 * by Sheue-Ling.
 * 
 ****/
SHAPE
sh_Shape_Ellipse(raster, et)
/*    --needs--			 */
    RASTER     raster;
    POLY_EDGE  *et;
{
/*    --uses--			 */
extern	SHAPE sh_shape_temp1;
FAST	ELENTRY	*elfwd, *elbak, *eltop;
FAST	POLY_EDGE  *p1;

	Sgn32	xmin = fracti(SH_XMAX),	/* total area bounding box */
		ymin = fracti(SH_YMAX),
		xmax = fracti(SH_XMIN),
		ymax = fracti(SH_YMIN);
	Sgn32	dx, dy;		/* height and width */
	SHAPE	shape;
	Sgn32	a;

       /* Initialize the edge values */
        p1 = et[0].nxt;
 
        /* verify have circle, find bounds */
	for (a = 0; a < 4; a++) {

          if (!p1) return(NULL);
          if (p1->edge_type != CONIC_EDGE_TYPE) return(NULL);
 
          /* Convert to fract if floating edges */
          if (p1->edge_type & EDGE_TYPE_FLT) {
            p1->edge_type &= ~EDGE_TYPE_FLT;
            p1->xstart.i = fractf(p1->xstart.f);
            p1->ystart.i = fractf(p1->ystart.f);
            p1->edge.curve_2d.x[0].i = fractf(p1->edge.curve_2d.x[0].f);
            p1->edge.curve_2d.y[0].i = fractf(p1->edge.curve_2d.y[0].f);
            p1->xend.i = fractf(p1->xend.f);
            p1->yend.i = fractf(p1->yend.f);
	  }

	  /* Control point must form right angle */
          if (!(((p1->xstart.i == p1->edge.curve_2d.x[0].i) &&
                 (p1->edge.curve_2d.y[0].i == p1->yend.i)) ||
                ((p1->ystart.i == p1->edge.curve_2d.y[0].i) &&
                 (p1->edge.curve_2d.x[0].i == p1->xend.i)) ) )
             return(NULL);
 
  /* If the curve has curvature other than one. This caused skewed arcs
  *  to be send to the bresenhams routine, thus drawing them upright 
  *  instead of skewed. bugid# 1048120 
  */
	  if ( p1->edge.curve_2d.w[0].i != (FRSQRT2>>1))
	     return(NULL) ; 
 
	  /* Find bounds */
	  if (xmin > p1->edge.curve_2d.x[0].i) xmin = p1->edge.curve_2d.x[0].i;
	  if (xmax < p1->edge.curve_2d.x[0].i) xmax = p1->edge.curve_2d.x[0].i;
	  if (ymin > p1->edge.curve_2d.y[0].i) ymin = p1->edge.curve_2d.y[0].i;
	  if (ymax < p1->edge.curve_2d.y[0].i) ymax = p1->edge.curve_2d.y[0].i;

	  p1 = p1->nxt;
        }

	/* Create the ellipse */
	dx = roundfr(xmax - xmin); 
	dy = roundfr(ymax - ymin);
	xmin = roundfr(xmin); 
	ymin = roundfr(ymin); 

	if (dx >= MAXINX || dy >= MAXINY)
	    return(NULL) ;
	if ((dx == 0) || (dy == 0)) 
	  {
	   Clear_Et(FB_et);			/* trivial reject */
	   if (!raster) return(Temp_Shape(SHAPE_FIXSIZE, 0));
	   else return (((SHAPE)1));
	  }

	/* Allocate shape data region */
	if (!(shape = Temp_Shape(SHAPE_FIXSIZE, sizeof(ENTRY) * 5 * (dy + 2))))
	   return((SHAPE)ERR);

	/* Create Shape description */
	Fellipse_Shape(shape, xmin, ymin, dx, dy);

	if ((raster)&&(shape)) {		/* if filling an area */
	  RenderShape(raster, FB_attrs, Intersect_Shape(shape,
		      &(raster->ras_clip_shape), sh_shape_temp1));
	  Destroy_Shape(shape);
	  Clear_Et(FB_et);
	  return((SHAPE)1);
	} else {
	  Clear_Et(FB_et);
	  return (shape);
	}
}

/****
 *
 * sh_Edge_Ellipse(et);
 *
 * Create a shape description for the boundary of an ellipse.
 *
 * Returns ERR if cannot render shape due to an error condition.
 * returns NULL if cannot render because invalid shape (not an ellipse)
 * return a shape pointer if raster is null & ellipse is corrently rendered.
 * return a positve value if raster is valid & ellipse is correctly rendered.
 *
 ****/
SHAPE
sh_Edge_Ellipse(raster, et)
/*    --needs--			 */
    RASTER     raster;
    POLY_EDGE  *et;
{
/*    --uses--			 */
extern	SHAPE sh_shape_temp1;
FAST	POLY_EDGE  *p1;

	Sgn32	xmin = fracti(SH_XMAX),	/* total area bounding box */
		ymin = fracti(SH_YMAX),
		xmax = fracti(SH_XMIN),
		ymax = fracti(SH_YMIN);
	Sgn32	dx, dy;		/* height and width */
	Sgn32	a, b;
	SHAPE	shape;

       /* Initialize the edge values */
        p1 = et[0].nxt;
 
        /* verify have circle, find bounds */
	for (a = 0; a < 4; a++) {

          if (!p1) return(NULL);
          if (p1->edge_type != CONIC_EDGE_TYPE) return(NULL);
 
          /* Convert to fract if floating edges */
          if (p1->edge_type & EDGE_TYPE_FLT) {
            p1->edge_type &= ~EDGE_TYPE_FLT;
            p1->xstart.i = fractf(p1->xstart.f);
            p1->ystart.i = fractf(p1->ystart.f);
            p1->edge.curve_2d.x[0].i = fractf(p1->edge.curve_2d.x[0].f);
            p1->edge.curve_2d.y[0].i = fractf(p1->edge.curve_2d.y[0].f);
            p1->xend.i = fractf(p1->xend.f);
            p1->yend.i = fractf(p1->yend.f);
	  }

          if ((abs(floorfr(p1->xstart.i)) > 30000) ||
          	(abs(floorfr(p1->ystart.i)) > 30000) ||
          	(abs(floorfr(p1->yend.i)) > 30000) ||
          	(abs(floorfr(p1->xend.i)) > 30000))
			return (ERR);

	  /* Control point must form right angle */
          if (!(((p1->xstart.i == p1->edge.curve_2d.x[0].i) &&
                 (p1->edge.curve_2d.y[0].i == p1->yend.i)) ||
                ((p1->ystart.i == p1->edge.curve_2d.y[0].i) &&
                 (p1->edge.curve_2d.x[0].i == p1->xend.i)) ) )
             return(NULL);

  /* If the curve has curvature other than one. This caused skewed arcs
  *  to be send to the bresenhams routine, thus drawing them upright 
  *  instead of skewed.  Bugid# 1044086
  */
	  if ( p1->edge.curve_2d.w[0].i != (FRSQRT2>>1))
	     return(NULL) ; 
 
	  /* Find bounds */
	  if (xmin > p1->edge.curve_2d.x[0].i) xmin=p1->edge.curve_2d.x[0].i;
	  if (xmax < p1->edge.curve_2d.x[0].i) xmax=p1->edge.curve_2d.x[0].i;
	  if (ymin > p1->edge.curve_2d.y[0].i) ymin=p1->edge.curve_2d.y[0].i;
	  if (ymax < p1->edge.curve_2d.y[0].i) ymax=p1->edge.curve_2d.y[0].i;

	  p1 = p1->nxt;
        }
 
	/* Create the ellipse */
	dx = roundfr(xmax - xmin); 
	dy = roundfr(ymax - ymin);
	xmin = roundfr(xmin); 
	ymin = roundfr(ymin); 

/*
*This returns Null to the calling routine and hence avoids going through 
*the bresenhams routine when the diameter of the requested circle is above 
*certain value. 
*/
	if (dx >= MAXINX || dy >= MAXINY)
	    return(NULL) ;
	 if (dy < 0)
	     return(ERR);
	if ((dx == 0) || (dy == 0)) 
	  {
	   Clear_Et(FB_et);			/* trivial reject */
	   if (!raster) return(Temp_Shape(SHAPE_FIXSIZE, 0));
	   else return (((SHAPE)1));
	  }

	/* Allocate shape data region */
	if (!(shape = Temp_Shape(SHAPE_FIXSIZE, sizeof(ENTRY) * 7 * (dy + 2))))
	   return((SHAPE)ERR);

	Ellipse_Shape(shape, xmin, ymin, dx, dy);

	if ((raster)&&(shape)) {		/* if filling an ellipse */
	  RenderShape(raster, FB_attrs, Intersect_Shape(shape,
		      &(raster->ras_clip_shape), sh_shape_temp1));
	  Destroy_Shape(shape);
	  Clear_Et(FB_et);
	  return((SHAPE)1);
	} else {
	  Clear_Et(FB_et);
	  return (shape);
	}
}

/****
 *
 * Fellipse_Shape(shape, xo, yo, dx, dy)
 *
 * Create a shape description for a filled ellipse of specified
 * origin and major and minor axis.
 *
 * returns:
 *   SHAPE object or NULL
 *
 ****/
SHAPE
sh_fellipse_shape(shape, xo, yo, dx, dy)
/*    --needs--                  */
FAST    SHAPE   shape;		/* shape to load with ellipse description */
        int     xo, yo;         /* upper left corner of box */
        int     dx, dy;         /* dimensions */
{
	ELENTRY *elfwd, *elbak, *eltop;
	register Sgn32	x, y, err, R, D, dR, dD;
	Sgn32	a, b, odd_dx;
	Sgn32	S, T, P;
	Sgn32	last_x;
	Sgn32	tmp;
	Unsgn32 newsize, oldsize;

	/* Trivial reject */
	if ((dx == 0) || (dy == 0)) 
	   return(Size_Shape(shape, 0)); /* OOM OK - Returns NULL fr Size... */

	/* Allocate shape data region */
	newsize = sizeof(ENTRY) * 5 * (dy + 2);
	oldsize =  ShapeHasData(shape) ?  Get_Obj(shape->sh_data.obj, OBJ_SIZE) : 0;
	if (oldsize < newsize) {
	  if ( !Size_Shape(shape, newsize) ) {
	     Destroy_Shape(shape);
	     return((SHAPE)NULL);	/* OOM OK */
	  }
	}

	/* Initialize shape */
	shape->SHAPE_XMIN = xo;			/* X min */
	y = shape->SHAPE_YMIN = yo;		/* Y min */
	shape->SHAPE_XMAX = xo + dx + 1;	/* X max */
	shape->SHAPE_YMAX = yo + dy;		/* Y max */
	eltop = elfwd = (ELENTRY *)Get_Shape(shape, shape_data);

	/* Compute ellipse loop parameters */
	err = 0;
	odd_dx = dx % 2;
	a = dx >> 1; b = dy >> 1;
	R = b * b;
	dR = R << 1 ;	/* 2*R */
	D = a * a;
	dD = D << 1;
	D *= 1 - 2 * b;

	/* Walk first quadrant - and reflect to create second quadrant */
	xo += a;  /* move from left to the center */
	elfwd->el_ymin = yo;
	elfwd->el_ymax = yo + 1;
	elfwd->el_xmin = xo;
	elfwd->el_xmax = xo + 1;
	elfwd->el_xend = X_EOL;

	/* Walk first quadrant */
        x = 0;
        y = -b;
        for (;;) {
          if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
             err = S; R += dR; x++;
          } else {
	     if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
	       err = T; D += dD; R += dR; x++;
             } else {
                err = P; D += dD; 
	     }
	     if (++y >= 0) break;
	     if ((++yo) > SH_YMAX) goto exit;
	     (++elfwd)->el_ymin = yo;
	     elfwd->el_ymax = yo + 1;
	     elfwd->el_xend = X_EOL;
          }
	  elfwd->el_xmin = xo - x;
	  if (elfwd->el_xmin < SH_XMIN) 
		elfwd->el_xmin = SH_XMIN;   /* clipping to left */
	  elfwd->el_xmax= xo + x + odd_dx;
	  if (elfwd->el_xmax > SH_XMAX) 
		elfwd->el_xmax = SH_XMAX;   /* clipping to right */
        }

/***
 * To do the bottom half of the ellipse we work backwards from
 * elfwd to eltop copying each element and relocating the y values
 * Note that if dy is odd, then the middle scanline is not duplicated.
 ***/

	elfwd->el_ymax += (dy & 0x1);
	yo = elfwd->el_ymax;
	elbak = elfwd;
	while (elbak >= eltop)
	 {
	  if (yo >= SH_YMAX) goto exit;
	  /* ellipse code only produce single scan rectangles */
	  (++elfwd)->el_ymin = yo;
	  elfwd->el_ymax = ++ yo; 
	  elfwd->el_xmin = elbak->el_xmin;
	  elfwd->el_xmax = (elbak--)->el_xmax;
	  elfwd->el_xend = X_EOL;
	 }

exit:
	++elfwd;				/* Finish shape */
	*((ENTRY *) elfwd) = Y_EOL;
	Close_Shape(shape, (ENTRY *) elfwd + 1);

#ifdef DEBUG
	if (sh_ellipse_dbg > 1) sh_verify_shape(shape);
#endif

	return(shape);
}

/****
 *
 * Ellipse_Shape(shape, xo, yo, dx, dy)
 *
 * Create a shape description for an ellipse outline of specified
 * origin and major and minor axis.
 *
 * returns:
 *   SHAPE object or NULL
 *
 ****/
SHAPE
sh_ellipse_shape(shape, xo, yo, dx, dy)
/*    --needs--                  */
FAST    SHAPE   shape;		/* shape to load with ellipse description */
        int     xo, yo;         /* upper left corner of box */
        int     dx, dy;         /* dimensions */
{
	UELENTRY elfwd, elbak, eltop;
	Sgn32	x,y;
	Sgn32	a, b, odd_dx;
	Sgn32	err, R, D, dR, dD;
	Sgn32	S, T, P;
	Sgn32	last_x;
	Sgn32	lft_clip = SH_YMIN,
		rht_clip = SH_YMAX;
	Sgn32 	top_clip = SH_YMIN,
		btm_clip = SH_YMAX;
	Sgn32	tmp;
	Unsgn32 newsize, oldsize;

	/* Trivial reject */
	if ((dx == 0) || (dy == 0)) 
	   return(Size_Shape(shape, 0)); /* OOM OK - Returns NULL fr Size... */

	/* Allocate shape data region */
	newsize = sizeof(ENTRY) * 7 * (dy + 2);
	oldsize =  ShapeHasData(shape) ?  Get_Obj(shape->sh_data.obj, OBJ_SIZE) : 0;
	if (oldsize < newsize) {
	  if ( !Size_Shape(shape, newsize) ) {
	   Destroy_Shape(shape);
	   return((SHAPE)ERR);	/* OOM OK */
	  }
	}

	if ((xo + dx > 32767) || (yo + dy > 32767)) {
	   Destroy_Shape(shape);
	   return((SHAPE)NULL);	/* OOM OK */
		
	}
	/* Initialize shape */
	shape->SHAPE_XMIN = xo;			/* X min */
	y = shape->SHAPE_YMIN = yo;		/* Y min */
		
	shape->SHAPE_XMAX = (xo+dx) + 1;	/* X max */
	shape->SHAPE_YMAX = (yo+dy);		/* Y max */
	shape->shape_flags = SHAPE_SPECIAL;	/* one x range per scanline */
	eltop.s = elfwd.s = (ELENTRY *)Get_Shape(shape, shape_data);

	/* Compute ellipse loop parameters */
	err = 0;
	odd_dx = dx % 2;
	a = dx >> 1; b = dy >> 1;
	R = b * b;
	dR = R << 1;
	D = a * a;
	dD = D << 1;
	D *= (1 - 2 * b);

	/* Build shape description for first span */
	xo += a; /* move from left to the center */
	elfwd.s->el_ymin = yo;
	elfwd.s->el_ymax = yo + 1;
	elfwd.s->el_xmin = xo;
	elfwd.s->el_xmax = xo + 1;
	elfwd.s->el_xend = X_EOL;
	/* REMIND: PATCH ALERT */
	elfwd.d->el_xend = 0;	/* Make sure this isn't X_EOL ... it may be */
				/* looked at later ... */

	last_x = 0;

	/* Walk first quadrant - and reflect to create second quadrant */
        x = 0;
        y = -b;
        for (;;) {
          if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
             err = S; R += dR; x++;	      
	  } else {
	     if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
	       err = T; D += dD; R += dR; x++;
             } else {
                err = P; D += dD; 
	     }
	     if ((elfwd.s->el_xend != X_EOL) &&
		 (elfwd.d->el_x1min == elfwd.d->el_x1max))
	       {
		/* Compensate for elbow removal if one pixel wide span */
		elfwd.d->el_x1max += 1;
		elfwd.d->el_x2min -= 1;
	       }
	     if (++y >= 0) break;
	     if ((++yo) > btm_clip) 
	       {
		if (last_x) elfwd.d++;
		else ++elfwd.s;				
		goto exit;
	       }
	     if ((last_x)&&(x))
	       {
	     	(++elfwd.d)->el_ymin = yo;
	     	elfwd.d->el_ymax = yo + 1;
		elfwd.d->el_x1max = (elfwd.d-1)->el_x1min;
		elfwd.d->el_x2min = (elfwd.d-1)->el_x2max;
		elfwd.d->el_xend = X_EOL;
	       }
	     else if ((!last_x)&&(x))
	       {
	        (++elfwd.s)->el_ymin = yo;
	        elfwd.d->el_ymax = yo + 1;
		elfwd.d->el_x1max = (elfwd.s-1)->el_xmin;
		elfwd.d->el_x2min = (elfwd.s-1)->el_xmax;
		elfwd.d->el_xend = X_EOL;
	       }
	     else
	       {
	        (++elfwd.s)->el_ymin = yo;
	        elfwd.s->el_ymax = yo + 1;
		elfwd.s->el_xmax = (elfwd.s-1)->el_xmin;
		elfwd.s->el_xmin = (elfwd.s-1)->el_xmax;
		elfwd.s->el_xend = X_EOL;
		/* REMIND: PATCH ALERT */
		elfwd.d->el_xend = 0;
	       }
	     last_x = x;
          }
	  if (last_x) 
	   {
	    elfwd.d->el_x1min = xo - x;
	    if (elfwd.d->el_x1min < lft_clip) 
		elfwd.d->el_x1min = lft_clip;
	    elfwd.d->el_x2max = xo + x + odd_dx;
	    if (elfwd.d->el_x2max > rht_clip)
		elfwd.d->el_x2max = rht_clip;
	   }
	  else
	   {
	    elfwd.s->el_xmin = xo - x;
	    if (elfwd.s->el_xmin < lft_clip)
		elfwd.s->el_xmin = lft_clip;
	    elfwd.s->el_xmax = xo + x + odd_dx;
	    if (elfwd.s->el_xmax  > rht_clip) 
		elfwd.s->el_xmax  = rht_clip;
	   }
        }

/***
 * To do the bottom half of the ellipse we work backwards from
 * elfwd to eltop copying each element and relocating the y values
 * if dy is odd, then the middle scanline is inserted but not duplicated.
 ***/
	elfwd.s->el_ymax += (dy & 0x1);
	yo = elfwd.s->el_ymax;
	elbak.d = elfwd.d;
	if (elfwd.d->el_xend == X_EOL) ++elfwd.d;
	else ++elfwd.s;
	while (elbak.s >= eltop.s)
	 {
	  if (yo >= btm_clip) goto exit;
	  elfwd.s->el_ymin = yo;
	  elfwd.s->el_ymax = ++yo;
	  if (elbak.d->el_xend == X_EOL)
	    {
	     elfwd.d->el_x1min = elbak.d->el_x1min;
	     elfwd.d->el_x1max = elbak.d->el_x1max;
	     elfwd.d->el_x2min = elbak.d->el_x2min;
	     elfwd.d->el_x2max = elbak.d->el_x2max;
	     (elfwd.d++)->el_xend = X_EOL;
	    }
	  else
	    {
	     elfwd.s->el_xmin = elbak.s->el_xmin;
	     elfwd.s->el_xmax = elbak.s->el_xmax;
	     (elfwd.s++)->el_xend = X_EOL;
	    }
	    if ( *(((ENTRY *)elbak.d) - 8) == X_EOL) --elbak.d;
	    else --elbak.s;
	 }

exit:
	*((ENTRY *) elfwd.s) = Y_EOL;	/* Finish shape */
	Close_Shape(shape, (ENTRY *) elfwd.s + 1);

#ifdef DEBUG
	if (sh_ellipse_dbg > 1) sh_verify_shape(shape);
#endif

	return (shape);
}
#endif	/* NEWSHAPE */
