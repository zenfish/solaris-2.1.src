#ident "@(#)flellipse.c	1.2 91/07/07 LIBSHAPES_DI SMI"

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


#ifdef	NEWSHAPE
/****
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
#include <math.h>
#include "di/shapes.h"
#include "sh_class.h"
#include "sh_RAS.h"
#include "di/fb_render.h"


/* 
*These two defines exists to fix bugid#1044475. Circles with diameter above
*some threshold would be drawn distorted because the Bresenham's algorithm 
*blew up. 
*/

#define BIG_ELLIPSE  900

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

#define	SQRT2_2	0.7071075439453125 

static int
check_ellipse(et, xo, yo, dx, dy)
/*    --needs--			 */
    POLY_EDGE  *et;
    Sgn32	*dx, *dy, *xo, *yo;		/* height and width */

{
/*    --uses--			 */
FAST	POLY_EDGE  *p1;
	float	xmin = SH_XMAX,	/* total area bounding box */
		ymin = SH_YMAX,
		xmax = SH_XMIN,
		ymax = SH_YMIN;
	Sgn32	a;

       /* Initialize the edge values */
        p1 = et[0].nxt;
 
        /* verify have circle, find bounds */
	for (a = 0; a < 4; a++) {
          if (!p1) return(NULL);
          if (p1->edge_type != CONIC_EDGE_TYPE) return(NULL);
	  /* Control point must form right angle */
          if (!(((p1->xstart.f == p1->edge.curve_2d.x[0].f) &&
                 (p1->edge.curve_2d.y[0].f == p1->yend.f)) ||
                ((p1->ystart.f == p1->edge.curve_2d.y[0].f) &&
                 (p1->edge.curve_2d.x[0].f == p1->xend.f)) ) )
             return(NULL);
 
  /* If the curve has curvature other than one. This caused skewed arcs
  *  to be send to the bresenhams routine, thus drawing them upright 
  *  instead of skewed. bugid# 1048120 
  */
	  if ( p1->edge.curve_2d.w[0].f != SQRT2_2)
	     return(NULL) ; 
 
	  /* Find bounds */
	  if (xmin > p1->edge.curve_2d.x[0].f) xmin= p1->edge.curve_2d.x[0].f;
	  if (xmax < p1->edge.curve_2d.x[0].f) xmax= p1->edge.curve_2d.x[0].f;
	  if (ymin > p1->edge.curve_2d.y[0].f) ymin= p1->edge.curve_2d.y[0].f;
	  if (ymax < p1->edge.curve_2d.y[0].f) ymax= p1->edge.curve_2d.y[0].f;
	  p1 = p1->nxt;
        }

	/* Create the ellipse */
	*dx = irint(xmax - xmin); 
	*dy = irint(ymax - ymin);
	*xo = irint(xmin); 
	*yo = irint(ymin); 
    return(1);
}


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
	Sgn32	xo, yo, dx, dy;		/* height and width */
	SHAPE	shape;

	if (!check_ellipse(et, &xo, &yo, &dx, &dy))
	   return((SHAPE)NULL);
	if ((dx == 0) || (dy == 0)) 
	  {
	   Clear_Et(FB_et);			/* trivial reject */
	   if (!raster) return(Temp_Shape(SHAPE_FIXSIZE, 0));
	   else return (((SHAPE)1));
	  }

	/* Allocate shape data region */
	if (!(shape = Temp_Shape(SHAPE_FIXSIZE, sizeof(ENTRY) * 5 * (dy + 2))))
	   return((SHAPE)NULL);

	/* Create Shape description */
	Fellipse_Shape(shape, xo, yo, dx, dy);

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
	Sgn32	xo, yo, dx, dy;		/* height and width */
	SHAPE	shape;


	if (!check_ellipse(et, &xo, &yo, &dx, &dy))
	   return((SHAPE)NULL);
	if ((dx == 0) || (dy == 0)) 
	  {
	   Clear_Et(FB_et);			/* trivial reject */
	   if (!raster) return(Temp_Shape(SHAPE_FIXSIZE, 0));
	   else return (((SHAPE)1));
	  }

	/* Allocate shape data region */
	if (!(shape = Temp_Shape(SHAPE_FIXSIZE, sizeof(ENTRY) *7 *(dy + 2))))
	   return((SHAPE)NULL);

	Ellipse_Shape(shape, xo, yo, dx, dy);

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

static ELENTRY *
bresenham_ellipse_tracing(shape, xo, yo, dx, dy)
/*    --needs--                  */
FAST    SHAPE   shape;		/* shape to load with ellipse description */
        int     xo, yo;         /* upper left corner of box */
        int     dx, dy;         /* dimensions */
{
	ELENTRY *elfwd;
	register Sgn32	x, y;
	Sgn32	a, b, odd_dx;

	/* Initialize shape */
	shape->SHAPE_XMIN = xo;			/* X min */
	y = shape->SHAPE_YMIN = yo;		/* Y min */
	shape->SHAPE_XMAX = xo + dx + 1;	/* X max */
	shape->SHAPE_YMAX = yo + dy;		/* Y max */
	elfwd = (ELENTRY *)Get_Shape(shape, shape_data);

	/* Compute ellipse loop parameters */
	odd_dx = dx % 2;
	a = dx >> 1; b = dy >> 1;

	/* Walk first quadrant - and reflect to create second quadrant */
	xo += a;  /* move from left to the center */
	elfwd->el_ymin = yo;
	elfwd->el_ymax = yo + 1;
	elfwd->el_xmin = xo;
	elfwd->el_xmax = xo + 1;
	elfwd->el_xend = X_EOL;

	x = 0;
	y = -b;
	if (dx<BIG_ELLIPSE && dy<BIG_ELLIPSE && xo>SH_XMIN  & yo>SH_YMIN)
	{ /* small and no clipping */
	    register Sgn32	err, R, D, dR, dD, S, T, P;

	    err = 0;
	    R = b * b;
	    dR = R << 1;	/* 2*R */
	    D = a * a;
	    dD = D <<1;
	    D *= 1 - 2 * b;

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
		     (++elfwd)->el_ymin = ++yo;
		     elfwd->el_ymax = yo + 1;
		     elfwd->el_xend = X_EOL;
	          }
		  elfwd->el_xmin = xo - x;
		  elfwd->el_xmax= xo + x + odd_dx;
	    }
	} else {
	    register double	err, R, D, dR, dD, S, T, P;
	    err = 0;
	    R = b * b;
	    dR = 2 * R;
	    D = a * a;
	    dD = 2 * D;
	    D *= 1 - 2 * b;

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
	}
    exit:
	return(elfwd);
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

	eltop = (ELENTRY *)Get_Shape(shape, shape_data);
	elfwd = bresenham_ellipse_tracing(shape, xo, yo, dx, dy);

/***
 * To do the bottom half of the ellipse we work backwards from
 * elfwd to eltop copying each element and relocating the y values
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
FAST    SHAPE   shape;		/* shape to load with ellipse outline description */
        int     xo, yo;         /* upper left corner of box */
        int     dx, dy;         /* dimensions */
{
FAST    SHAPE   temp_shape;	/* shape to load with fill ellipse */
	UELENTRY elfwd, elbak, eltop;
	ELENTRY *top, *bot;
	Unsgn32 newsize, oldsize, double_span=0;
	Sgn32 x1, x2, x3;

	/* Trivial reject */
	if ((dx == 0) || (dy == 0)) 
	   return(Size_Shape(shape, 0)); /* OOM OK - Returns NULL fr Size... */

	/* Allocate shape data region */
	newsize = sizeof(ENTRY) * 7 * (dy + 2);
	oldsize =  ShapeHasData(shape) ?  Get_Obj(shape->sh_data.obj, OBJ_SIZE) : 0;
	if (oldsize < newsize) {
	  if ( !Size_Shape(shape, newsize) ) {
	   Destroy_Shape(shape);
	   return((SHAPE)NULL);	/* OOM OK */
	  }
	}

	/* Allocate shape data region */
	if (!(temp_shape = Temp_Shape(SHAPE_FIXSIZE, sizeof(ENTRY) * 5 * (dy + 2)))) {
	   Destroy_Shape(shape);
	   return((SHAPE)NULL);	    
	}

	elfwd.s = eltop.s = (ELENTRY *)Get_Shape(shape, shape_data);
	top = (ELENTRY *)Get_Shape(temp_shape, shape_data);
	bot = bresenham_ellipse_tracing(temp_shape, xo, yo, dx, dy);

	elfwd.s->el_ymin = top->el_ymin;
	elfwd.s->el_ymax = top->el_ymax;
	elfwd.s->el_xmin = x1 = top->el_xmin;
	elfwd.s->el_xmax = x2 = (top++)->el_xmax;
	(elfwd.s++)->el_xend = X_EOL;	    
	x3 = x2-x1;
	while (top <= bot){
	    elfwd.d->el_ymin = top->el_ymin;
	    elfwd.d->el_ymax = top->el_ymax;
	    if ( top->el_xmax > x2) {
		elfwd.d->el_x1max = x1;
		elfwd.d->el_x2min = x2;
	    } else {
		elfwd.d->el_x1max = top->el_xmin +1;
		elfwd.d->el_x2min = top->el_xmax -1;
	        if (x3 > 1) { /* remove elbow pixel */
		    ++ (elfwd.d-1)->el_x1min;
		    -- (elfwd.d-1)->el_x2max;
		}
	    }
	    elfwd.d->el_x1min = x1 = top->el_xmin;
	    elfwd.d->el_x2max = x2 = top->el_xmax;
	    x3 = elfwd.d->el_x2max - elfwd.d->el_x2min;
	    (elfwd.d++)->el_xend = X_EOL;
	    ++top;
	    ++double_span;
	}

/***
 * To do the bottom half of the ellipse we work backwards from
 * elfwd to eltop copying each element and relocating the y values
 * if dy is odd, then the middle scanline is inserted but not duplicated.
 ***/
	if (double_span){ 
	    elbak.d = elfwd.d-1;
	    elbak.d->el_ymax += (dy & 0x1);	    
	    yo = elbak.d->el_ymax;
	} else {  /* only one scan line so far */
	    elbak.s = elfwd.s-1;
	    elbak.s->el_ymax += (dy & 0x1);	    
	    yo = elbak.s->el_ymax;
	}
	while(double_span-- >0)
	 {
	    if (yo >= SH_YMAX) goto exit;
	    elfwd.d->el_ymin = yo;
	    elfwd.d->el_ymax = ++yo;
	    elfwd.d->el_x1min = elbak.d->el_x1min;
	    elfwd.d->el_x1max = elbak.d->el_x1max;
	    elfwd.d->el_x2min = elbak.d->el_x2min;
	    elfwd.d->el_x2max = elbak.d->el_x2max;
	    (elfwd.d++)->el_xend = X_EOL;
	    /* Remind : the last scanline has only one span */
	    if (double_span > 0) --elbak.d;
	    else --elbak.s;
	 }
	 if (yo >= SH_YMAX) goto exit;
	 elfwd.s->el_ymin = yo;
	 elfwd.s->el_ymax = ++yo;
	 elfwd.s->el_xmin = elbak.s->el_xmin;
	 elfwd.s->el_xmax = elbak.s->el_xmax;
	 (elfwd.s++)->el_xend = X_EOL;

exit:
	*((ENTRY *) elfwd.s) = Y_EOL;	/* Finish shape */
	Close_Shape(shape, (ENTRY *) elfwd.s + 1);

#ifdef DEBUG
	if (sh_ellipse_dbg > 1) sh_verify_shape(shape);
#endif

	Destroy_Shape(temp_shape);
	return (shape);
}
#endif	/* NEWSHAPE */
