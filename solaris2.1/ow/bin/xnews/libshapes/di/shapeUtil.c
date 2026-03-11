#ident "@(#)shapeUtil.c	23.18 92/01/27 LIBSHAPES_DI SMI"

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
 *	 @@@   @   @   @@@   @@@@   @@@@@ @   @ @@@@@  @@@  @
 *	@      @   @  @   @  @   @  @     @   @   @     @   @
 *	 @@@   @@@@@  @@@@@  @@@@   @@@@  @   @   @     @   @
 *	    @  @   @  @   @  @      @     @   @   @     @   @
 *	 @@@   @   @  @   @  @      @@@@@ @@@@@   @    @@@  @@@@@
 *
 *	SHAPE Object Operators Utilities
 *
 ****/
#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "di/pt_uns.h"
#include "di/path.h"
 
#define max(a,b) ((a) > (b) ? (a) : (b))
#define min(a,b) ((a) < (b) ? (a) : (b))

#ifdef NEWSHAPE
#undef fractf
#define fractf(x) (x)
#endif

/*
 * STATICS
 */
extern	int	sh_shape_dbg;		/* debug flag */

/****
 *
 * Create_Shape(type, root)
 * Temp_Shape(type, root)
 * Create a shape of the given byte size with no references.
 * These are macro calls to Create_Obj/Temp_Obj.
 *
 * Init_Obj(shape, type, root)
 * Initialize a SHAPE. Init_Obj always calls the generic SHAPE
 * initialization routine in this module - init_shape.
 * type can be:

 *  SHAPE_GENERIC	root will either be NULL or a path that describe
 *			the shape.  If NULL, empty shape will be created.
 *  SHAPE_FIXSIZE	root specifies the size of the shape to be created.
 *
 * returns:
 *   SHAPE object or NULL
 *
 * notes:
 *   This routine is only global because the dispatch vector
 *   is in shape.c. It should not be called directly from anywhere.
 *
 ****/
SHAPE
sh_init_shape(shape, type, env)
/*    --uses--			 */
FAST	SHAPE	shape;		/* shape object */
	int	type;
	OBJID	env;
{
FAST	int n;

#ifdef	DEBUG
	if (sh_shape_dbg) eprintf("Init_Shape(%d,0X%X) = 0X%X",type,env,shape);
#endif
	shape->shape_flags = 0;
	shape->shape_xeol = X_EOL;
	if ( (type == SHAPE_GENERIC) && (env))
	  {
	   shape = Path_Shape(shape, env, CTX_FILL_NONZERO);
#ifdef  DEBUG
        if (sh_shape_dbg) eprintf("\n");
#endif
	   return shape;
	  }
	n = (int) env;
	if (n <= SHAPE_RECT_SIZE)	/* rectangle or empty */
	  {
	   if (n <= 0)			/* empty */
	     {
	      shape->SHAPE_SIZE = 0;
	      shape->SHAPE_YMIN = Y_EOL;
	     }
	   else				/* rectangular */
	     {
	      shape->SHAPE_SIZE = SHAPE_RECT_SIZE;
	     }
	   shape->shape_yeol = Y_EOL;
#ifdef	DEBUG
	if (sh_shape_dbg) eprintf("\n");
#endif
	  }
	else				/* make a data area */
	  {
	   FAST OBJID data;

	   if (!(data = New_Obj(CLASS_SHAPE_DATA, n)))
	     {
	      Destroy_Obj(shape);	/* destroy the shape */
	      return (NULL);		/* indicate error */
	     }	/* OOM OK */
	   shape->sh_data.obj = data;	/* point to data area */
	   Use_Obj(data);		/* reference count it */
	   shape->SHAPE_SIZE = SHAPE_NO_SIZE;
#ifdef	DEBUG
	if (sh_shape_dbg) eprintf(", 0X%X\n", data);
#endif
	  }
	return (shape);
}

/****
 *
 * Destroy_Shape(shape)
 * Destroy the resources allocated to the given shape
 *
 * notes:
 *   This routine is only global because the dispatch vector
 *   is in shape.c. It should not be called directly from anywhere.
 *
 ****/
void
sh_destroy_shape(shape)
/*    --needs--			 */
FAST	SHAPE	shape;
{
	if (ShapeHasData(shape))
	  {
	   Destroy_Obj(shape->sh_data.obj);
/*
 * We set shape size to empty because the shape that need to be
 * killed may have OBJ_NOKILLHDR set.
 */
	   shape->SHAPE_SIZE = 0;
	  }
}
	

/****
 *
 * Size_Shape(n)
 * Resize the given SHAPE object to be N bytes.
 * Cases are:
 *   1. shape is rectangular and N >= SHAPE_RECT_SIZE
 *	Give the shape a data area of the appropriate size and
 *	mark it non-rectangular
 *   2. shape is non-rectangular and N <= SHAPE_RECT_SIZE
 *	Remove the shape data area and mark it rectangular or empty
 *   3. shape is non-rectangular and N > SHAPE_RECT_SIZE
 *	Resize existing data area
 *   4. Otherwise, mark as empty if N == 0
 *
 * returns:
 *   SHAPE object (re-sized)
 *   NULL on error
 *
 * notes:
 *   This routine is only global because the dispatch vector
 *   is in shape.c. It should not be called directly from anywhere.
 *
 ****/
SHAPE
sh_size_shape(shape, n)
/*    --needs--			 */
FAST	SHAPE	shape;
FAST	Unsgn32	n;
{
/*    --uses--			 */
FAST	ENTRY	*data;

#ifdef	DEBUG
    if (sh_shape_dbg)
	eprintf("Size_Shape(0x%x) from %d to %d\n",
	    shape, shape->SHAPE_SIZE, n);

    if (shape->SHAPE_SIZE != 0
	&& shape->SHAPE_SIZE != SHAPE_RECT_SIZE
	&& shape->SHAPE_SIZE != SHAPE_NO_SIZE) {
	eprintf(stderr, "Bogus Shape Size... (%d)\n", shape->SHAPE_SIZE);
    }
#endif
	if (!ShapeHasData(shape))
	  {
/*
 * Shape is empty/rectangular and SHAPE_RECT_SIZE
 * Give it a data area of the appropriate size
 */
	   if (n > SHAPE_RECT_SIZE)		/* making it bigger? */
	     {
	      if (!(data = (ENTRY *) New_Obj(CLASS_SHAPE_DATA, n)))
		   return (NULL);	/* OOM OK */
	      shape->sh_data.obj = (OBJID) data; /* give it a data area */
	      Use_Obj(data);			/* reference it */
	      if (shape->SHAPE_SIZE == SHAPE_RECT_SIZE)
		{
	         *data++ = shape->SHAPE_YMIN;
	         *data++ = shape->SHAPE_YMAX;
	         *data++ = shape->SHAPE_XMIN;
	         *data++ = shape->SHAPE_XMAX;
	         *(data+1) = Y_EOL;	/* Skip the xeol field */
		}
	      shape->SHAPE_SIZE = SHAPE_NO_SIZE;
	      return (shape);
	     }
/*
 * Shape is empty/rectangular and N <= SHAPE_RECT_SIZE
 * Mark it as empty / rectangular
 */
	    if (n == 0)
		shape->SHAPE_YMIN = Y_EOL;
	    else
		shape->shape_yeol = Y_EOL;
	    shape->SHAPE_SIZE = n;
	    return (shape);
	  }
/*
 * Shape is non-rectangular and N > SHAPE_RECT_SIZE
 * Resize its data area, breaking the link first if it has more than
 * one reference count.
 */
	if (n > SHAPE_RECT_SIZE) {	/* resize to another complex shape */
	    if (OneRef_Obj(shape->sh_data.obj)) {
		if (!(data = Size_Obj(shape->sh_data.obj, n)))
		    return (NULL);
	    } else {	      
		Destroy_Obj(shape->sh_data.obj);
		if (!(data = New_Obj(CLASS_SHAPE_DATA, n)))
		    return (NULL);	/* OOM OK */
		Use_Obj(data);
		xnewscopy((char *) data, (char *) shape->sh_data.obj,
			min(n, Get_Obj(shape->sh_data.obj, OBJ_SIZE)));
	       }
	   shape->sh_data.obj = data;		/* use new data area */
	   return (shape);
	}
/*
 * Shape is non-rectangular and N <= SHAPE_RECT_SIZE
 * Remove data area
 * Mark it as empty / rectangular
 */
	if (n == 0)
	   shape->SHAPE_YMIN = Y_EOL;
	else
	  {
	   data = Get_Shape(shape, shape_start);
	   shape->SHAPE_YMIN = *data++;	/* copy rect data */
	   shape->SHAPE_YMAX = *data++;
	   shape->SHAPE_XMIN = *data++;
	   shape->SHAPE_XMAX = *data;
	  }
	Destroy_Obj(shape->sh_data.obj);	/* remove data area */
	shape->shape_yeol = Y_EOL;
	shape->SHAPE_SIZE = n;		/* mark as rect/empty */
	return (shape);
}


/****
 *
 * partitionsort_shape(shapeList, shapeNum)
 * Sort the list of SHAPE objects by their bounding boxes, YMIN,XMIN.
 *
 ****/
static void
partitionsort_shape(shapeList, shapeNum)
/*    --needs--			 */
	SHAPE	*shapeList;
	int	shapeNum;
{
	int	i, j;
	int	curYmin, curXmin;
	SHAPE	shapeTmp;
	SHAPE	*shapeCur;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   printf("partitionsort_shape(shapeNum=%d)\n", shapeNum);
#endif
	do
	  {
	   if (shapeNum == 2)			/* look for trivial case */
	     {
	      if(((*shapeList)->SHAPE_YMIN >  (*(shapeList+1))->SHAPE_YMIN) ||
	         ((*shapeList)->SHAPE_YMIN == (*(shapeList+1))->SHAPE_YMIN  &&
	          (*shapeList)->SHAPE_XMIN >  (*(shapeList+1))->SHAPE_XMIN))
		{
		 shapeTmp = (*shapeList);
		 (*shapeList) = *(shapeList+1);
		 *(shapeList+1) = shapeTmp;
		}
	      return;
	     }
	   i = 0;
	   j = shapeNum;
	   shapeTmp = (*shapeList);		/* log(shapeNum) worst case */
	   (*shapeList) = *(shapeList + (shapeNum/2));
	   *(shapeList + (shapeNum/2)) = shapeTmp;
	   curYmin = (*shapeList)->SHAPE_YMIN;
	   curXmin = (*shapeList)->SHAPE_XMIN;
	   FOREVER
	     {
	      shapeCur = shapeList + j;		/* tail partition */
	      do
		 --shapeCur, --j;
	      while ((curYmin <  (*shapeCur)->SHAPE_YMIN) ||
		     (curYmin == (*shapeCur)->SHAPE_YMIN  &&
		      curXmin <  (*shapeCur)->SHAPE_XMIN));
	      shapeCur = shapeList + i;		/* head partition */
	      do
		 ++shapeCur, ++i;
	      while ((i < shapeNum) &&
	            ((curYmin >  (*shapeCur)->SHAPE_YMIN) ||
		     (curYmin == (*shapeCur)->SHAPE_YMIN  &&
		      curXmin >  (*shapeCur)->SHAPE_XMIN)));
	      if (i >= j)			/* until partitions cross */
	         break;
	      shapeTmp = *(shapeList+i);	/* swap */
	      *(shapeList+i) = *(shapeList+j);
	      *(shapeList+j) = shapeTmp;
	     }
	   shapeTmp = (*shapeList);
	   (*shapeList) = *(shapeList+j);
	   *(shapeList+j) = shapeTmp;
	   if (shapeNum > j+2)			/* partition > 2 */
	     partitionsort_shape(shapeList+j+1,shapeNum-j-1);
	   shapeNum = j;
	  } while (shapeNum > 1);		/* until tail is empty */
}

/****
 *
 * UnionN_Shape(shapeList, shapeNum, shapeOut)
 * Computes the SHAPE resulting when all the SHAPEs defined in shapeList
 * are combined.  The shapeList MUST NOT contain any empty SHAPE objects.
 * shapeNum is the number of SHAPE objects contained in the shapeList.
 * ShapeOut must be an existing SHAPE object.  ShapeList is modified
 * by the UnionN_Shape operator and should not be used after UnionN_Shape
 * returns.
 *
 * returns:
 *   1	    - if any SHAPE objects overlap
 *   0	    - if no SHAPE object overlap
 *   -1	    - error
 * shapeOut - union of all SHAPE objects in shapeList
 *
 ****/
int
sh_UnionN_Shape(shapeList, shapeNum, shapeOut)
/*    --needs--			 */
	SHAPE	*shapeList;
	int	shapeNum;
	SHAPE	shapeOut;
{
/*    --calls--			 */
extern	void	sh_enclose();	/* UPD bounding box of SHAPE object */

/*    --uses--			 */
	SHAPE	shapeCur;	/* UPD current SHAPE from shapeList */
FAST	ENTRY	*out;
FAST	ENTRY	bandYmin, bandYmax;
FAST	ENTRY	bandXmin, bandXmax;
FAST	ENTRY	curYmin, curYmax;
FAST	ENTRY	curXmin, curXmax;
FAST	int	n;
	int	hardNum = 0;
	int	overlap = 0;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("UnionN_Shape(0X%X, %d, 0X%X)\n",
				shapeOut, shapeNum, shapeList);
	if (sh_shape_dbg > 1)
	   for (n = 0; n < shapeNum; n++)
		sh_verify_shape(shapeList[n]);
	if (sh_shape_dbg > 2)
	   print_shape_list(shapeList, shapeNum);
#endif
	if (shapeNum <=	0)			/* error case */
	  return -1;
	if (shapeNum == 1)			/* no union case */
	  {
	   if (!Copy_Shape(*shapeList, shapeOut, 0, 0))
	      return (-1);	/* OOM OK */
	   return (0);
	  }
/*
 * Simple partition sort of the bounding boxes in the
 * shapeList, YMIN then XMIN.
 */
	partitionsort_shape(shapeList, shapeNum);
	for (n = 0; n < shapeNum; n++)		/* find first simple SHAPE */
	  {
	   if (Get_Shape(shapeList[n], SHAPE_RECT)) /* SHAPE complex? */
	     break;
	   ++hardNum;
	  }
	if (hardNum == shapeNum)		/* all complex SHAPEs */
	  {
#ifndef	ADD_OOM_CHECKS
	   Copy_Shape(*shapeList, shapeOut, 0, 0); /* initialize shapeOut */
#else
	   if (!Copy_Shape(*shapeList, shapeOut, 0, 0)) /* initialize shapeOut */
	     return(-1);
#endif	ADD_OOM_CHECKS
	   ++shapeList;
	   --hardNum;				/* skip first */
	   goto hard;
	  }
/*
 * size shapeOut to hold maximum possible number of rectangles
 */
	if (!Size_Shape(shapeOut, shapeNum * SHAPE_RECT_SIZE))
	   return (-1);	/* OOM OK */
	out = Get_Shape(shapeOut, shape_data);
	*out++ = bandYmin = Get_Shape(shapeList[n], SHAPE_YMIN);
	*out++ = bandYmax = Get_Shape(shapeList[n], SHAPE_YMAX);
	*out++ = bandXmin = Get_Shape(shapeList[n], SHAPE_XMIN);
	*out++ = bandXmax = Get_Shape(shapeList[n], SHAPE_XMAX);
/*
 * Pass over shapeList looking for simple (correctly banded) SHAPEs
 * to append to the shapeOut.  Any complex cases are handled
 * by the general Union_Shape operator.
 */
	for (n++;  n < shapeNum;  n++)
	  {
	   shapeCur = shapeList[n];
	   if (!Get_Shape(shapeCur, SHAPE_RECT)) /* SHAPE complex? */
	     {
	      shapeList[hardNum] = shapeCur;
	      ++hardNum;
	      continue;
	     }
	   curYmin = Get_Shape(shapeCur, SHAPE_YMIN);
	   curYmax = Get_Shape(shapeCur, SHAPE_YMAX);
	   curXmin = Get_Shape(shapeCur, SHAPE_XMIN);
	   curXmax = Get_Shape(shapeCur, SHAPE_XMAX);

	   if (bandYmin == curYmin &&		/* yband merge */
	       bandYmax == curYmax)
	     {
	      if (bandXmax == curXmin)		/* xband merge */
		{
		 *(out-1) = bandXmax = curXmax;
		}
	      else if (bandXmax > curXmin &&	/* xband overlap append */
		       bandXmax < curXmax)
	        {
		 *(out-1) = bandXmax = curXmax;
		 overlap = 1;
		}
	      else if (bandXmax < curXmin)	/* xband append */
		{
		 *out++ = curXmin;
		 *out++ = bandXmax = curXmax;
		}
	      else if (bandXmax >= curXmax)	/* xband absorb */
		{
		 overlap = 1;
		}
	     }
	   else if (bandYmax <= curYmin)	/* new yband */
	     {
	      *out++ = X_EOL;
	      *out++ = bandYmin = curYmin;
	      *out++ = bandYmax = curYmax;
	      *out++ = bandXmin = curXmin;
	      *out++ = bandXmax = curXmax;
	     }
	   else					/* non trivial merge */
	     {
	      shapeList[hardNum] = shapeCur;
	      ++hardNum;
	     }
	  }
/*
 * Clean up output shape
 */
	*out++ = X_EOL;
	*out++ = Y_EOL;
	sh_enclose(shapeOut);
	Close_Shape(shapeOut, out);
	if (hardNum == 0)
	   goto leave;
/*
 * Make a pass over all SHAPE objects on the hard list and Union_Shape
 * them with the result of the simple union loop.
 */
hard:
#ifndef	ADD_OOM_CHECKS
	shapeCur = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
#else
	if (!(shapeCur = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)))
	  return(-1);
#endif	ADD_OOM_CHECKS
	for (n = 0; n < hardNum; n++)
	  {
	   Copy_Shape(shapeOut, shapeCur, 0, 0); /* XXX */ /* OOM OK - Dst is valid */
	   if (!overlap)
		overlap = (int) Overlap_Shape(*shapeList, shapeOut);
	   Union_Shape(shapeCur, *shapeList, shapeOut);
	   shapeList++;
	  }
	Destroy_Shape(shapeCur);
leave:
#ifndef	ADD_OOM_CHECKS
	Compress_Shape(shapeOut);
#else
	if (!Compress_Shape(shapeOut)) return(-1);
#endif	ADD_OOM_CHECKS
#ifdef	DEBUG
	if (sh_shape_dbg > 1)
	  sh_verify_shape(shapeOut);
#endif
	return (overlap);
}

#ifdef	DEBUG
/****
 *
 * print_shape_list(shapeList, shapeNum)
 * print list of shapes
 *
 ****/
static
print_shape_list(shapeList, shapeNum)
/*    --needs--			 */
	SHAPE	*shapeList;
	int	shapeNum;
{
/*    --uses--			 */
FAST	SHAPE	shape;		/* UPD current SHAPE from shapeList */
FAST	Unsgn16	n;

	printf("shapeNum = %d\n", shapeNum);
	for (n = 0; n < (Unsgn16) shapeNum; n++)
	  {
	   if (shape = *shapeList++)
	      printf("%d: (0X%X) %d, %d  %d, %d %c\n",
		     n, shape, shape->SHAPE_YMIN, shape->SHAPE_YMAX,
		     shape->SHAPE_XMIN, shape->SHAPE_XMAX,
		     Get_Shape(shape, SHAPE_RECT) ? 'r' : 'c');
	  }
}
#endif

/****
 *
 * IsRectEqual_Shape(shapeIn, shapeRect)
 * Checks if the bounding box of shapeRect is equivalent to shapeIn.
 * shapeIn can be composed of multiple rectangles but must reduce down
 * to a single rectangle that exactly matches shapeRect.
 * If shapeRect is an empty SHAPE the results are undefined.
 * If shapeIn is an empty SHAPE 0 is returned.
 * If shapeIn is determined to be a complex rectangle
 * it is reduced to its bounding box.
 *
 * returns:
 *   1	- shapeIn is equivalent to shapeRect
 *   0  - shapeIn is not equivalent to shapeRect
 *
 ****/
int
sh_isrectequal_shape(shapeIn, shapeRect)
/*    --needs--			 */
	SHAPE	shapeIn;
	SHAPE	shapeRect;
{
/*    --uses--			 */
FAST	ENTRY	*sptr;
FAST	ENTRY	ymin, ymax;
FAST	ENTRY	xmin, xmax;
FAST	ENTRY	last, next;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("IsRect_Shape(0X%X, 0X%X)\n", shapeIn, shapeRect);
	if (sh_shape_dbg > 1)
	  { sh_verify_shape(shapeIn); sh_verify_shape(shapeRect); }
#endif
/* check if shapeIn is a rectangle */
	if (Get_Shape(shapeIn, SHAPE_RECT)) /* SHAPE simple? */
	  {
	   if (shapeIn->SHAPE_YMIN == shapeRect->SHAPE_YMIN &&
	       shapeIn->SHAPE_YMAX == shapeRect->SHAPE_YMAX &&
	       shapeIn->SHAPE_XMIN == shapeRect->SHAPE_XMIN &&
	       shapeIn->SHAPE_XMAX == shapeRect->SHAPE_XMAX)
		return(1);
	   return(0);
	  }
	if (Get_Shape(shapeIn, SHAPE_EMPTY))
	   return(0);
	assert(ShapeHasData(shapeIn));
	sptr = Get_Shape(shapeIn, shape_data);
/*
 * Initialize the boundaries from the first set of ENTRIES in
 * the SHAPE object.  Remember to check for any noncontiguous
 * segments.  xmin and xmax establish the x limits for all
 * subsequent y segments.
 */
	ymin = *sptr++;				/* (ymin, */
	ymax = *sptr++;				/*  ymax) */
	xmin = *sptr++;				/* (xmin, */
	xmax = *sptr++;				/*  xmax) */
	while ((next = *sptr++) != X_EOL)	/* (xmin, */
	  {
	   if (next != xmax)			/* ... noncontiguous */
		return (0);
	   xmax = *sptr++;			/*  xmax) */
	  }
/*
 * Scan all additional (ymin, ymax) (xmin, xmax) ... (xmin, xmax) X_EOL
 * records looking for noncontiguous segments or for a record
 * with a different xmin or xmax.
 */
	FOREVER
	  {
	   if ((next = *sptr++) == Y_EOL)	/* (ymin, */
	      break;
	   if (next != ymax)			/* ... noncontiguous */
	     return (0);
	   ymax = *sptr++;			/*  ymax) */
	   if ((next = *sptr++) != X_EOL)	/* (xmin, */
	      if (next != xmin)
		return (0);
	   last = *sptr++;			/*  xmax) */
	   while ((next = *sptr++) != X_EOL)	/* (xmin, */
	     {
	      if (next != last)			/* ... noncontiguous */
		return (0);
	      last = *sptr++;			/*  xmax) */
	     }
	   if (last != xmax)
	     return (0);
	  }
/*
 * Shape is a rectangle, throw away the data and check against
 * the shapeRect for equivalence.
 */
	Destroy_Obj(shapeIn->sh_data.obj);	/* remove data area */
	shapeIn->SHAPE_SIZE = SHAPE_RECT_SIZE;	/* mark as rect/empty */
	shapeIn->shape_yeol = Y_EOL;
#ifdef DEBUG
	if (sh_shape_dbg > 1)
	   sh_verify_shape(shapeIn);
#endif
	if (ymin == shapeRect->SHAPE_YMIN &&
	    ymax == shapeRect->SHAPE_YMAX &&
	    xmin == shapeRect->SHAPE_XMIN &&
	    xmax == shapeRect->SHAPE_XMAX)
	   return(1);
	return(0);
}

/****
 *
 * Box_Shape(shape, xo, yo, dx, dy)
 * Makes a rectangular shape at position xo,yo and of size
 * dx,dy.
 *
 * returns:
 *   SHAPE object if successful, NULL on error.
 * 
 ****/
SHAPE
sh_Box_Shape(shape, xo, yo, dx, dy)
/*    --needs--			 */
FAST	SHAPE	shape;
	int	xo, yo;		/* upper left corner of box */
	int	dx, dy;		/* dimensions */
{
/*    --uses--			 */

	if (dx == 0 && dy == 0)
	   return (shape)? Size_Shape(shape, 0) : Empty_Shape(); /* OOM OK */

	if (shape)
	  {
	   if (ShapeHasData(shape))	/* not a rectangle? */
	     {
	      Destroy_Obj(shape->sh_data.obj);	/* remove data */
	     }
	  }
	else if (!(shape = Create_Shape(SHAPE_GENERIC, NULL)))
	   return (NULL);

	shape->SHAPE_SIZE = SHAPE_RECT_SIZE;
	shape->shape_yeol = Y_EOL;	/* rectangular shape */

	if (dy > 0)				/* yo minimum? */
	  {
	   shape->SHAPE_YMIN = yo;		/* Y min */
	   shape->SHAPE_YMAX = yo + dy;		/* Y max */
	  }
	else					/* yo maximum? */
	  {
	   shape->SHAPE_YMIN = yo + dy;		/* Y min */
	   shape->SHAPE_YMAX = yo;		/* Y max */
	  }
	if (dx > 0)				/* xo minimum? */
	  {
	   shape->SHAPE_XMIN = xo;		/* X min */
	   shape->SHAPE_XMAX = xo + dx;		/* X max */
	  }
	else					/* xo maximum? */
	  {
	   shape->SHAPE_XMIN = xo + dx;		/* X min */
	   shape->SHAPE_XMAX = xo;		/* X max */
	  }
#ifdef  DEBUG
        if (sh_shape_dbg)
	   eprintf("Box_Shape(xo=%d,yo=%d,dx=%d,dy=%d) = 0%X\n",
		xo, yo, dx, dy, shape);
#endif
	return (shape);
}

/****
 *
 * Compress_Shape(shape)
 * Compresses a shape (in place)  containing non-coalesed scanlines resulting
 * in a shape with identical scanlines removed.
 *
 ****/
SHAPE
sh_compress_shape(shape)
/*    --needs--			 */
	SHAPE	shape;
{
/*    --uses--			 */
FAST	ENTRY	*old_x_ptr, *new_x_ptr, *old_y_ptr, *old_first_x_ptr;
FAST	ENTRY	*new_first_x_ptr;
FAST	int	s;

#ifdef	DEBUG
	if (sh_shape_dbg) eprintf("Compress_Shape(0X%X)\n", shape);
#endif
/*
 * Weed out empty and rectangular cases
 */
	if (!ShapeHasData(shape)) return (shape);

/*
 * initialize pointers to beginning of first x span in shape
 */
	new_first_x_ptr = old_y_ptr = Get_Shape(shape, shape_data) + 2;
	while (*(old_y_ptr++) != X_EOL);	/* go to end of 1st x span */
	while (*old_y_ptr != Y_EOL)		/* repeat to end of old shape */
	  {
	   old_first_x_ptr = old_y_ptr + 2;	/* -> start of next x span */
	   new_x_ptr = new_first_x_ptr;		/* prepare to compare x spans */
	   old_x_ptr = old_first_x_ptr;
/*
 * if next y span begins on next scanline from previous y span
 *   compare old and new x spans
 */
	   if (*old_y_ptr == *(new_first_x_ptr - 1))    
	     {
	      while ((*old_x_ptr != X_EOL) && (*old_x_ptr == *new_x_ptr))
		{
		 old_x_ptr++;
		 new_x_ptr++;
		}
/*
 * if entire x span was the same
 *   extend y span to end of next scanline
 *   point to next old y and x span
 */
	      if ((*old_x_ptr == X_EOL) && (*old_x_ptr == *new_x_ptr))
		{
		 *(new_first_x_ptr - 1) = *(old_first_x_ptr - 1);
		 old_y_ptr = ++old_x_ptr;
		 old_first_x_ptr = old_y_ptr + 2;
		}
/*
 * if old and new x spans don't match
 *   finish traversal of new x span
 *   copy old y and x span if necessary
 *   (or just traverse to end of old x span)
 */
	      else
		{
		 while (*new_x_ptr++ != X_EOL);
		 new_first_x_ptr = new_x_ptr + 2;/* -> 1st new X */
		 old_first_x_ptr -= 2;		/* -> old Y span */
		 if (new_x_ptr != old_first_x_ptr)
		    while ((*new_x_ptr++ = *old_first_x_ptr++) != X_EOL);
		 else while (*old_first_x_ptr++ != X_EOL);
		    /* point to next old y and x span */
		 old_y_ptr = old_first_x_ptr;	/* -> next old Y, X */
		 old_first_x_ptr = old_y_ptr + 2;
		}
	     }
/*
 * If Y spans not juxtaposed
 *   traverse new x span
 *   copy old y and x span if necessary
 *   else just traverse to end of old x span
 */
	    else
	     {
	      while (*new_x_ptr++ != X_EOL);
	      new_first_x_ptr = new_x_ptr + 2;	/* -> new first x */
	      old_first_x_ptr -= 2;		/* -> old y span */
	      if (new_x_ptr != old_first_x_ptr)	/* copy X span */
		 while ((*new_x_ptr++ = *old_first_x_ptr++) != X_EOL);
	      else while (*old_first_x_ptr++ != X_EOL);
	      old_y_ptr = old_first_x_ptr;	/* -> next old Y, X */
	      old_first_x_ptr = old_y_ptr + 2;
	     }
	  }
	while (*new_first_x_ptr++ != X_EOL);	/* -> final new x span */
	*new_first_x_ptr++ = Y_EOL;		/* complete new shape */
	assert(ShapeHasData(shape));
	old_y_ptr = Get_Shape(shape, shape_start);
	s = (char *) new_first_x_ptr - (char *) old_y_ptr;
	if ((int)Get_Obj(old_y_ptr, OBJ_SIZE) < s)
	  {
	   Error_Internal(SH_SHAPE_CLOSE, "Compress_Shape: Shape too large.");
	   Destroy_Obj(shape->sh_data.obj);
	   shape->SHAPE_SIZE = 0;
	   return (NULL);
	  }
	if (!Size_Shape(shape, s)) return (NULL); /* OOM OK */
#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Compress_Shape(0X%X)\n", shape);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	return (shape);
}

/****
 *
 * Close_Shape(shape, ptr)
 * Close the given shape. PTR gives the address of the last used location.
 *
 * returns:
 *   SHAPE object
 *   returns new empty shape if SHAPE is empty and dst is NULL
 *
 ****/
SHAPE
sh_close_shape(shape, ptr)
/*    --needs--			 */
FAST	SHAPE	shape;
FAST	char	*ptr;
{
/*    --uses--			 */
FAST	int	s;
FAST	ENTRY	*old_sptr;

	if (ShapeHasData(shape))
	  {
	   old_sptr = Get_Shape(shape, shape_start);
	   s = ptr - (char *) old_sptr;		/* # data bytes */
/*
 * Shape is empty. get rid of the given shape and return empty.
 */
	   if (s < SHAPE_RECT_SIZE)		/* empty shape? */
	     {
empty:		Destroy_Obj(shape->sh_data.obj);
		shape->SHAPE_SIZE = 0;
	 	return shape;
	     }
/*
 * Resulting shape does not need a data area (rectangular or empty).
 * Resize the shape and return
 */
	   if (s <= SHAPE_RECT_SIZE)		/* small shape? */
	      return (Size_Shape(shape, s));	/* resize it */ /* OOM OK */
/*
 * Shape has data area. Verify we did not run over the end
 * and resize to return unused fragment.
 */
	   shape->shape_flags &= ~SHAPE_SPECIAL;
	   if (((int)Get_Obj(old_sptr, OBJ_SIZE) < s) ||
	       !(shape->sh_data.obj = Size_Obj(old_sptr, s)))
	     {
toobig:	      Error_Internal(SH_SHAPE_CLOSE, "Close_Shape: Shape too large.");
	      Destroy_Obj(shape);
	      return (NULL);
	     }
	  }
/*
 * Shape does not have a data area. Make sure that it has
 * not overrun the header. 
 */
	else
	  {
	   old_sptr = &shape->SHAPE_YMIN;	/* -> data area */
	   s = ptr - (char *) old_sptr;		/* # data bytes */
	   if (s > SHAPE_RECT_SIZE)		/* overran data area? */
	      goto toobig;
	  }
#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Close_Shape(0X%X)\n", shape);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	return (shape);
}

/****
 *
 * Verify_Shape(shape)
 * Determines if the shape object is in the correct form.
 *
 ****/
sh_verify_shape(shape)
/*    --needs--			 */
FAST	SHAPE	shape;
{
FAST	ENTRY	*sptr;
FAST	ENTRY	*eptr;
	SHAPE	bounds;
FAST	int	n;
FAST	int	firstX, lastX;
FAST	int	firstY, lastY;

	if (Get_Shape(shape, SHAPE_EMPTY)) return;
	if (Get_Shape(shape, SHAPE_RECT))
	  {
	   if ((shape->shape_xeol != X_EOL) ||
	       (shape->shape_yeol != Y_EOL))
	   eprintf("Verify_Shape: illegal rectangle shape\n");
	   if (shape->SHAPE_YMIN >= shape->SHAPE_YMAX ||
	       shape->SHAPE_XMIN >= shape->SHAPE_XMAX)
	   eprintf("Verify_Shape: 0X%x Illegal bounding box--SHAPE_RECT\n", shape);
	   return;
	  }
	if ((shape->shape_xeol == X_EOL) &&
	    (shape->shape_yeol == Y_EOL))
	   eprintf("Verify_Shape: illegal rectangle shape\n");
/*
 * When we get here we know it is not empty or rectangular
 */
	n = Get_Obj(shape->sh_data.obj, OBJ_SIZE);
	bounds = shape;
	if (bounds->SHAPE_YMIN >= bounds->SHAPE_YMAX ||
	    bounds->SHAPE_XMIN >= bounds->SHAPE_XMAX)
	   eprintf("Verify_Shape: 0X%x Illegal bounding box\n", shape);
	sptr = Get_Shape(shape, shape_data);
	eptr = (ENTRY *) sptr + (n / sizeof(ENTRY));

/*
 * Check to see if the SHAPE is degenerate--some components of Shapes
 * may parse it, but it really isn't valid.
 */

	if (*sptr == Y_EOL)
	    error("Verify_Shape: 0X%x Non-empty shape has no data\n", shape, 0);
	    
	n = 0;					/* number of rectangles */
	firstY = 0;
	while (*sptr != Y_EOL && sptr < eptr)	/* until end of Y list */
	  {
	   if (firstY++)
	     if (lastY > *sptr)
		error("Verify_Shape: 0X%x Illegal Y range (order across segments, 1)\n", shape, 0);
	   lastY = *(sptr + 1);
	   if (*sptr >= *(sptr + 1))
	     error("Verify_Shape: 0X%x Illegal Y range (order within segment, 2)\n", shape, 0);
	   if (*sptr < bounds->SHAPE_YMIN || *sptr > bounds->SHAPE_YMAX)
	     error("Verify_Shape: 0X%x Illegal Y range (out of bounds, 1)\n", shape, 0);
	   if (*(sptr + 1) < bounds->SHAPE_YMIN ||
	       *(sptr + 1) > bounds->SHAPE_YMAX)
	     error("Verify_Shape 0X%x Illegal Y range (out of bounds, 2)\n", shape, 0);
	   sptr += 2;
	   firstX = 0;
	   if (*sptr == X_EOL)
	       error("Verify_Shape 0X%x Y span without X span\n", shape, 0);
	   while (*sptr != X_EOL && sptr < eptr)/* until end of X list */
	     {
	      if (firstX++)
		if (lastX > *sptr)
		  error("Verify_Shape: 0X%x Illegal X range (order across segments)\n", shape, 0);
	      lastX = *(sptr + 1);
	      if (*sptr >= *(sptr + 1))
		error("Verify_Shape: 0X%x Illegal X range (order within segment)\n", shape, 0);
	      if (*sptr < bounds->SHAPE_XMIN || *sptr > bounds->SHAPE_XMAX)
		error("Verify_Shape: 0X%x Illegal X range (out of bounds)\n", shape, 0);
	      if (*(sptr + 1)<bounds->SHAPE_XMIN ||
	          *(sptr + 1)>bounds->SHAPE_XMAX)
		error("Verify_Shape: 0X%x Illegal X range (out of bounds)\n", shape, 0);
	      sptr += 2;
	      n++;
	     }
	   ++sptr;			/* skip X_EOL */
	  }
	if (n == 1)
	  eprintf("Verify_Shape: 0X%x Unoptimized rectangle\n", shape);
	if (sptr >= eptr)
	  eprintf("Verify_Shape: 0X%x Illegal shape (exceeds size)\n", shape);
}

#ifdef	DEBUG
/****
 *
 * Print_Shape(shape)
 * Print the given shape to stdout.
 *
 ****/
void
sh_print_shape(shape)
/*    --needs--			 */
FAST	SHAPE	shape;
{
FAST	ENTRY	*sptr;
FAST	ENTRY	*eptr;
FAST	int	n;
	int	rectangular;

	if (shape == NULL)
	    printf("NULL SHAPE\n");
	else if (Get_Shape(shape, SHAPE_EMPTY))	/* don't print null shape */
	    printf("EMPTY SHAPE\n");
	else {
	    rectangular = (int) Get_Shape(shape, SHAPE_RECT);
	    printf("SHAPE 0X%X %d %d %d %d %s %s", shape,
		   shape->SHAPE_YMIN,
		   shape->SHAPE_YMAX,
		   shape->SHAPE_XMIN,
		   shape->SHAPE_XMAX,
		   rectangular?
		   	"rectangular" 
		      : "non-rectangular",
		   shape->shape_flags & SHAPE_SPECIAL ?
		        "special" 
		      : "normal");

	    if (rectangular)
		printf("\n");
	    else {
		assert(ShapeHasData(shape));
		sptr = Get_Shape(shape, shape_start);
		printf(" size = %d\n", n = Get_Obj(sptr, OBJ_SIZE));
		eptr = sptr + n;
		while (*sptr != Y_EOL && sptr < eptr) {	/* until end of Y list */
		    printf("[%d,%d] : ", *sptr, *(sptr + 1));
		    sptr += 2;
		    while (*sptr != X_EOL && sptr < eptr) {/* until end of X list */
			printf(" (%d,%d)", *sptr, *(sptr + 1));
			sptr += 2;
		    }
		    printf("\n");
		    ++sptr;			/* skip X_EOL */
		}
	    }
	}
}

#else	/* DEBUG */
void
sh_print_shape() {}
#endif	/* DEBUG */



/****
 *
 * Read_Shape(shape, rects, n)
 * Reads up to N rectangles from the shape. It is assumed
 * that the RECTS buffer can hold at least N rectangles in the format:
 *	(short) XMIN, YMIN, WIDTH, HEIGHT
 * NOTE : NEWSHAPE - rectangle is still in format of shorts (for X11),
 *        even though the shape now may hold its data in longs.
 *
 * returns Integer:
 *  -1	: Shape is empty - nothing is read.
 *   0	: Shape has more than N rectangles -- bounding box is returned.
 *   else retuns the number of rectangles read.
 *
 ****/
int
sh_read_shape(shape, rects, num)
	SHAPE	shape;
	short	*rects;
	int	num;
{
FAST	ENTRY	*sptr;
FAST	short	*rptr;
FAST	int	count = 0;
FAST	short	h, y;

	if ( Get_Shape(shape, SHAPE_EMPTY))
	   return (-1);
	sptr = Get_Shape(shape, shape_data);
	rptr = rects;
	while (*sptr != Y_EOL)
	  {
	   y = (short)*sptr++;
	   h = (short)(*sptr++ - y);
	   while (*sptr != X_EOL)
	     {
	      rptr[0] = (short)*sptr++;
	      rptr[1] = y;
	      rptr[2] = (short)(*sptr++ - rptr[0]);
	      rptr[3] = h;
	      rptr += 4;
	      if (++count >= num)
		{
		 rptr = rects;
		 rptr[0] = (short)(shape->SHAPE_XMIN);
		 rptr[1] = (short)(shape->SHAPE_YMIN);
		 rptr[2] = (short)(shape->SHAPE_XMAX - rptr[0]);
		 rptr[3] = (short)(shape->SHAPE_YMAX - rptr[1]);
		 return (0);
		}
	     }
	   ++sptr;
	  }
	return (count);
}

struct	rect	{ short x,y; unsigned short width,height;};

/****
 *
 * SHAPE
 * Write_Shape(rectList, rectNum, hint)
 * Computes the SHAPE resulting when all the rects defined in rectList
 * are combined.  rectNum is the number of rects contained in the
 * rectList.  "hint" is currently ignored.
 *
 * NOTE: the rectlist may be invalid after this routine is called
 * NOTE: NEWSHAPE - a rectlist is still a list of shorts even though
 *       the shape data might be stored in longs.
 *
 * returns:
 * shapeOut - union of all SHAPE objects in shapeList
 *
 ****/
SHAPE
sh_Write_Shape(rectList, rectNum, hint)
/*    --needs--			 */
struct	rect	*rectList;
	int	rectNum;
	int	hint;
{
/*    --calls--			 */
extern	SHAPE	sh_compress_shape();
extern	void	sh_enclose();	/* UPD bounding box of SHAPE object */

/*    --uses--			 */
	SHAPE	shapeOut;	/* returned SHAPE */
FAST	ENTRY	*out;
FAST	int	bandYmin, bandYmax;
FAST	int	bandXmin, bandXmax;
FAST	int	curYmin, curYmax;
FAST	int	curXmin, curXmax;
FAST	int	n;
	int	hardNum = 0;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Write_Shape(0X%X, %d)\n", rectList, rectNum);
	if (sh_shape_dbg > 1)
	   for (n = 0; n < rectNum; n++)
	     fprintf(stderr, "rectList[%d] = %d,%d,%d,%d\n",
	n,rectList[n].x,rectList[n].y,rectList[n].width,rectList[n].height);
#endif
	if (rectNum == 1)			/* trivial case */
	  {
	   shapeOut = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
#ifndef NEWSHAPE
	   Bound_Shape(shapeOut, rectList[0].x, rectList[0].y,
	       (bandXmax = rectList[0].x + rectList[0].width) > 30000 ? 30000 : bandXmax,
	       (bandYmax = rectList[0].y + rectList[0].height) > 30000 ? 30000 : bandYmax);
#else
           Bound_Shape(shapeOut, rectList[0].x, rectList[0].y,
                rectList[0].x + rectList[0].width,
                rectList[0].y + rectList[0].height);
#endif /* NEWSHAPE */
	   return(shapeOut);
	  }
/*
 * Simple partition sort of the rects by rect.y then rect.x.
 * Obviously, this doesn't need to happen if the above is true.
 */
	partitionsort_rect(rectList, rectNum);
/*
 * size shapeOut to hold maximum possible number of rectangles
 */
	shapeOut = Create_Shape(SHAPE_FIXSIZE, rectNum * SHAPE_RECT_SIZE);
	out = Get_Shape(shapeOut, shape_data);
#ifndef NEWSHAPE
	*out++ = bandYmin = rectList[0].y;
	*out++ = (bandYmax = rectList[0].y + rectList[0].height) > 30000 ? 30000 : bandYmax;
	*out++ = bandXmin = rectList[0].x;
	*out++ = (bandXmax = rectList[0].x + rectList[0].width) > 30000 ? 30000 : bandXmax;
#else
        *out++ = bandYmin = rectList[0].y;
        *out++ = bandYmax = rectList[0].y + rectList[0].height;
        *out++ = bandXmin = rectList[0].x;
        *out++ = bandXmax = rectList[0].x + rectList[0].width;
#endif /* NEWSHAPE */

/*
 * Pass over rectList looking for simple (correctly banded) rectangles
 * to append to the shapeOut.  Any complex cases are handled
 * by the general Union_Shape operator.
 */
	for (n = 1; n < rectNum; n++)
	  {
	   curYmin = rectList[n].y;
	   curXmin = rectList[n].x;
#ifndef NEWSHAPE
	   curYmax = (curYmax = rectList[n].y + rectList[n].height) > 30000 ? 30000 : curYmax;
	   curXmax = (curXmax = rectList[n].x + rectList[n].width) > 30000 ? 30000 : curXmax;
#else
	   curYmax = rectList[n].y + rectList[n].height;
	   curXmax = rectList[n].x + rectList[n].width;
#endif /* NEWSHAPE */

	   if (bandYmin == curYmin &&		/* yband merge */
	       bandYmax == curYmax)
	     {
	      if (bandXmax == curXmin)		/* xband merge */
		{
		 *(out-1) = bandXmax = curXmax;
		}
	      else if (bandXmax > curXmin &&	/* xband overlap append */
		       bandXmax < curXmax)
	        {
		 *(out-1) = bandXmax = curXmax;
		}
	      else if (bandXmax < curXmin)	/* xband append */
		{
		 *out++ = curXmin;
		 *out++ = bandXmax = curXmax;
		}				/* else xband absorb */
	     }
	   else if (bandYmax <= curYmin)	/* new yband */
	     {
	      *out++ = X_EOL;
	      *out++ = bandYmin = curYmin;
	      *out++ = bandYmax = curYmax;
	      *out++ = bandXmin = curXmin;
	      *out++ = bandXmax = curXmax;
	     }
	   else					/* non trivial merge */
	     {
	      rectList[hardNum] = rectList[n];
	      ++hardNum;
	     }
	  }
/*
 * Clean up output shape
 */
	*out++ = X_EOL;
	*out++ = Y_EOL;
	sh_enclose(shapeOut);
	Close_Shape(shapeOut, out);
	if (hardNum == 0)
	   goto leave;
/*
 * Make a pass over all rects on the hard list and Union_Shape
 * them with the result of the simple union loop.
 */
hard:
	{
	SHAPE ushape = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	for (n = 0; n < hardNum; n++)
	   {
#ifndef NEWSHAPE
	       Bound_Shape(ushape, rectList[n].x, rectList[n].y,
	           (curXmax = rectList[n].x + rectList[n].width) > 30000 ? 30000 : curXmax,
	           (curYmax = rectList[n].y + rectList[n].height) > 30000 ? 30000 : curYmax);
#else
	       Bound_Shape(ushape, rectList[n].x, rectList[n].y,
	           rectList[n].x + rectList[n].width,
	           rectList[n].y + rectList[n].height);
#endif /* NEWSHAPE */
	    Union_Shape(shapeOut, ushape, shapeOut);
	   }
	Destroy_Shape(ushape);
	}
leave:
	Compress_Shape(shapeOut);
#ifdef	DEBUG
	if (sh_shape_dbg > 1)
	  sh_verify_shape(shapeOut);
#endif
	return (shapeOut);
}

/****
 *
 * partitionsort_rect(rectList, rectNum)
 * Sort the list of rects by rect.y then rect.x.
 *
 ****/
static
partitionsort_rect(rectList, rectNum)
/*    --needs--			 */
struct	rect	*rectList;
	int	rectNum;
{
	int	i, j;
	int	curYmin, curXmin;
struct	rect	rectTmp;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   printf("partitionsort_rect(rectNum=%d)\n", rectNum);
#endif
	do
	  {
	   if (rectNum == 2)			/* look for trivial case */
	     {
	      if((rectList[0].y >  rectList[1].y) ||
	         (rectList[0].y == rectList[1].y  &&
	          rectList[0].x >  rectList[1].x))
		{
		 rectTmp = rectList[0];
		 rectList[0] = rectList[1];
		 rectList[1] = rectTmp;
		}
	      return;
	     }
	   i = 0;
	   j = rectNum;
	   rectTmp = rectList[0];		/* log(rectNum) worst case */
	   rectList[0] = rectList[rectNum/2];
	   rectList[rectNum/2] = rectTmp;
	   curYmin = rectList[0].y;
	   curXmin = rectList[0].x;
	   FOREVER
	     {
	      do				/* tail partition */
		 --j;
	      while ((curYmin <  rectList[j].y) ||
		     (curYmin == rectList[j].y  &&
		      curXmin <  rectList[j].x));
	      do				/* head partition */
		 ++i;
	      while ((i < rectNum) &&
	            ((curYmin >  rectList[i].y) ||
		     (curYmin == rectList[i].y  &&
		      curXmin >  rectList[i].x)));
	      if (i >= j)			/* until partitions cross */
	         break;
	      rectTmp = rectList[i];		/* swap */
	      rectList[i] = rectList[j];
	      rectList[j] = rectTmp;
	     }
	   rectTmp = rectList[0];
	   rectList[0] = rectList[j];
	   rectList[j] = rectTmp;
	   if (rectNum > j+2)			/* partition > 2 */
	     partitionsort_rect(rectList+j+1,rectNum-j-1);
	   rectNum = j;
	  } while (rectNum > 1);		/* until tail is empty */
}

/****
 *
 * Scan_Shape(shape, func, arg)
 * Call the given function for each rectangle in the SHAPE.
 * Calling conventions are: func(x1, y1, x2, y2, arg)
 * x1, y1 = upper left corner.
 * x2, y2 = lower right corner.
 * arg = usually the context.
 *
 ****/
void
sh_scan_shape(shape, func, arg)
/*    --needs--			 */
	SHAPE	shape;
FAST	CLASS_OPER func;
	int	arg;
{
    if (!Get_Shape(shape, SHAPE_EMPTY)) {
	FAST	ENTRY	*sptr = Get_Shape(shape, shape_data);
	while (*sptr != Y_EOL) {
	    FAST int    y1 = *sptr++;
	    FAST int    y2 = *sptr++;
	    while (*sptr != X_EOL) {
		FAST int    x1 = *sptr++;
		FAST int    x2 = *sptr++;
		(*func)(x1, y1, x2, y2, arg);
	    }
	    ++sptr;			/* skip X_EOL */
	}
    }
}


/****
 *
 * PointIn_Shape(shape, x, y)
 * Determine if point X, Y is within the given shape or not.
 *
 * returns:
 *   0 = point not in shape
 *   1 = point in shape
 *
 ****/
int
sh_pointin_shape(shape, x, y)
/*    --needs--			 */
	SHAPE	shape;
FAST	int	x, y;
{
/*    --uses--			 */
FAST	ENTRY	*sptr;
FAST	int	t;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("PointIn_Shape(0X%X, %d, %d)\n", shape, x, y);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	if (Get_Shape(shape, SHAPE_EMPTY)) return (NO);
	sptr = (ENTRY *) shape;
	if ((((SHAPE) sptr)->SHAPE_XMIN > x) ||
	    (((SHAPE) sptr)->SHAPE_XMAX < x) ||
	    (((SHAPE) sptr)->SHAPE_YMIN > y) ||
	    (((SHAPE) sptr)->SHAPE_YMAX < y))
	   return (NO);				/* outside bounding box */
	sptr = Get_Shape(shape, shape_data);
	while ((t = *sptr++) != Y_EOL)		/* examine Y ranges */
	  {
	   if ((t <= y) && (*sptr++ > y))
	     {
	      while ((t = *sptr++) != X_EOL)	/* examine X ranges */
		{
	         if ((t <= x) && (*sptr++ > x))
		    return (YES);		/* inside this rectangle */
		}
	      return (NO);			/* not inside anything */
	     }
	   else
	     while (*sptr++ != X_EOL)
		;				/* skip X list */
	  }
	return (NO);
}


/****
 *
 * Position_Shape(shape, x, y)
 * Positions a SHAPE to have its upper left corner at X, Y
 *   If the shape has more than one reference count, Create and copy the shape.
 *   otherwise, translation is done in place, a new shape is not created.
 *
 * returns:
 *   translated SHAPE if the shape was moved
 * 
 *
 ****/
SHAPE
sh_position_shape(shape, x, y)
/*    --needs--			 */
	SHAPE	shape;
FAST	int	x, y;
{
/*    --uses--			 */
FAST	ENTRY	*sptr;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Position_Shape(0X%X, %d, %d)\n", shape, x, y);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	if (Get_Shape(shape, SHAPE_EMPTY)) return shape ;

	sptr = (ENTRY *) shape;
	x -= ((SHAPE) sptr)->SHAPE_XMIN;
	y -= ((SHAPE) sptr)->SHAPE_YMIN;

	if (!OneRef_Obj(shape)) 
	  {
	   Destroy_Obj(shape);			/* Decrement reference count */
	   return Copy_Shape(shape, NULL, x, y); /* OOM OK - Returns NULL from Copy... */
	  }

	if ((x == 0) && (y == 0)) return (NULL);
	((SHAPE) sptr)->SHAPE_XMIN += x;
	((SHAPE) sptr)->SHAPE_XMAX += x;
	((SHAPE) sptr)->SHAPE_YMIN += y;
	((SHAPE) sptr)->SHAPE_YMAX += y;
	if (!(Get_Shape(shape, SHAPE_RECT)))
	  {
	   sptr = Get_Shape(shape, shape_data);
	   while (*sptr != Y_EOL)
	     {
	      *sptr++ += y;			/* translate Y list */
	      *sptr++ += y;
	      while (*sptr != X_EOL)		/* translate X list */
	         *sptr++ += x;
	      ++sptr;				/* skip X_EOL */
	     }
	  }
	return (shape);
}




/****
 * Scale_Shape(shape, x, y)
 * SCale a SHAPE by the specfied X and Y factor, done in place.
 *
 * returns:
 *   scaled SHAPE
 *
 ****/
SHAPE
sh_scale_shape(shape, x, y)
/*    --needs--			 */
	SHAPE	shape;
FAST	int	x, y;
{
/*    --uses--			 */
FAST	ENTRY	*sptr;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Scale_Shape(0X%X, %d, %d)\n", shape, x, y);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	if (Get_Shape(shape, SHAPE_EMPTY)) return (NULL);

	sptr = (ENTRY *) shape;
	((SHAPE) sptr)->SHAPE_XMIN *= x;
	((SHAPE) sptr)->SHAPE_XMAX *= x;
	((SHAPE) sptr)->SHAPE_YMIN *= y;
	((SHAPE) sptr)->SHAPE_YMAX *= y;
	if (ShapeHasData(shape)) /* OOM OK - These if's checkoff for the Copy */
	  {
	   if (!OneRef_Obj(shape->sh_data.obj))
	    {
	     if (! (sptr = Copy_Obj(shape->sh_data.obj,
				Get_Obj(shape->sh_data.obj, OBJ_SIZE))))
		return (NULL);
	     Destroy_Obj(shape->sh_data.obj);
	     shape->sh_data.obj = sptr;
	     Use_Obj(sptr);
	   }
	   sptr = Get_Shape(shape, shape_start);
	   while (*sptr != Y_EOL)
	     {
	      *sptr++ *= y;			/* scale Y list */
	      *sptr++ *= y;
	      while (*sptr != X_EOL)		/* scale X list */
	         *sptr++ *= x;
	      ++sptr;				/* skip X_EOL */
	     }
	  }
	return (shape);
}




/****
 *
 * Translate_Shape(shape, dx, ey)
 * translates a SHAPE by DX, DY, done in place.
 *
 * returns:
 *   translated SHAPE
 *
 ****/
SHAPE
sh_translate_shape(shape, dx, dy)
/*    --needs--			 */
	SHAPE	shape;
FAST	int	dx, dy;
{
/*    --uses--			 */
FAST	ENTRY	*sptr;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Translate_Shape(0X%X, %d, %d)\n", shape, dx, dy);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	if (Get_Shape(shape, SHAPE_EMPTY)) return (NULL);

	sptr = (ENTRY *) shape;
	((SHAPE) sptr)->SHAPE_XMIN += dx;
	((SHAPE) sptr)->SHAPE_XMAX += dx;
	((SHAPE) sptr)->SHAPE_YMIN += dy;
	((SHAPE) sptr)->SHAPE_YMAX += dy;
	if (ShapeHasData(shape)) /* OOM OK - These if's checkoff for the Copy */
	  {
	   if (!OneRef_Obj(shape->sh_data.obj))
	    {
	     if (! (sptr = Copy_Obj(shape->sh_data.obj,
				Get_Obj(shape->sh_data.obj, OBJ_SIZE))))
		return (NULL);
	     Destroy_Obj(shape->sh_data.obj);
	     shape->sh_data.obj = sptr;
	     Use_Obj(sptr);
	   }
	   sptr = Get_Shape(shape, shape_start);
	   while (*sptr != Y_EOL)
	     {
	      *sptr++ += dy;			/* translate Y list */
	      *sptr++ += dy;
	      while (*sptr != X_EOL)		/* translate X list */
	         *sptr++ += dx;
	      ++sptr;				/* skip X_EOL */
	     }
	  }
	return (shape);
}

/****
 *
 * Copy_Shape(src, dst, dx, dy)
 * Copies source SHAPE into destination SHAPE, optionally translating
 * by DX, DY. If DST is NULL, a new shape is created.
 *
 * We avoid the copying of the actual data area.  If the destination has
 * more than one reference in its data area, we bring the link and
 * create a new data object.
 *
 * returns:
 *   Created SHAPE, DST if possible
 *
 ****/
SHAPE
sh_copy_shape(src, dst, dx, dy)
/*    --needs--			 */
	SHAPE	src, dst;
FAST	int	dx, dy;
{
/*    --uses--			 */
FAST	ENTRY	*inptr, *outptr;
FAST	ENTRY	t;
FAST	int	s;
	OBJID	data;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Copy_Shape(0X%X, 0X%X, %d, %d)\n", src, dst, dx, dy);
	if (sh_shape_dbg > 1) sh_verify_shape(src);
#endif

	if (src == dst) return src;
	if (Get_Shape(src, SHAPE_EMPTY))
	   return (dst)? Size_Shape(dst, 0) : Empty_Shape(); /* OOM OK */

	s = Get_Shape(src, SHAPE_SIZE);

	if (dst)
	  {
	   if (ShapeHasData(src) && ShapeHasData(dst) &&
	       (dx == 0) && (dy == 0))
	     {
	      Assign_Obj( &(dst->sh_data.obj), src->sh_data.obj);
	      dst->SHAPE_XMIN = src->SHAPE_XMIN;
	      dst->SHAPE_XMAX = src->SHAPE_XMAX;
	      dst->SHAPE_YMIN = src->SHAPE_YMIN;
	      dst->SHAPE_YMAX = src->SHAPE_YMAX;
	      dst->shape_flags = src->shape_flags;
	      dst->SHAPE_SIZE = src->SHAPE_SIZE;
	      return dst;
	     }
/*
 *  If the data area of 'dst' has more than one ref. to it, we
 *  need to break the ref. and give it a new data area before doing
 *  any copy.
 */
	   if (ShapeHasData(src) && ShapeHasData(dst) &&
		!OneRef_Obj(dst->sh_data.obj))
	     {
	        if (!(data = (ENTRY *) New_Obj(CLASS_SHAPE_DATA, s)))
		   return (NULL); /* OOM OK */
		Assign_Obj( &(dst->sh_data.obj), data);
	     }
	     else
	      if (!(dst = Size_Shape(dst, s))) return (NULL);
	  }
	  else
	  {
	   if (!(dst = Create_Shape(SHAPE_GENERIC, NULL))) return (NULL);
	   if (ShapeHasData(src))
	     {
	      if (!(data = (ENTRY *) New_Obj(CLASS_SHAPE_DATA, s)))
		   return (NULL); /* OOM OK */
	      dst->sh_data.obj = (OBJID) data; /* give it a data area */
	      Use_Obj(data);			/* reference it */
	     }
	   dst->SHAPE_SIZE = src->SHAPE_SIZE;
	  }


	if (dx != 0 || dy != 0)			/* translate while copying */
	  {
	   inptr = (ENTRY *)  src;
	   outptr = (ENTRY *) dst;
	   ((SHAPE) outptr)->SHAPE_XMIN = ((SHAPE) inptr)->SHAPE_XMIN + dx;
	   ((SHAPE) outptr)->SHAPE_XMAX = ((SHAPE) inptr)->SHAPE_XMAX + dx;
	   ((SHAPE) outptr)->SHAPE_YMIN = ((SHAPE) inptr)->SHAPE_YMIN + dy;
	   ((SHAPE) outptr)->SHAPE_YMAX = ((SHAPE) inptr)->SHAPE_YMAX + dy;
	   ((SHAPE) outptr)->shape_flags = ((SHAPE) inptr)->shape_flags;
/*
 * Source shape has a data area.
 * Copy each entry and translate appropriately.
 * (If it does not have a data area, Size_Shape/Temp_Shape
 * will have initialized the end markers with X_EOL/Y_EOL)
 */


	   if (ShapeHasData(src))		/* has data area? */
	     {
	      inptr = Get_Shape(src, shape_start);
	      outptr = Get_Shape(dst, shape_start);
	      while ((t = *inptr++) != Y_EOL)
	       {
	        *outptr++ = t + dy;		/* translate Y list */
	        *outptr++ = *inptr++ + dy;	/* translate Y list */
	        while ((t = *inptr++) != X_EOL)	/* translate X list */
	           *outptr++ = t + dx;
	        *outptr++ = t; 			/* copy X_EOL */
	       }
	      *outptr++ = Y_EOL; 		/* copy Y_EOL */
	     }
	  }
/*
 * Copy source shape to destination shape without translation.
 * If source shape has a data area, copy this to destination, too.
 */
	else					/* copy, no translate */
	  {
	   OBJID dataobj = dst->sh_data.obj;

	   xnewscopy((char *) dst, (char *) src, sizeof(struct class_SHAPE));
	   if (ShapeHasData(src))
	     {
	      dst->sh_data.obj = dataobj;
	      xnewscopy((char *) dataobj, (char *) src->sh_data.obj, s);
	     }
	  }
	return (dst);
}

/****
 *
 * Convert a "mask" description into a shape.
 *
 * A mask is an array of bits (such as the contents of a 
 * raster.)
 *
 * This code is very preliminary, and could use quite a bit of
 * optimization.
 *
 ****/
#define INIT_MASKSHAPE_PTRS \
    assert(ShapeHasData(maskshape));		\
    sptr = Get_Shape(maskshape, shape_start);	\
    eptr = (ENTRY *) maskobj + (Get_Obj(maskobj, OBJ_SIZE) / sizeof(ENTRY))

#define GROW_SHAPE(n) \
    if (sptr + (n) > eptr) { \
	int displacement = sptr - (ENTRY *) maskobj; \
	maskobj = Size_Obj(maskobj, ((int)Get_Obj(maskobj, OBJ_SIZE) * 3) / 2); \
	if (maskobj == NULL) return NULL; \
	sptr = (ENTRY *) maskobj + displacement; \
        eptr = (ENTRY *) maskobj + ((int)Get_Obj(maskobj, OBJ_SIZE) / sizeof(ENTRY)); \
    }
	
#define ADD_X_EOL	do { GROW_SHAPE(1); *sptr++ = X_EOL; } while (0)
#define ADD_Y_EOL	do { GROW_SHAPE(1); *sptr++ = Y_EOL; } while (0)
#define ADD_PAIR(x1,x2)	do { GROW_SHAPE(2); *sptr++ = (x1); *sptr++ = (x2); } while (0)

SHAPE
sh_Mask_Shape(maskdata, width, height, linebytes, depth, inverse)
    Unsgn8 *maskdata;
    Unsgn16 width;
    Unsgn16 height;
    Unsgn16 linebytes;
    Unsgn8 depth;
    int inverse;
{
    FAST ENTRY *sptr;
    FAST ENTRY *eptr;
    FAST int column;
    FAST int row;
    int n;
    int start_x, last_y;
    int min_x, max_x;

    SHAPE maskshape;
    OBJID maskobj;
    enum { COL_LOOKING, INSIDE, OUTSIDE } colstate;
    enum { ROW_LOOKING, FOUND } rowstate;

    if (depth != 1)
	return NULL;

    /* Guess at the number of entries required. */

    n = max(SHAPE_LARGE_SIZE, height * 2 * sizeof(ENTRY));
    if (!(maskshape = Temp_Shape(SHAPE_FIXSIZE, n)))
	return NULL;
    maskobj = maskshape->sh_data.obj;

    min_x = width;
    max_x = 0;

    INIT_MASKSHAPE_PTRS;

    rowstate = ROW_LOOKING;

    for (row = 0; row < (int)height; row++) {
	Unsgn8 *data = maskdata;
	maskdata += linebytes;

	colstate = COL_LOOKING;

	for (column = 0; column < (int)width; column++) {
#ifdef LITTLEENDIAN
	    int biton = data[column >> 3] & (1 << (column & 0x7));
#else
	    int biton = data[column >> 3] & ((1 << 7) >> (column & 0x7));
#endif

	    if (inverse)
		biton = ! biton;
	    
	    switch (colstate) {
	      case COL_LOOKING:
		if (biton) {
		    ADD_PAIR(row, row + 1);
		    last_y = row + 1;

		    /* First row found?  Set YMIN. */

		    if (rowstate == ROW_LOOKING)
			maskshape->SHAPE_YMIN = row;
		    rowstate = FOUND;
		/* FALLTHROUGH */
		} else
		    break;	/* Still looking. */

	      case OUTSIDE:
		if (biton) {
		    colstate = INSIDE;
		    start_x = column;
		    if (start_x < min_x)
			min_x = start_x;
		}
		break;

	      case INSIDE:
		if (! biton) {
		    colstate = OUTSIDE;
		    ADD_PAIR(start_x, column);
		    if (column > max_x)
			max_x = column;
		}
		break;
	    }
	}

	/* Were we in the middle of a run?  If so . . . */

	if (colstate == INSIDE) {
	    ADD_PAIR(start_x, width);
	    if ((int)width > max_x)
		max_x = width;
	}

	/* Ever add any columns?  If so, add the X_EOL. */
	if (colstate != COL_LOOKING)
	    ADD_X_EOL;
    }
    
    /* Ever add any rows?  If not, return the empty shape. */

    maskshape->sh_data.obj = maskobj;
    if (rowstate == ROW_LOOKING) {
	Destroy_Obj(maskshape);
	return Empty_Shape();
    }

    ADD_Y_EOL;

    maskshape->sh_data.obj = maskobj;
    maskshape->SHAPE_XMIN = min_x;
    maskshape->SHAPE_XMAX = max_x;
    maskshape->SHAPE_YMAX = last_y;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("sh_Mask_Shape(0X%X)\n", maskshape);
	if (sh_shape_dbg > 1) sh_verify_shape(maskshape);
#endif

    return Compress_Shape(maskshape);
}
	
    
#if 0
/*
 * sh_Mask_Path()
 */
	
PATH
sh_Mask_Path(path, maskdata, width, height, linebytes, depth, inverse)
    PATH path;
    Unsgn8 *maskdata;
    Unsgn16 width;
    Unsgn16 height;
    Unsgn16 linebytes;
    Unsgn8 depth;
    int inverse;
{
    SHAPE maskshape = sh_Mask_Shape(maskdata, width, height, linebytes,
				    depth, inverse);

    if (maskshape == 0)
	return NULL;

    Clear_Path(path, PATH_RESET);	/* OOM OK - Assume data valid */
    Assign_Obj(&path->path_shape, maskshape);

    return path;
}

/*
 * sh_RasterMask_Path()
 */

PATH
sh_RasterMask_Path(path, raster, inverse)
    PATH path;
    RASTER raster;
    int inverse;
{
    return sh_Mask_Path(path,
			Get_Raster(raster, RAS_DATA),
			Get_Raster(raster, RAS_WIDTH),
			Get_Raster(raster, RAS_HEIGHT),
			Get_Raster(raster, RAS_LINEBYTES),
			Get_Raster(raster, RAS_DEPTH),
			inverse);
}
#endif


/****
 *
 * Path_Shape(shape, path, env)
 * Compute the clip shape for a context or raster clip path.
 * The source path is assumed to already be in device coordinates
 * and no additional transforms are done. If the ENV argument is a CONTEXT,
 * the context clip path is computed based on the context attributes
 * (area style, etc.) If the ENV argument is a RASTER, RAS_AREA_STYLE is used.
 * The resulting area is represented as a SHAPE object.
 *
 * returns:
 *   SHAPE object describing the clip path area. The Path_Shape attribute
 *   of the path contains this same SHAPE.
 *   If clip path or shape cannot be constructed, NULL is returned
 *
 ****/
SHAPE
sh_area_shape(shape, path, astyle)
/*    --needs--			 */	
	SHAPE	shape;
FAST	PATH	path;		/* path to find area of */
	CTX_area_style astyle;	/* area closure/fill style */
{
/*    --calls--			 */
extern	PATH_POINT  *sh_fb_curve_disp();

/*    --uses--			 */
local	SHAPE	area_shape();
	CONTEXT	ctx;

#ifdef	DEBUG
	if (sh_dbg > 1)
	   eprintf("Path_Shape(0x%x, 0x%x, %d)\n", shape, path, astyle);
#endif

/*
 * If the path has no geometry or is empty,  set the shape to
 * an empty shape
 */
	Lock_Cursor;
	if (ctx = path->path_ctx) Update_Path(path, ctx);
	if (Path_Empty(path))
	  {
	   if (shape)
	    {
	     if (! Get_Shape(shape, SHAPE_EMPTY))
		shape = Size_Shape(shape, 0); /* OOM OK - shape valid, n=0 */
	    }
	    else
		shape = Empty_Shape();
	   Unlock_Cursor;
	   return shape;
	  }

	if (shape)
	  {
	   if ( !(Get_Shape(shape, SHAPE_EMPTY)) ) Size_Shape(shape, 0);
	   	/* OOM OK - as above ... */
	  }
	else
	   shape = Create_Shape(SHAPE_GENERIC, NULL);
/*
 * Set up for area shape pipeline
 */
	FB_curve_pipe = sh_fb_curve_disp;
	FB_pen.x = 0; FB_pen.y = 0;
	FB_xorg = 0; FB_yorg = 0;
	FB_curve_form = PATH_CURVE_BEZIER;	/* default to Bezier */
	FB_curve_order = 4;
	FB_ctx = NULL;
	End_Path(path);
	shape = area_shape(shape, path->path_data, astyle);
	Unlock_Cursor;
	return shape; 
}

/****
 *
 * pgon_close(shape, et, pstyle)
 * Close current polygon shape.
 * If the last vertex is not the same as the first vertex of the
 * current bound, we add another edge to close the polygon.
 *
 ****/
static POLY_EDGE *
pgon_close(shape, ep, pstyle)
/*    --needs--			 */
	SHAPE	shape;
FAST	POLY_EDGE *ep;		/* -> last edge */
	CTX_area_style pstyle;
{
/*    --calls--			 */
local	SHAPE	sh_fb_Area_Shape();
local	SHAPE	sh_fb_Quad_Shape();
local	SHAPE	sh_fb_Triangle_Shape();

/*    --uses--		 */
FAST	ET	et = FB_et;
	SHAPE temp_shape, pgon_shape;

/*
 * If the first vertex is not the same as the last,
 * add a closing edge to the polygon.
 */
	if (Empty_Et(et)) return (ep);		/* edge table empty? */
	Close_Bound(et, ep, &FB_pen); 
	End_Et(et);				/* terminate edge table */
/*
 * Make a SHAPE from this polygon and add it to the shape for
 * the entire polygon path.
 */
	assert(Get_Et(et, ET_CUR) > Get_Et(et, ET_START));
	switch (Get_Et(FB_et, ET_NEDGES))
	  {
	   case 3:
	   pgon_shape = sh_fb_Triangle_Shape(NULL,
			Get_Et(et, ET_START), pstyle);
	   break;

	   case 4:
	   pgon_shape = sh_fb_Quad_Shape(NULL, Get_Et(et, ET_START), pstyle);
	   break;

	   default:
	   pgon_shape =  sh_fb_Area_Shape(NULL, Get_Et(et, ET_START), pstyle);
	  }
	if (pgon_shape)
	  {
	   Union_Shape(shape, pgon_shape, shape);
	   Destroy_Obj(pgon_shape);
	  }
	Clear_Et(et);				/* initialize edge table */
	return (Get_Et(et, ET_CUR));
}

/****
 *
 * area_shape(shape, pptr, astyle)
 * Convert path to shape, assume path is in raster/screen coordinates.
 * We use fract coordinates throughout.
 *
 ****/
static SHAPE
area_shape(shape, pptr, astyle)
/*    --needs--			 */
	SHAPE	shape;		/* shape */
FAST	PATH_POINT *pptr;	/* -> current entry in path */
	CTX_area_style astyle;	/* area fill style */
{
/*    --uses--			 */
extern  TRANSFORM sh_identity_trans;
FAST	POLY_EDGE *et;
	POINT_2H p;

        Point_2D(&p, 0, 0);
	et = Get_Et(FB_et, ET_CUR);
	et->xstart.i = 0;
	et->ystart.i = 0;
	--pptr;
	FOREVER
	   switch ((++pptr)->b.t)
	     {
#ifndef NEWSHAPE
	      case PT_MOVE_B2D:			/* move absolute bin 2D */
	      p.x = pptr->b.x;
	      p.y = pptr->b.y;
	      goto bound;

	      case PT_MOVEREL_B2D:		/* move relative bin 2D */
	      p.x = pptr->b.x + FB_pen.x;
	      p.y = pptr->b.y + FB_pen.y;
	      goto bound;

	      case PT_LINE_B2D:			/* line absolute bin 2D */
	      p.x = pptr->b.x;
	      p.y = pptr->b.y;
	      goto edge;

	      case PT_LINEREL_B2D:		/* line relative bin 2D */
	      p.x = pptr->b.x + FB_pen.x;
	      p.y = pptr->b.y + FB_pen.y;
	      goto edge;

	      case PT_CURVE_B2D:
	      case PT_CURVE_B2H:
#endif /* NEWSHAPE */
	      case PT_CURVE_F2D:
	      case PT_CURVE_F2H:
	     {
	      PATH_POINT *tmp;

	      tmp = (*FB_curve_pipe)
			(pptr, sh_identity_trans, &FB_pen, 0, 0);
	      switch ((int) tmp)
		{
		 case NULL:
		 case ERR:
		 return;

		 default:
		 pptr = tmp - 1;
		 et = Get_Et(FB_et, ET_CUR);
		}
	     }
	      break;

	      case PT_MOVE_F2D:			/* move absolute flt 2D */
	      p.x = fractf(pptr->f.x);
	      p.y = fractf(pptr->f.y);

/*
 * If AREA_STYLE set to CLOSE_MOVE, close the current polygon before
 * starting a new bound. (Polygons cannot have holes in this mode).
 */
bound:
		 Close_Bound(FB_et, et, &FB_pen);
	      FB_pen.x = p.x;
	      FB_pen.y = p.y;
	      break;

	      case PT_MOVEREL_F2D:		/* move relative flt 2D */
	      p.x = fractf(pptr->f.x) + FB_pen.x;
	      p.y = fractf(pptr->f.y) + FB_pen.y;  
	      goto bound;

	      case PT_LINE_F2D:			/* line absolute flt 2D */
	      p.x = fractf(pptr->f.x);
	      p.y = fractf(pptr->f.y);
edge:
	      Point_Edge(et, &FB_pen, &p);
	      break;

	      case PT_LINEREL_F2D:		/* line relative flt 2D */
	      p.x = fractf(pptr->f.x) + FB_pen.x;
	      p.y = fractf(pptr->f.y) + FB_pen.y;  
	      goto edge;

	      case COL_INDEX:
	      case COL_RGB:
	      case COL_HSV:
	      break;

	      case PATH_CURVE:
	      FB_curve_form = ((PATH_ITEM_CURVE *) pptr)->form;
	      FB_curve_order = ((PATH_ITEM_CURVE *) pptr)->order;
	      break;

	      case PATH_CLOSE:
	      case PATH_CLOSE_SUB:
	      Close_Bound_Update(FB_et, et, &FB_pen);
	      break;

	      UNSUPPORTED_POINTS
	      default:
	      Error_Internal(SH_RND_BAD_PATH, "Area_Path: Illegal path item.");

	      case PATH_END:
	      pgon_close(shape, et, astyle);
	      return  shape;
	     }
}
