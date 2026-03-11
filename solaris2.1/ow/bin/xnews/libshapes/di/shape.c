#ident "@(#)shape.c	23.7 91/08/12 LIBSHAPES_DI SMI"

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
 *	 @@@   @   @   @@@   @@@@   @@@@@
 *	@      @   @  @   @  @   @  @
 *	 @@@   @@@@@  @@@@@  @@@@   @@@@
 *	    @  @   @  @   @  @      @
 *	 @@@   @   @  @   @  @      @@@@@
 *
 *	SHAPE Object Operators
 *
 ****/
#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "di/shape.h"
 
/*
 * STATICS
 */
	int	sh_shape_dbg;		/* debug flag */

#define	max(a,b) ((a) > (b) ? (a) : (b))

/****
 *
 * intersect(P11, P12, P21, P22)
 * Determines whether one line segment intersects another and how
 * Example for X direction (also works for Y)
 *
 * returns:
 *   Negative numbers for no intersection
 *
 *	-1		    P11-----P12
 *		P21-----P22
 *
 *	-4	     P11-----P12
 *		P22-----P21		(points out of order)
 *
 *	-7	     P11-----P12
 *		P22---------------P21	(points out of order)
 *
 *	-8	P11-----P12
 *		     P22-----P21	(points out of order)
 *
 *	-9	P11-----P12
 *			    P21-----P22
 *
 *   Positive numbers for intersection
 *
 *	2	     P11-----P12
 *		P21-----P22
 *
 *	3	     P11-----P12
 *		P21---------------P22
 *
 *	5	P11---------------P12
 *		     P21-----P22
 *
 *	6	P11-----P12
 *		     P21-----P22
 *
 ****/
#ifdef	notyet
static int
intersect(p11, p12, p21, p22)
FAST	ENTRY	p11, p12, p21, p22;
{
	if (p11 > p21)
	 {
	  if (p11 > p22) return -1;
	  if (p12 < p22) return 3;
	  return 2;
	 }
	if (p12 < p21)
	  {
	   if (p11 > p22) return -7;
	   if (p12 < p22) return -9;
	   return -8;
	  }
	if (p11 > p22) return -4;
	if (p12 < p22) return 6;
	return 5;
}
#endif

/****
 *
 * Intersect(p11, p12, p21, p22)
 * A fast version of intersect that returns 1 if the two segments
 * overlap and -1 if they don't overlap.
 *
 ****/
#define	Intersect(p11, p12, p21, p22)		\
	((((p11) < (p21) && (p12) < (p21)) ||	\
	  ((p21) < (p11) && (p22) < (p11))) ? -1 : 1)

/****
 *
 * sh_enclose(shape)
 * Finds the rectangle enclosing the given shape. Assumes the
 * shape is locked in memory.
 *
 * returns:
 *   Modifies the class_SHAPE structure at the start of the
 *   shape to contain the correct enclosing rectangle.
 *
 ****/

void
sh_enclose(shape)
/*    --needs--			 */
FAST	SHAPE	shape;		/* INP -> shape to examine */
{
FAST	ENTRY	*sptr;		/* -> shape data item */
FAST	ENTRY	t, xmin, xmax, ymin, ymax;

	assert(ShapeHasData(shape));
	sptr = Get_Shape(shape, shape_start);	/* -> start of data */
	xmax = SH_XMIN;				/* smallest possible max */
	xmin = SH_XMAX;				/* largest possible min */
	ymin = *sptr++;				/* (ymin, */
	if (ymin == Y_EOL)
	  return;
	ymax = *sptr++;				/*  ymax) */
	FOREVER
	  {
	   if ((t = *sptr) < xmin)		/* (xmin, */
	      xmin = t;
	   do
	      sptr += 2;
	   while (*sptr != X_EOL);
	   if ((t = *(sptr-1)) > xmax)		/*  xmax) */
	      xmax = t;
	   ++sptr;
	   if (*sptr++ == Y_EOL)		/* (ymin, */
	      break;
	   ymax = *sptr++;			/*  ymax) */
	  }
	shape->SHAPE_XMIN = xmin;		/* save values in shape */
	shape->SHAPE_XMAX = xmax;
	shape->SHAPE_YMIN = ymin;
	shape->SHAPE_YMAX = ymax;
}


/****
 *
 * Output(outptr, endptr, nentries, p1, p2)
 * Put the ENTRYs p1 and p2 into *outptr, if outptr would pass
 * endptr then double the size of newshape, and reset outptr
 * and endptr. Update the counter in nentries to reflect the
 * fact that we have added two ENTRYs.
 *
 ****/
#define	SHAPE_ZONE	2
#define	Output(outptr, endptr, nentries, p1, p2)			\
	{								\
	 if (outptr > endptr)						\
	  {								\
	   FAST Unsgn32 delta = outptr - (ENTRY *) newobj;		\
	   if (!(newobj = Extend_Obj(newobj, delta))) return (NULL);	\
	   outptr = (ENTRY *) newobj + delta;				\
	   endptr = (ENTRY *) ((char *) newobj +			\
		Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;		\
	  }								\
	 *outptr++ = p1; *outptr++ = p2; nentries += 2;			\
	}

/****
 *
 * Output1(outptr, endptr, nentries, p1)
 * Put the ENTRY p1 into *outptr, if outptr would pass
 * endptr then double the size of newshape, and reset outptr
 * and endptr.  Add one more ENTRY to the count in nentries.
 *
 ****/
#define	Output1(outptr, endptr, nentries, p1)				\
	{								\
	 if (outptr > endptr)						\
	  {								\
	   FAST Unsgn32 delta = outptr - (ENTRY *) newobj;		\
	   if (!(newobj = Extend_Obj(newobj, delta))) return (NULL);	\
	   outptr = (ENTRY *) newobj + delta;				\
	   endptr = (ENTRY *) ((char *) newobj +			\
		Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;		\
	  }								\
	 *outptr++ = p1; nentries += 1;					\
	}

/****
 *
 * OutputN(outptr, endptr, nentries, inptr, end)
 * Put all the ENTRYs starting at inptr into *outptr, until an
 * end ENTRY is seen.  If outptr would pass endptr then double
 * the size of newshape, and reset outptr and endptr.
 * Add the total number of ENTRYs moved to nentries.
 *
 ****/
#define	OutputN(outptr, endptr, nentries, inptr, end)			\
	{								\
	 do								\
	  {								\
	   nentries += 1;						\
	   if (outptr > endptr)						\
	     {								\
	      FAST Unsgn32 delta = outptr - (ENTRY *) newobj;		\
	      if (!(newobj = Extend_Obj(newobj, delta))) return (NULL);	\
	      outptr = (ENTRY *) newobj + delta;			\
	      endptr = (ENTRY *) ((char *) newobj +			\
			Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;	\
	    }								\
	  } while ((*outptr++ = *inptr++) != end);			\
	}

/****
 *
 * Xdiff(dstptr, xptr1, xptr2, label1, label2)
 * Compute the set difference between two lists of X ranges.
 * The ranges must be terminated by X_EOL.
 *
 * CASE 3
 *	      x11 ---- x12		x11 > x21 & x12 < x22
 *	 x21 -------------- x22
 *			|
 * CASE -1
 *			x11 ---- x12	x11 > x21 & x11 > x22
 * 	x21 ---- x22
 * CASE 2
 *		x11 -------- x12	x11 > x21 & x12 > x22
 * 	x21 -------- x22
 *		      |
 * CASE -9
 * 	x11 ---- x12			x11 < x21 & x12 < x21 & x12 < x22
 *			x21 ---- x22
 *	     ....
 * CASE -7 -8
 * 	x11 < x21 & x12 < x21 & x12 > x22
 * 	Incorrect data, X ranges out of order
 * CASE 6
 * 	x11 -------- x12		x11 < x21 & x12 > x21 & x11 < x22
 *	    x21 -------- x22
 *	     ....   |
 * CASE -4
 * 	x11 < x21 & x12 > x21 & x11 > x22
 * 	Incorrect data, X ranges out of order
 * CASE 5
 * 	x11 ------------ x12		x11 < x21 & x12 > x21 &
 *	     x21 ---- x22		x11 > x22 & x12 > x22
 *	     ....   |
 ****/
#define	Xdiff(dstptr, xptr1, xptr2, label1, label2)		\
{								\
FAST	ENTRY	*xsav1, *xsav2;					\
FAST	ENTRY	x11, x21, x12, x22;				\
FAST	int	nentries = 0;					\
								\
	xsav1 = xptr1; xsav2 = xptr2;				\
	x11 = *xptr1++; x12 = *xptr1++;				\
	x21 = *xptr2++; x22 = *xptr2++;				\
	FOREVER							\
	  {							\
	   if (x11 > x21)					\
	     {							\
	      if (x12 < x22)			/* case 3 */	\
		{ x21 = x12; goto label1; }			\
	      if (x11 > x22) goto label2;	/* case -1 */	\
	      x11 = x22; goto label2;		/* case 2 */	\
	     }							\
	   if (x12 < x21)					\
	      if (x12 < x22)			/* case -9 */	\
		{						\
		 if (x11 != x12)				\
		   {Output(dstptr, endptr, nentries, x11, x12);}\
		 goto label1;					\
		}						\
	      else goto err;			/* case -7,-8 */\
	   if (x12 < x22)			/* case 6 */	\
	     {							\
	      if (x11 != x21)					\
	        { Output(dstptr, endptr, nentries, x11, x21); }	\
	      x21 = x12; goto label1;				\
	     }							\
	   if (x11 > x22) goto err;		/* case -4 */	\
	   if (x11 != x21)			/* case 5 */	\
	     { Output(dstptr, endptr, nentries, x11, x21); }	\
	   x11 = x22;						\
label2:	   if ((x21 = *xptr2++) != X_EOL)			\
	    { x22 = *xptr2++; continue; }			\
	   if (x11 != x12)			/* End shape2 */\
	    { Output(dstptr, endptr, nentries, x11, x12); }	\
	   OutputN(dstptr, endptr, nentries, xptr1, X_EOL);	\
	   break;						\
label1:	   if ((x11 = *xptr1++) != X_EOL)			\
	     { x12 = *xptr1++; continue; }			\
	   Output1(dstptr, endptr, nentries, X_EOL);		\
	   break;						\
	  }							\
	if (nentries == 1) dstptr -= 3;	/* rem Y's if no X's */	\
	xptr1 = xsav1; xptr2 = xsav2;				\
}

/****
 *
 * Differ_Shape(shape1, shape2, dst)
 * Computes the shape resulting when all the areas defined in shape2
 * are removed from the areas defined by shape1 and stores the result
 * in dst. If dst is NULL, a new shape is created. In all
 * cases dst is returned.
 *
 * returns:
 *   shape1	    - if shape2 is NULL or if shape2 does not touch shape1
 *   shape1--shape2 - otherwise
 *
 ****/
static SHAPE
diff_shape(shape1, shape2, dst)
/*    --needs--			 */
	SHAPE	shape1;
	SHAPE	shape2;
	SHAPE	dst;
{
/*    --calls--			 */
local	void	sh_enclose();	/* compute bounding box */

/*    --uses--			 */
FAST	ENTRY	*dstptr;	/* UPD destination shape pointer */
FAST	ENTRY	*endptr;	/* UPD destination shape pointer */
FAST	ENTRY	*yptr1, *yptr2;
FAST	ENTRY	y11, y12, y21, y22;
FAST	Unsgn16  nentries;
	OBJID	newobj;		/* UPD output shape data area */
FAST	Unsgn16	n;
	SHAPE	org_dst=0;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Differ_Shape(0X%X, 0X%X)\n", shape1, shape2);
	if (sh_shape_dbg > 1)
	   { sh_verify_shape(shape1); sh_verify_shape(shape2); }
#endif
	nentries = shape1->SHAPE_SIZE;
	n = shape2->SHAPE_SIZE;
	if (nentries == 0)
	   return (dst) ? Size_Shape(dst, 0) : Empty_Shape(); /* OOM OK */
	if (n == 0)
	  { return (dst == shape1) ? dst : Copy_Shape(shape1, dst, 0, 0); } /* OOM OK */
	yptr1 = (ENTRY *) shape1;
	yptr2 = (ENTRY *) shape2;
	if ((Intersect(((SHAPE) yptr1)->SHAPE_XMIN,
		       ((SHAPE) yptr1)->SHAPE_XMAX,
		       ((SHAPE) yptr2)->SHAPE_XMIN,
		       ((SHAPE) yptr2)->SHAPE_XMAX) < 0) ||
	    (Intersect(((SHAPE) yptr1)->SHAPE_YMIN,
		       ((SHAPE) yptr1)->SHAPE_YMAX,
		       ((SHAPE) yptr2)->SHAPE_YMIN,
		       ((SHAPE) yptr2)->SHAPE_YMAX) < 0))
	  { return (dst == shape1) ? dst : Copy_Shape(shape1, dst, 0, 0); } /* OOM OK */
/*
 * Determine upper bound of destination shape size. For DIFFERENCE
 * we use the maximum size of the two shapes.
 * We create the shape if necessary.
 */
	if (nentries != SHAPE_NO_SIZE) yptr1 = &shape1->SHAPE_YMIN;
	else
	  {
	   yptr1 = Get_Shape(shape1, shape_start);
	   nentries = Get_Obj(yptr1, OBJ_SIZE);
	  }
	if (n != SHAPE_NO_SIZE) yptr2 = &shape2->SHAPE_YMIN;
	else
	  {
	   yptr2 = Get_Shape(shape2, shape_start);
	   n = Get_Obj(yptr2, OBJ_SIZE);
	  }
	if (nentries > n) n = nentries;
	if (n <= SHAPE_RECT_SIZE) n = SHAPE_LARGE_SIZE;

	if (!dst)
	   { if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n))) return (NULL); }
	else
	if ( (dst == shape1) || (dst == shape2) )
	   { 
	     org_dst = dst;
	     if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n)))
	        return (NULL);
	   }
	else
	if ( !Size_Shape(dst, n)) return (NULL);	/* OOM OK */
	dst->shape_flags = 0;
	newobj = dst->shape_obj;
	dstptr = (ENTRY *) newobj;
	endptr = (ENTRY *)
		((char *) newobj + Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;

	y11 = *yptr1++; y12 = *yptr1++;
	y21 = *yptr2++; y22 = *yptr2++;
	FOREVER
	  {
	   if (y11 > y21)
	     {
/* 3
 *      y11 ---- y12		y11 > y21 & y12 < y22
 * y21 -------------- y22
 *	    ....|
 *
 * Difference is xdiff of [y11..y12]. Then start looking from y12.
 * Advance shape 1.
 */
	     if (y12 < y22)			/* case 3 */
	      {
	       if (y11 != y12)
	        {
		 Output(dstptr, endptr, nentries, y11, y12);
	         Xdiff(dstptr, yptr1, yptr2, case3a, case3b);
	        }
	       y21 = y12;
	       goto next1;
	      }
/* -1
 *		y11 ---- y12	y11 > y21 & y11 > y22
 * y21 ---- y22
 *
 * Difference is NULL. Advance shape 2.
 */
	      if (y11 > y22) goto next2;	/* case -1 */

/* 2
 *	y11 -------- y12	y11 > y21 & y12 > y22
 *  y21 -------- y22
 *	    ...|
 *
 * Difference is xdiff of [y11..y22] Then move y11 down
 * to the y22 boundary.  Advance shape 2.
 */
	      if (y11 != y22)			/* case 2 */
	        {
		 Output(dstptr, endptr, nentries, y11, y22);
	         Xdiff(dstptr, yptr1, yptr2, case2a, case2b);
	        }
	      y11 = y22;
	      goto next2;
	     }

	   if (y12 < y21)
/* -9
 * y11 ---- y12			y11 < y21 & y12 < y21 & y12 < y22
 *		y21 ---- y22
 *     ....
 *
 * Difference is xdiff of [y11..y12]. 
 * The segment from y11..y12 has not been touched by shape2.
 * Output it as is and skip to the next shape1 y range.
 * Advance shape 1.
 */
	      if (y12 < y22)			/* case -9 */
		{
	         if (y11 != y12)
	           {
		    FAST ENTRY *tptr = yptr1;
		    Output(dstptr, endptr, nentries, y11, y12);
		    OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	           }
	         goto next1;
		}

/*
 * -7 -8
 * y11 < y21 & y12 < y21 & y12 > y22
 * Incorrect data, Y ranges out of order
 */
	      else goto err;			/* case -7, -8 */

/* 6
 * y11 -------- y12		y11 < y21 & y12 > y21 & y11 < y22
 *    y21 -------- y22
 *     ........
 *
 * Difference is [y11..y21] and xdiff of [y21..y12].
 * y21..y12.  Skip over the range y21..y12.
 * Advance shape 1.
 */
	   if (y12 < y22)			/* case 6 */
	     {
	      if (y11 != y21)
	        {
		 FAST ENTRY *tptr = yptr1;
		 Output(dstptr, endptr, nentries, y11, y21);
		 OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	        }
	      if (y21 != y12)
	        {
		 Output(dstptr, endptr, nentries, y21, y12);
	         Xdiff(dstptr, yptr1, yptr2, case6a, case6b);
	        }
	      y21 = y12;
	      goto next1;
	     }

/* -4
 * y11 < y21 & y12 > y21 & y11 > y22
 * Incorrect data, Y ranges out of order
 */
	   if (y11 > y22) goto err;		/* case -4 */

/* 5
 * y11 ------------ y12		y11 < y21 & y12 > y21 &
 *     y21 ---- y22		y11 > y22 & y12 > y22
 *     ........
 *
 * Difference is [y11..y21] and xdiff of [y21..y22].
 * y21..y22.  Then ignore the shape1 range from y11..y22.
 * Advance shape 2.
 */
	   if (y11 != y21)			/* case 5 */
	     {
	      FAST ENTRY *tptr = yptr1;
	      Output(dstptr, endptr, nentries, y11, y21);
	      OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	     }
	   if (y21 != y22)
	     {
	      Output(dstptr, endptr, nentries, y21, y22);
	      Xdiff(dstptr, yptr1, yptr2, case5a, case5b);
	     }
	   y11 = y22;
	   goto next2;

/*
 * Skip to next item in shape 2
 * If end of shape 2 is reached, copy the remainder of shape 1
 * There may be a fragment of shape 1 leftover from the previous difference
 * operation which must be copied to the destination along with the
 * rest of shape 1.
 */
next2:	   while (*yptr2++ != X_EOL)		/* skip remaining S2 X list */
		;
	   if ((y21 = *yptr2++) != Y_EOL)	/* if more Y's in S2 ... */
	    {
	     y22 = *yptr2++;			/* process them */
	     continue;
	    }
	   if (y11 != y12)			/* piece of Y range left? */
	     {
	      Output(dstptr, endptr, nentries, y11, y12);
	     }
	   else					/* no Y overlap? */
	      while (*yptr1++ != X_EOL)		/* skip current S1 X list */
		;
	   OutputN(dstptr, endptr, nentries, yptr1, Y_EOL);
	   break;

/*
 * Skip to next item in shape 1
 */
next1:	   while (*yptr1++ != X_EOL)
		;
	   if ((y11 = *yptr1++) != Y_EOL)
	    {
	     y12 = *yptr1++;
	     continue;
	    }
	   Output1(dstptr, endptr, nentries, Y_EOL);
	   break;
	  }
	dst->shape_obj = newobj;
	sh_enclose(dst);
	dst = Close_Shape(dst, dstptr);
	if (org_dst == shape1)
	   {
	    Copy_Shape(dst, shape1, 0, 0);
	    Destroy_Shape(dst);
	    return shape1;	/* OOM OK - Assume data present */
	   }
	if (org_dst == shape2)
	   {
	    Copy_Shape(dst, shape2, 0, 0);
	    Destroy_Shape(dst);
	    return shape2;	/* OOM OK - Assume data present */
	   }
	return dst;

err:	Error_Internal(SH_SHAPE_YORDER, "Differ_Shape: Y lists out of order.");
	Destroy_Shape(dst);
	return (NULL);
}

/****
 *
 * Xunion(dstptr, xptr1, xptr2, label1, label2)
 * Compute the set union between two lists of X ranges.
 * The ranges must be terminated by X_EOL.
 *
 * CASE 3
 *	      x11 ---- x12		x11 > x21 & x12 < x22
 *	 x21 -------------- x22
 *	 Don't output anything. Take x22 as xmax for this segment.
 * CASE -1
 *			x11 ---- x12	x11 > x21 & x11 > x22
 *	 x21 ---- x22
 *	 Output xmin..xmax. Then get the next item in shape1.
 * CASE 2
 *		x11 ---- x12		x11 > x21 & x12 > x22
 *	 x21 ---- x22
 *	 We now have x12 as the rightmost extent. Skip to next extent of shape2.
 * CASE -9
 *	x11 ---- x12			x11 < x21 & x12 < x21 & x12 < x22
 *			x21 ---- x22
 *	 We now have x12 as the rightmost extent. Output the range
 *	 from xmin..xmax. Skip to the next extent of shape1.
 * CASE -7 -8
 *	 x11 < x21 & x12 < x21 & x12 > x22
 *	 Incorrect data, X ranges out of order
 * CASE 6
 *	 x11 ---- x12			x11 < x21 & x12 > x21 & x11 < x22
 *	    x21 ---- x22
 *	 We now have x22 as the rightmost extent.
 *	 Skip to next item in shape1.
 * CASE -4
 *	 x11 < x21 & x12 > x21 & x11 > x22
 *	 Incorrect data, X ranges out of order
 * CASE 5
 *	 x11 ------------ x12		x11 < x21 & x12 > x21 &
 *	     x21 ---- x22		x11 > x22 & x12 > x22
 *	 We now have x12 as the righmost extent.
 *	 Skip to next item in shape2.
 *
 ****/
#define	Xunion(dstptr, xptr1, xptr2, label1, label2)		\
{								\
FAST	ENTRY	*xtmp1, *xtmp2;					\
FAST	ENTRY	x11, x12, x21, x22, xmin, xmax;			\
FAST	int	nentries = 0;					\
								\
	xtmp1 = xptr1; xtmp2 = xptr2;				\
	x11 = *xptr1++; x12 = *xptr1++;				\
	x21 = *xptr2++; x22 = *xptr2++;				\
	xmin = (x11 < x21) ? x11 : x21;		/* leftmost */	\
								\
	FOREVER							\
	  {							\
	   if (x11 > x21)					\
	     {							\
	      if (x12 < x22)			/* case 3 */	\
		{ xmax = x22; goto label1; }			\
	      if (x11 > x22)			/* case -1 */	\
		{						\
		 xmax = x22;					\
		 if (xmin != xmax)				\
		   {Output(dstptr, endptr, nentries, xmin, xmax);}\
		 if ((x21 = *xptr2++) != X_EOL)			\
		   {						\
		    x22 = *xptr2++;				\
		    xmin = (x11 < x21) ? x11 : x21;		\
		    continue;					\
		   }						\
		 if (x11 != x12)				\
		   {Output(dstptr, endptr, nentries, x11, x12);}\
		 OutputN(dstptr, endptr, nentries, xptr1, X_EOL);\
		 break;						\
		}						\
	      xmax = x12;			/* case 2 */	\
	      goto label2;					\
	     }							\
	   if (x12 < x21)					\
	      if (x12 < x22)			/* case -9 */	\
		{						\
		 xmax = x12;					\
		 if (xmin != xmax)				\
		   {Output(dstptr, endptr, nentries, xmin, xmax);}\
		 if ((x11 = *xptr1++) != X_EOL)			\
		   {						\
		    x12 = *xptr1++;				\
		    xmin = (x11 < x21) ? x11 : x21;		\
		    continue;					\
		   }						\
		 if (x21 != x22)				\
		   {Output(dstptr, endptr, nentries, x21, x22);}\
		 OutputN(dstptr, endptr, nentries, xptr2, X_EOL);\
		 break;						\
		}						\
	      else goto err;			/* case -7,-8 */\
	   if (x12 < x22)			/* case 6 */	\
	     { xmax = x22; goto label1; }			\
	   if (x11 > x22) goto err;		/* case -4 */	\
	   xmax = x12;				/* case 5 */	\
label2:	   if ((x21 = *xptr2++) != X_EOL)			\
	    { x22 = *xptr2++; continue; }			\
	   if (xmin != xmax)					\
	    { Output(dstptr, endptr, nentries, xmin, xmax); }	\
	   OutputN(dstptr, endptr, nentries, xptr1, X_EOL);	\
	   break;						\
label1:	   if ((x11 = *xptr1++) != X_EOL)			\
	    { x12 = *xptr1++; continue; }			\
	   if (xmin != xmax)					\
	    { Output(dstptr, endptr, nentries, xmin, xmax); }	\
	   OutputN(dstptr, endptr, nentries, xptr2, X_EOL);	\
	   break;						\
	  }							\
	xptr1 = xtmp1; xptr2 = xtmp2;				\
}

/****
 *
 * Union_Shape(shape1, shape2, dst)
 * Computes the shape resulting when all the areas defined in shape2
 * are added to the areas defined by shape1 and stored in newshape. If
 * newshape is NULL, a new shape is created.  
 *
 * returns:
 * 	new shape 
 * 
 *
 ****/
static SHAPE
union_shape(shape1, shape2, dst)
/*    --needs--			 */
	SHAPE	shape1;
	SHAPE	shape2;
	SHAPE	dst;
{
/*    --calls--			 */
local	void	sh_enclose();	/* compute bounding box */

/*    --uses--			 */
FAST	ENTRY	*dstptr;	/* UPD destination shape pointer */
FAST	ENTRY	*endptr;	/* UPD destination shape pointer */
FAST	ENTRY	*yptr1, *yptr2;
FAST	ENTRY	y11, y12, y21, y22;
FAST	Unsgn16	nentries, n;
	OBJID	newobj;
	SHAPE	org_dst = 0;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Union_Shape(0X%X, 0X%X)\n", shape1, shape2);
	if (sh_shape_dbg > 1)
	   { sh_verify_shape(shape1); sh_verify_shape(shape2); }
#endif
	if (Get_Shape(shape1, SHAPE_EMPTY))	/* shape 1 null? */
	    return (dst == shape2) ? shape2 : Copy_Shape(shape2, dst, 0, 0); /* OOM OK */
	if (Get_Shape(shape2, SHAPE_EMPTY))	/* shape 2 null? */
	    return (dst == shape1) ? shape1 : Copy_Shape(shape1, dst, 0, 0); /* OOM OK */
/*
 * Determine upper bound of destination shape size. For UNION
 * it is the maximum of the two input shapes.
 */
	if ((nentries = shape1->SHAPE_SIZE) != SHAPE_NO_SIZE)
	   yptr1 = &shape1->SHAPE_YMIN;
	else
	  {
	   yptr1 = Get_Shape(shape1, shape_start);
	   nentries = Get_Obj(yptr1, OBJ_SIZE);
	  }
	if ((n = shape2->SHAPE_SIZE) != SHAPE_NO_SIZE)
	   yptr2 = &shape2->SHAPE_YMIN;
	else
	  {
	   yptr2 = Get_Shape(shape2, shape_start);
	   n = Get_Obj(yptr2, OBJ_SIZE);
	  }
	if (nentries > n) n = nentries;
	if (n <= SHAPE_RECT_SIZE) n = SHAPE_LARGE_SIZE;

	if (!dst)
	   { if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n))) return (NULL); }
	else
	if ( (dst == shape1) || (dst == shape2) )
	   { 
	     org_dst = dst;
	     if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n))) return (NULL);
	   }
	else
	if ( !Size_Shape(dst, n)) return (NULL);	/* OOM OK */

	dst->shape_flags = 0;
	newobj = dst->shape_obj;
	dstptr = (ENTRY *) newobj;
	endptr = (ENTRY *)
		((char *) newobj + Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;
	y11 = *yptr1++; y12 = *yptr1++;		/* get initial Y's */
	y21 = *yptr2++; y22 = *yptr2++;

	FOREVER
	  {
	   if (y11 > y21)
	     {
/* 3
 *      y11 ---- y12		y11 > y21 & y12 < y22
 * y21 -------------- y22
 *
 * Output y21..y11 then xunion of y11..y12. Then start from y12.
 */
	     if (y12 < y22)			/* case 3 */
	      {
	       if (y21 != y11)
		{
		 FAST ENTRY *tptr = yptr2;
		 Output(dstptr, endptr, nentries, y21, y11);
		 OutputN(dstptr, endptr, nentries, tptr, X_EOL);
		}
	       if (y11 != y12)
	        {
		 Output(dstptr, endptr, nentries, y11, y12);
		 Xunion(dstptr, yptr1, yptr2, case3a, case3b);
	        }
	       y21 = y12;
	       goto next1;
	      }
/* -1
 *		y11 ---- y12	y11 > y21 & y11 > y22
 * y21 ---- y22
 *
 * Output y21..y22 and skip to the next item i shape2.
 */
	      if (y11 > y22)			/* case -1 */
		{
		 if (y21 != y22)
		  {
		   FAST ENTRY *tptr = yptr2;
		   Output(dstptr, endptr, nentries, y21, y22);
		   OutputN(dstptr, endptr, nentries, tptr, X_EOL);
		  }
		 goto next2;
		}

/* 2
 *	y11 ---- y12		y11 > y21 & y12 > y22
 * y21 ---- y22
 *
 * Output the range y21..y11 then output the xunion of the range
 * y11..y22.  Skip to the next item in shape2.
 */
	      if (y21 != y11)			/* case 2 */
		{
		 FAST ENTRY *tptr = yptr2;
		 Output(dstptr, endptr, nentries, y21, y11);
		 OutputN(dstptr, endptr, nentries, tptr, X_EOL);
		}
	      if (y11 != y22)
	        {
		 Output(dstptr, endptr, nentries, y11, y22);
		 Xunion(dstptr, yptr1, yptr2, case2a, case2b);
	        }
	      y11 = y22;
	      goto next2;
	     }

	   if (y12 < y21)
/* -9
 * y11 ---- y12			y11 < y21 & y12 < y21 & y12 < y22
 *		y21 ---- y22
 *
 * The segment from y11..y12 has not been touched by shape2.
 * Output it as is and skip to the next shape1 y range.
 * and skip to next item in shape1.
 */
	      if (y12 < y22)			/* case -9 */
		{
	         if (y11 != y12)
	           {
		    FAST ENTRY *tptr = yptr1;
		    Output(dstptr, endptr, nentries, y11, y12);
		    OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	           }
	         goto next1;
		}

/*
 * -7 -8
 * y11 < y21 & y12 < y21 & y12 > y22
 * Incorrect data, Y ranges out of order
 */
	      else goto err;			/* case -7, -8 */

/* 6
 * y11 ---- y12			y11 < y21 & y12 > y21 & y11 < y22
 *    y21 ---- y22
 *
 * Output y11 to y21 as is.  Then output the xunion of the range
 * y21..y12.  Skip over the range y21..y12 and skip to next item
 * in shape1.
 */
	   if (y12 < y22)			/* case 6 */
	     {
	      if (y11 != y21)
	        {
		 FAST ENTRY *tptr = yptr1;
		 Output(dstptr, endptr, nentries, y11, y21);
		 OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	        }
	      if (y21 != y12)
	        {
		 Output(dstptr, endptr, nentries, y21, y12);
		 Xunion(dstptr, yptr1, yptr2, case6a, case6b);
	        }
	      y21 = y12;
	      goto next1;
	     }

/* -4
 * y11 < y21 & y12 > y21 & y11 > y22
 * Incorrect data, Y ranges out of order
 */
	   if (y11 > y22) goto err;		/* case -4 */

/* 5
 * y11 ------------ y12		y11 < y21 & y12 > y21 &
 *     y21 ---- y22		y11 > y22 & y12 > y22
 *
 * Output from y11..y21 as is. Then output the xunion of the range
 * y21..y22.  Then start from y22.  Skip to next item in shape2.
 */
	   if (y11 != y21)			/* case 5 */
	     {
	      FAST ENTRY *tptr = yptr1;
	      Output(dstptr, endptr, nentries, y11, y21);
	      OutputN(dstptr, endptr, nentries, tptr, X_EOL);
	     }
	   if (y21 != y22)
	     {
	      Output(dstptr, endptr, nentries, y21, y22);
	      Xunion(dstptr, yptr1, yptr2, case5a, case5b);
	     }
	   y11 = y22;
	   goto next2;

/*
 * Skip to next item in shape 2
 */
next2:	   while (*yptr2++ != X_EOL)		/* scan to next record */
		;
	   if ((y21 = *yptr2++) != Y_EOL)
	     {
	      y22 = *yptr2++;
	      continue;
	     }
	   if (y11 != y12)
	     {
	      Output(dstptr, endptr, nentries, y11, y12);
	     }
	   else
	     while (*yptr1++ != X_EOL)		/* skip current record */
		;
	   OutputN(dstptr, endptr, nentries, yptr1, Y_EOL);
	   break;

/*
 * Skip to next item in shape 1
 */
next1:	   while (*yptr1++ != X_EOL)		/* scan to next record */
		;
	   if ((y11 = *yptr1++) != Y_EOL)
	     {
	      y12 = *yptr1++;
	      continue;
	     }
	   if (y21 != y22)
	     {
	      Output(dstptr, endptr, nentries, y21, y22);
	     }
	   else
	     while (*yptr2++ != X_EOL)
		;
	   OutputN(dstptr, endptr, nentries, yptr2, Y_EOL);
	   break;
	  }
	dst->shape_obj = newobj;
	sh_enclose(dst);
	dst = Close_Shape(dst, dstptr);
	if (org_dst == shape1)
	   {
	    Copy_Shape(dst, shape1, 0, 0); /* OOM OK - Assume data present */
	    Destroy_Shape(dst);
	    return shape1;
	   }
	if (org_dst == shape2)
	   {
	    Copy_Shape(dst, shape2, 0, 0); /* OOM OK - Assume data present */
	    Destroy_Shape(dst);
	    return shape2;
	   }
	return dst;

err:	Error_Internal(SH_SHAPE_YORDER, "Union_Shape: Y lists out of order.");
	Destroy_Shape(dst);
	return (NULL);
}

/****
 *
 * Xinter(dstptr, xptr1, xptr2, label1, label2)
 * Compute the set intersection between two lists of X ranges.
 * The ranges must be terminated by X_EOL.
 *
 * CASE 3
 *	     x11 ---- x12		x11 > x21 & x12 < x22
 *	x21 -------------- x22
 * 	Output x11..x12. Then start looking from x12.
 * CASE -1
 *			x11 ---- x12	x11 > x21 & x11 > x22
 *	x21 ---- x22
 *	Don't output anything. Skip to next item in shape2.
 * CASE 2
 *		x11 ---- x12		x11 > x21 & x12 > x22
 *	x21 ---- x22
 *	Output x11..x22. The start looking from x22.  Skip to next shape2.
 * CASE -9
 *	x11 ---- x12			x11 < x21 & x12 < x21 & x12 < x22
 *			x21 ---- x22
 *	Don't output anything. Skip to the next item in shape1.
 * CASE -7 -8
 *	x11 < x21 & x12 < x21 & x12 > x22
 *	Incorrect data, X ranges out of order
 * CASE 6
 *	x11 ---- x12			x11 < x21 & x12 > x21 & x11 < x22
 *	    x21 ---- x22
 *	Output x21..x12. Start from x12.  Skip to next item in shape1.
 * CASE -4
 *	x11 < x21 & x12 > x21 & x11 > x22
 *	Incorrect data, X ranges out of order
 * CASE 5
 *	x11 ------------ x12		x11 < x21 & x12 > x21 &
 *	    x21 ---- x22		x11 > x22 & x12 > x22
 *	Output from x21..x22. Start from x22.  Skip to next item in shape2.
 *
 ****/
#define	Xinter(dstptr, xptr1, xptr2, label1, label2)		\
{								\
FAST	ENTRY	*xsav1, *xsav2;					\
FAST	ENTRY	x11, x12, x21, x22;				\
FAST	int	nentries = 0;					\
								\
	xsav1 = xptr1; xsav2 = xptr2;				\
	x11 = *xptr1++; x12 = *xptr1++;				\
	x21 = *xptr2++; x22 = *xptr2++;				\
	FOREVER							\
	  {							\
	   if (x11 > x21)					\
	     {							\
	      if (x12 < x22)			/* case 3 */	\
		{						\
		 if (x11 != x12)				\
		  {Output(dstptr, endptr, nentries, x11, x12);}	\
		 x21 = x12;					\
		 goto label1;					\
		}						\
	      if (x11 > x22) goto label2;	/* case -1 */	\
	      if (x11 != x22)			/* case 2 */	\
		{ Output(dstptr, endptr, nentries, x11, x22); }	\
	      x11 = x22;					\
	      goto label2;					\
	     }							\
	   if (x12 < x21)					\
	      if (x12 < x22)			/* case -9 */	\
		 goto label1;					\
	      else goto err;			/* case -7,-8 */\
	   if (x12 < x22)			/* case 6 */	\
	     {							\
	      if (x21 != x12)					\
	        { Output(dstptr, endptr, nentries, x21, x12); }	\
	      x21 = x12;					\
	      goto label1;					\
	     }							\
	   if (x11 > x22) goto err; 		/* case -4 */	\
	   if (x21 != x22)			/* case 5 */	\
	     { Output(dstptr, endptr, nentries, x21, x22); }	\
	   x11 = x22;						\
label2:	   if ((x21 = *xptr2++) == X_EOL) break;		\
	   x22 = *xptr2++;					\
	   continue;						\
label1:	   if ((x11 = *xptr1++) == X_EOL) break;		\
	   x12 = *xptr1++;					\
	  }							\
	if (nentries == 0) dstptr -= 2;				\
	else { Output1(dstptr, endptr, nentries, X_EOL); }	\
	xptr1 = xsav1; xptr2 = xsav2;				\
}

/****
 *
 * Intersect_Shape(shape1, shape2, dst)
 * Computes the shape resulting from all the areas where shape1 is
 * overlapped by the areas in shape2 and store in newshape. If newshape
 * is NULL, a new shape is created.  In all cases newshape is returned.
 *
 * returns:
 *   NULL	    - if shape1 does not overlap shape2
 *   shape1+shape2  - otherwise
 *
 ****/
static SHAPE
intersect_shape(shape1, shape2, dst)
/*    --needs--			 */
	SHAPE	shape1;
	SHAPE	shape2;
	SHAPE	dst;
{
/*    --calls--			 */
local	void	sh_enclose();	/* compute bounding box */

/*    --uses--			 */
FAST	ENTRY	*dstptr;	/* UPD destination shape pointer */
FAST	ENTRY	*endptr;	/* UPD destination shape pointer */
FAST	ENTRY	*yptr1, *yptr2;
FAST	ENTRY	y11, y12, y21, y22;
/* FAST */	Unsgn16	nentries;
	OBJID	newobj;		/* UPD output shape data area */
/* FAST */	Unsgn16	n;
	SHAPE	org_dst = 0;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Intersect_Shape(0X%X, 0X%X)\n", shape1, shape2);
	if (sh_shape_dbg > 1)
	   { sh_verify_shape(shape1); sh_verify_shape(shape2); }
#endif
/*
 * Check all the trivial reject cases:
 *  If either shape is empty the result is empty
 *  If the bounding boxes do not touch the result is empty
 *
 * Check the trivial accept case:
 *  If either shape is a rectangle and the bounding box
 *     of the other is entirely inside we can copy the shape
 */
	nentries = shape1->SHAPE_SIZE;
	n = shape2->SHAPE_SIZE;

	if ((nentries == 0) || (n == 0))
	    return ( (dst) ? Size_Shape(dst,0) : Empty_Shape()); /* OOM OK */

	if (nentries <= SHAPE_RECT_SIZE)
	  {
	   if (shape1->SHAPE_XMIN <= shape2->SHAPE_XMIN &&
	       shape1->SHAPE_XMAX >= shape2->SHAPE_XMAX &&
	       shape1->SHAPE_YMIN <= shape2->SHAPE_YMIN &&
	       shape1->SHAPE_YMAX >= shape2->SHAPE_YMAX)
	     return (dst == shape2) ? dst: Copy_Shape(shape2, dst, 0, 0); /* OOM OK */
	   yptr1 = &shape1->SHAPE_YMIN;
	  }
	else
	  {
	   yptr1 = Get_Shape(shape1, shape_start);
	   nentries = Get_Obj(yptr1, OBJ_SIZE);
	  }
	if (n <= SHAPE_RECT_SIZE)
	  {
	   if (shape2->SHAPE_XMIN <= shape1->SHAPE_XMIN &&
	       shape2->SHAPE_XMAX >= shape1->SHAPE_XMAX &&
	       shape2->SHAPE_YMIN <= shape1->SHAPE_YMIN &&
	       shape2->SHAPE_YMAX >= shape1->SHAPE_YMAX)
	     return (dst == shape1) ? dst : Copy_Shape(shape1, dst, 0, 0); /* OOM OK */
	   yptr2 = &shape2->SHAPE_YMIN;
	  }
	else
	  {
	   yptr2 = Get_Shape(shape2, shape_start);
	   n = Get_Obj(yptr2, OBJ_SIZE);
	  }
	if ((Intersect(shape1->SHAPE_XMIN, shape1->SHAPE_XMAX,
		       shape2->SHAPE_XMIN, shape2->SHAPE_XMAX) < 0) ||
	    (Intersect(shape1->SHAPE_YMIN, shape1->SHAPE_YMAX,
		       shape2->SHAPE_YMIN, shape2->SHAPE_YMAX) < 0))
	   return ( (dst) ? Size_Shape(dst,0) : Empty_Shape()); /* OOM OK */
/*
 * If an output shape exists just start using it.  Otherwise create
 * an unreferenced (Temp) shape which is the maximum size of the
 * two input shapes.
 */
	if (nentries > n) n = nentries;
	if (n <= SHAPE_RECT_SIZE) n = SHAPE_LARGE_SIZE;

	if (!dst)
	   { if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n))) return (NULL); }
	else
	if ( (dst == shape1) || (dst == shape2) )
	   { 
	     org_dst = dst;
	     if ( !(dst = Create_Shape(SHAPE_FIXSIZE, n))) return (NULL);
	   }
	else
	if ( !Size_Shape(dst, n)) return (NULL); /* OOM OK */

	dst->shape_flags = 0;
	newobj = dst->shape_obj;
	dstptr = (ENTRY *) newobj;
	endptr = (ENTRY *)
		((char *) newobj + Get_Obj(newobj, OBJ_SIZE)) - SHAPE_ZONE;
	y11 = *yptr1++; y12 = *yptr1++;
	y21 = *yptr2++; y22 = *yptr2++;
	FOREVER
	  {
	   if (y11 > y21)
	     {
/* 3
 *      y11 ---- y12		y11 > y21 & y12 < y22
 * y21 -------------- y22
 *
 * Output xinter of y11..y12. Then start from y12.
 */
	     if (y12 < y22)			/* case 3 */
	      {
	       if (y11 != y12)
	        {
		 Output(dstptr, endptr, nentries, y11, y12);
	         Xinter(dstptr, yptr1, yptr2, case3a, case3b);
	        }
	       y21 = y12;
	       goto next1;
	      }
/* -1
 *		y11 ---- y12	y11 > y21 & y11 > y22
 * y21 ---- y22
 *
 * Output nothing. Skip to the next shape2.
 */
	      if (y11 > y22)			/* case -1 */
		 goto next2;

/* 2
 *	y11 ---- y12		y11 > y21 & y12 > y22
 * y21 ---- y22
 *
 * Output the xinter of the range y11..y22.  Start from y22.
 * Skip to the next item in shape2.
 */
	      if (y11 != y22)			/* case 2 */
	        {
		 Output(dstptr, endptr, nentries, y11, y22);
	         Xinter(dstptr, yptr1, yptr2, case2a, case2b);
	        }
	      y11 = y22;
	      goto next2;
	     }

	   if (y12 < y21)
/* -9
 * y11 ---- y12			y11 < y21 & y12 < y21 & y12 < y22
 *		y21 ---- y22
 *
 * Output nothing. Skip to the next shape1.
 */
	      if (y12 < y22)			/* case -9 */
	         goto next1;

/*
 * -7 -8
 * y11 < y21 & y12 < y21 & y12 > y22
 * Incorrect data, Y ranges out of order
 */
	      else goto err;			/* case -7, -8 */

/* 6
 * y11 ---- y12			y11 < y21 & y12 > y21 & y11 < y22
 *    y21 ---- y22
 *
 * Output the xinter of y21..y12.  Start from y12.
 * Skip to the next item in shape1.
 */
	   if (y12 < y22)			/* case 6 */
	     {
	      if (y21 != y12)
	        {
		 Output(dstptr, endptr, nentries, y21, y12);
	         Xinter(dstptr, yptr1, yptr2, case6a, case6b);
	        }
	      y21 = y12;
	      goto next1;
	     }

/* -4
 * y11 < y21 & y12 > y21 & y11 > y22
 * Incorrect data, Y ranges out of order
 */
	   if (y11 > y22) goto err;		/* case -4 */

/* 5
 * y11 ------------ y12		y11 < y21 & y12 > y21 &
 *     y21 ---- y22		y11 > y22 & y12 > y22
 *
 * Output the xinter for the range y21..y22.  Start from y22.
 * Skip to next item in shape2.
 */
	   if (y21 != y22)			/* case 5 */
	     {
	      Output(dstptr, endptr, nentries, y21, y22);
	      Xinter(dstptr, yptr1, yptr2, case5a, case5b);
	     }
	   y11 = y22;
	   goto next2;

/*
 * Skip to next item in shape 2
 */
next2:	   while (*yptr2++ != X_EOL)		/* skip to next record */
		;
	   if ((y21 = *yptr2++) != Y_EOL)
	    {
	     y22 = *yptr2++;
	     continue;
	    }
	   break;

/*
 * Skip to next item in shape 1
 */
next1:	   while (*yptr1++ != X_EOL)		/* skip to next record */
		;
	   if ((y11 = *yptr1++) != Y_EOL)
	    {
	     y12 = *yptr1++;
	     continue;
	    }
	   break;
	  }
	Output1(dstptr, endptr, nentries, Y_EOL);
	dst->shape_obj = newobj;
	sh_enclose(dst);
	dst = Close_Shape(dst, dstptr);
	if (org_dst == shape1)
	   {
	    Copy_Shape(dst, shape1, 0, 0);
	    Destroy_Shape(dst);
	    return shape1;	/* OOM OK - Assume data present */
	   }
	if (org_dst == shape2)
	   {
	    Copy_Shape(dst, shape2, 0, 0);
	    Destroy_Shape(dst);
	    return shape2;	/* OOM OK - Assume data present */
	   }
	return dst;

err:	Error_Internal(SH_SHAPE_YORDER, "Intersect_Shape: Y lists out of order.");
	Destroy_Shape(dst);
	return (NULL);
}

/****
 *
 * Xoverlap()
 * Determine if the X ranges of the two shapes overlap.
 * The ranges must be terminated by X_EOL.
 *
 * CASE 3
 *	     x11 ---- x12		x11 > x21 & x12 < x22
 *	x21 -------------- x22
 * CASE -1
 *			x11 ---- x12	x11 > x21 & x11 > x22
 *	x21 ---- x22
 *	Skip to next item in shape2.
 * CASE 2
 *		x11 ---- x12		x11 > x21 & x12 > x22
 *	   x21 ---- x22
 * CASE -9
 *	x11 ---- x12			x11 < x21 & x12 < x21 & x12 < x22
 *			x21 ---- x22
 *	Skip to the next item in shape1.
 * CASE -7 -8
 *	x11 < x21 & x12 < x21 & x12 > x22
 *	Incorrect data, X ranges out of order
 * CASE 6
 *	x11 ---- x12			x11 < x21 & x12 > x21 & x11 < x22
 *	   x21 ---- x22
 * CASE -4
 *	x11 < x21 & x12 > x21 & x11 > x22
 *	Incorrect data, X ranges out of order
 * CASE 5
 *	x11 ------------ x12		x11 < x21 & x12 > x21 &
 *	    x21 ---- x22		x11 > x22 & x12 > x22
 *
 ****/
#define	Xoverlap(xptr1, xptr2, label1, label2)			\
{								\
FAST	ENTRY	*xsav1, *xsav2;					\
FAST	ENTRY	x11, x12, x21, x22;				\
								\
	xsav1 = xptr1; xsav2 = xptr2;				\
	x11 = *xptr1++; x12 = *xptr1++;				\
	x21 = *xptr2++; x22 = *xptr2++;				\
	FOREVER							\
	  {							\
	   if (x11 > x21)					\
	     {							\
	      if (x12 < x22)			/* case 3 */	\
		{						\
		 if (x11 != x12) goto yes;			\
		 x21 = x12;					\
		 goto label1;					\
		}						\
	      if (x11 > x22) goto label2;	/* case -1 */	\
	      if (x11 != x22) goto yes;		/* case 2 */	\
	      x11 = x22;					\
	      goto label2;					\
	     }							\
	   if (x12 < x21)					\
	      if (x12 < x22) goto label1;	/* case -9 */	\
	      else goto err;			/* case -7,-8 */\
	   if (x12 < x22)			/* case 6 */	\
	     {							\
	      if (x21 != x12) goto yes;				\
	      x21 = x12;					\
	      goto label1;					\
	     }							\
	   if (x11 > x22) goto err; 		/* case -4 */	\
	   if (x21 != x22) goto yes;		/* case 5 */	\
	   x11 = x22;						\
label2:	   if ((x21 = *xptr2++) == X_EOL) break;		\
	   x22 = *xptr2++;					\
	   continue;						\
label1:	   if ((x11 = *xptr1++) == X_EOL) break;		\
	   x12 = *xptr1++;					\
	  }							\
	xptr1 = xsav1; xptr2 = xsav2;				\
}

/****
 *
 * Overlap_Shape(shape1, shape2)
 * Determines whether shape1 and shape2 overlap.
 *
 * returns:
 *   0 = shape1 does NOT overlap shape2
 *   non-zero = shapes overlap
 *
 ****/
static int
overlap_shape(shape1, shape2)
/*    --needs--			 */
	SHAPE	shape1;
	SHAPE	shape2;
{
/*    --uses--			  */
FAST	ENTRY	*yptr1, *yptr2;
FAST	ENTRY	y11, y12, y21, y22;

#ifdef	DEBUG
	if (sh_shape_dbg)
	   eprintf("Overlap_Shape(0X%X, 0X%X)\n", shape1, shape1);
	if (sh_shape_dbg > 1)
	   { sh_verify_shape(shape1); sh_verify_shape(shape2); }
#endif
	if (Get_Shape(shape1, SHAPE_EMPTY) || Get_Shape(shape2, SHAPE_EMPTY))
	   return (NO);
	yptr1 = (ENTRY *) shape1;
	yptr2 = (ENTRY *) shape2;
	if ((Intersect(((SHAPE) yptr1)->SHAPE_XMIN,
		       ((SHAPE) yptr1)->SHAPE_XMAX,
		       ((SHAPE) yptr2)->SHAPE_XMIN,
		       ((SHAPE) yptr2)->SHAPE_XMAX) < 0) ||
	    (Intersect(((SHAPE) yptr1)->SHAPE_YMIN,
		       ((SHAPE) yptr1)->SHAPE_YMAX,
		       ((SHAPE) yptr2)->SHAPE_YMIN,
		       ((SHAPE) yptr2)->SHAPE_YMAX) < 0))
	   return (NO);

	yptr1 = Get_Shape(shape1, shape_data);
	yptr2 = Get_Shape(shape2, shape_data);
	y11 = *yptr1++; y12 = *yptr1++;
	y21 = *yptr2++; y22 = *yptr2++;

	FOREVER
	  {
	   if (y11 > y21)
	     {
/* 3
 *      y11 ---- y12		y11 > y21 & y12 < y22
 * y21 -------------- y22
 *
 * Start looking from y12. Skip to next item in shape1.
 */
	     if (y12 < y22)			/* case 3 */
	      {
	       if (y11 != y12)
	        {
	         Xoverlap(yptr1, yptr2, case3a, case3b);
						/* if (Xoverlap) goto yes */
	        }
	       y21 = y12;
	       goto next1;
	      }
/* -1
 *		y11 ---- y12	y11 > y21 & y11 > y22
 * y21 ---- y22
 *
 * Skip to the next shape2.
 */
	      if (y11 > y22)			/* case -1 */
		 goto next2;

/* 2
 *	y11 ---- y12		y11 > y21 & y12 > y22
 * y21 ---- y22
 *
 * Start from y22. Skip to the next item in shape2.
 */
	      if (y11 != y22)			/* case 2 */
	        {
	         Xoverlap(yptr1, yptr2, case2a, case2b);
						/* if (Xoverlap) goto yes */
	        }
	      y11 = y22;
	      goto next2;
	     }

	   if (y12 < y21)
/* -9
 * y11 ---- y12			y11 < y21 & y12 < y21 & y12 < y22
 *		y21 ---- y22
 *
 * Skip to the next shape1.
 */
	      if (y12 < y22)			/* case -9 */
	         goto next1;

/*
 * -7 -8
 * y11 < y21 & y12 < y21 & y12 > y22
 * Incorrect data, Y ranges out of order
 */
	      else goto err;			/* case -7, -8 */

/* 6
 * y11 ---- y12			y11 < y21 & y12 > y21 & y11 < y22
 *    y21 ---- y22
 *
 * Start from y12. Skip to the next item in shape1.
 */
	   if (y12 < y22)			/* case 6 */
	     {
	      if (y21 != y12)
	        {
	         Xoverlap(yptr1, yptr2, case6a, case6b);
						/* if (Xoverlap) goto yes */
	        }
	      y21 = y12;
	      goto next1;
	     }

/* -4
 * y11 < y21 & y12 > y21 & y11 > y22
 * Incorrect data, Y ranges out of order
 */
	   if (y11 > y22) goto err;		/* case -4 */

/* 5
 * y11 ------------ y12		y11 < y21 & y12 > y21 &
 *     y21 ---- y22		y11 > y22 & y12 > y22
 *
 * Start from y22. Skip to next item in shape2.
 */
	   if (y21 != y22)			/* case 5 */
	     {
	      Xoverlap(yptr1, yptr2, case5a, case5b);
						/* if (Xoverlap) goto yes */
	     }
	   y11 = y22;
	   goto next2;

/*
 * Skip to next item in shape 2
 */
next2:	   while (*yptr2++ != X_EOL)		/* skip to next record */
		;
	   if ((y21 = *yptr2++) != Y_EOL)
	    {
	     y22 = *yptr2++;
	     continue;
	    }
	   break;

/*
 * Skip to next item in shape 1
 */
next1:	   while (*yptr1++ != X_EOL)		/* skip to next record */
		;
	   if ((y11 = *yptr1++) != Y_EOL)
	    {
	     y12 = *yptr1++;
	     continue;
	    }
	   break;
	  }
	return (NO);				/* Shapes do not overlap */

yes:	return (YES);				/* Shapes do overlap */

err:	Error_Internal(SH_SHAPE_YORDER, "Overlap_Shape: Y lists out of order.");
	return (NO);
}

/****
 *
 * Xinside(current, xptr, x21, x22, label)
 * Compute the set intersection between two lists of X ranges.
 * This routine is similar to Xinter without outputting any result.
 * The ranges must be terminated by X_EOL.
 *
 ****/
#define	Xinside(current, xptr, x21, x22, label)			\
{								\
FAST	ENTRY	*xsav;						\
FAST	ENTRY	x11, x12, x21sav;				\
FAST	int	state = SHAPE_INITIAL;				\
								\
	xsav = xptr; x21sav = x21;				\
	x11 = *xptr++; x12 = *xptr++;				\
	FOREVER							\
	  {							\
	   if (x11 > x21)					\
	     {							\
	      if (x12 < x22)			/* case 3 */	\
		{						\
		 if (x11 != x12) state = SHAPE_TOUCH;		\
		 x21 = x12;					\
		 goto label;					\
		}						\
	      if (x11 > x22) 			/* case -1 */	\
		break;						\
	      if (x11 != x22) state = SHAPE_TOUCH;/* case 2 */	\
	      break;						\
	     }							\
	   if (x12 < x21)					\
	      if (x12 < x22) goto label;	/* case -9 */	\
	      else goto err;			/* case -7,-8 */\
	   if (x12 < x22)			/* case 6 */	\
	     {							\
	      if (x21 != x12) state = SHAPE_TOUCH;		\
	      x21 = x12;					\
	      goto label;					\
	     }							\
	   if (x11 > x22) goto err; 		/* case -4 */	\
	   if (x21 != x22)			/* case 5 */	\
	      if ((state == SHAPE_TOUCH) || (state == SHAPE_INITIAL))\
		state = SHAPE_INSIDE;				\
	   break;						\
label:	   if ((x11 = *xptr++) == X_EOL) break;			\
	   x12 = *xptr++;					\
	  }							\
	if (state == SHAPE_INITIAL)				\
	 state = SHAPE_OUTSIDE;					\
	xptr = xsav; x21 = x21sav;				\
	current = state;					\
}

/****
 *
 * Inside_Shape(shape, origin, dimension)
 * Determines if a rectangular area is entirely contained
 * within a shape.
 *
 * returns:
 *   -1		- SHAPE_OUTSIDE shape and area do not touch
 *    0		- SHAPE_INSIDE  area is entirely contained in shape
 *   +1		- SHAPE_TOUCH   shape and area do touch
 *
 ****/
static int
inside_shape(shape, origin, dimension)
/*    --needs--			 */
	POINT_BI2D	*origin;
	POINT_BI2D	*dimension;
	SHAPE		shape;
{
/*    --uses--			 */
FAST	ENTRY	*yptr;
FAST	ENTRY	y11, y12, y21, y22;
FAST	ENTRY	x21, x22;
FAST	int	state = SHAPE_INITIAL;

#ifdef	DEBUG
	if (sh_dbg > 2)
	   eprintf("Inside_Shape(0X%X, org=(%d,%d),dim=(%d,%d)\n",
		shape, origin->x, origin->y, dimension->x, dimension->y);
	if (sh_shape_dbg > 1) sh_verify_shape(shape);
#endif
	if (Get_Shape(shape, SHAPE_EMPTY)) return (SHAPE_OUTSIDE);
	yptr = (ENTRY *) shape;
	x21 = origin->x; x22 = origin->x + dimension->x;
	y21 = origin->y; y22 = origin->y + dimension->y;
	if ((Intersect(((SHAPE) yptr)->SHAPE_XMIN,
		       ((SHAPE) yptr)->SHAPE_XMAX, x21, x22) < 0) ||
	    (Intersect(((SHAPE) yptr)->SHAPE_YMIN,
		       ((SHAPE) yptr)->SHAPE_YMAX, y21, y22) < 0))
	   return (SHAPE_OUTSIDE);
	yptr = Get_Shape(shape, shape_data);
	y11 = *yptr++; y12 = *yptr++;

	FOREVER
	  {
	   if (y11 > y21)
	     {
/* 3
 *      y11 ---- y12		y11 > y21 & y12 < y22
 * y21 -------------- y22
 *
 * Output xinter of y11..y12. Then start from y12.
 */
	     if (y12 < y22)			/* case 3 */
	      {
	       if (y11 != y12)
	        {
	         FAST int current;

		 Xinside(current, yptr, x21, x22, case3);
		 if (current != SHAPE_OUTSIDE)
		  state = SHAPE_TOUCH;
		 else if (state == SHAPE_INSIDE)
		  state = SHAPE_TOUCH;
		 else if (state == SHAPE_INITIAL)
		  state = SHAPE_OUTSIDE;
	        }
	       y21 = y12;
	       goto next1;
	      }
/* -1
 *		y11 ---- y12	y11 > y21 & y11 > y22
 * y21 ---- y22
 *
 * Output nothing. Skip to the next shape2.
 */
	      if (y11 > y22)			/* case -1 */
		break;

/* 2
 *	y11 ---- y12		y11 > y21 & y12 > y22
 * y21 ---- y22
 *
 * Output the xinter of the range y11..y22.  Start from y22.
 * Skip to the next item in shape2.
 */
	      if (y11 != y22)			/* case 2 */
	        {
	         FAST int current;

		 Xinside(current, yptr, x21, x22, case2);
		 if (current != SHAPE_OUTSIDE)
		  state = SHAPE_TOUCH;
		 else if (state == SHAPE_INSIDE)
		  state = SHAPE_TOUCH;
		 else if (state == SHAPE_INITIAL)
		  state = SHAPE_OUTSIDE;
	        }
	      y21 = y11;
	      break;
	     }

	   if (y12 < y21)
/* -9
 * y11 ---- y12			y11 < y21 & y12 < y21 & y12 < y22
 *		y21 ---- y22
 *
 * Output nothing. Skip to the next shape1.
 */
	      if (y12 < y22)			/* case -9 */
	         goto next1;
/*
 * -7 -8
 * y11 < y21 & y12 < y21 & y12 > y22
 * Incorrect data, Y ranges out of order
 */
	      else goto err;			/* case -7, -8 */
/* 6
 * y11 ---- y12			y11 < y21 & y12 > y21 & y11 < y22
 *    y21 ---- y22
 *
 * Output the xinter of y21..y12.  Start from y12.
 * Skip to the next item in shape1.
 */
	   if (y12 < y22)			/* case 6 */
	     {
	      if (y21 != y12)
	        {
		 FAST int current;

		 Xinside(current, yptr, x21, x22, case6);
		 if (current == SHAPE_TOUCH)
			state = SHAPE_TOUCH;
		 else if (current == SHAPE_OUTSIDE)
		   {
		    if (state == SHAPE_INSIDE)
			state = SHAPE_TOUCH;
		    else if (state == SHAPE_INITIAL)
			state = SHAPE_OUTSIDE;
		   }
		 else /* if (current == SHAPE_INSIDE) */
		   {
		    if ((state == SHAPE_OUTSIDE) || (state == SHAPE_TOUCH))
			state = SHAPE_TOUCH;
		    else
			state = SHAPE_INSIDE;
		   }
	        }
	      y21 = y12;			/* INSIDE,TOUCH */
	      goto next1;
	     }
/* -4
 * y11 < y21 & y12 > y21 & y11 > y22
 * Incorrect data, Y ranges out of order
 */
	   if (y11 > y22) goto err;		/* case -4 */
/* 5
 * y11 ------------ y12		y11 < y21 & y12 > y21 &
 *     y21 ---- y22		y11 > y22 & y12 > y22
 *
 * Output the xinter for the range y21..y22.  Start from y22.
 * Skip to next item in shape2.
 */
	   if (y21 != y22)			/* case 5 */
	     {
	      FAST int current;

	      Xinside(current, yptr, x21, x22, case5);
	      if (current == SHAPE_TOUCH)
		state = SHAPE_TOUCH;
	      else if (current == SHAPE_OUTSIDE)
		{
		 if (state == SHAPE_INSIDE)
		   state = SHAPE_TOUCH;
		 else if (state == SHAPE_INITIAL)
		   state = SHAPE_OUTSIDE;
		}
	      else /* if (current == SHAPE_INSIDE) */
		{
		 if ((state == SHAPE_OUTSIDE) || (state == SHAPE_TOUCH))
		   state = SHAPE_TOUCH;
		 else
		   state = SHAPE_INSIDE;
		}
	      y21 = y22;
	     } 
	   break;
/*
 * Skip to next item in shape 1
 */
next1:	   while (*yptr++ != X_EOL)		/* skip to next record */
		;
	   if ((y11 = *yptr++) != Y_EOL)
	    {
	     y12 = *yptr++;
	     continue;
	    }
	   break;
	  }
	if (state == SHAPE_INITIAL)
	  state = SHAPE_OUTSIDE;
	if (state == SHAPE_INSIDE && y21 != y22)
	  state = SHAPE_TOUCH;
	return (state);

err:	Error_Internal(SH_SHAPE_YORDER, "Inside_Shape: Y lists out of order.");
	return (SHAPE_OUTSIDE);
}

extern	void	sh_destroy_shape();
extern	SHAPE	sh_init_shape();
extern	SHAPE	sh_size_shape();
extern	void	sh_print_shape();
extern	SHAPE	sh_close_shape();
extern	SHAPE	sh_copy_shape();
extern	SHAPE	sh_translate_shape();
extern	SHAPE	sh_position_shape();
extern	SHAPE	sh_compress_shape();
extern	SHAPE	sh_area_shape();
extern	int	sh_read_shape();
extern	int	sh_pointin_shape();
extern  int     sh_isrectequal_shape();
extern  SHAPE   sh_ellipse_shape();
extern  SHAPE   sh_fellipse_shape();
extern  SHAPE   sh_scale_shape();

static	int	nullfunc() {}

CLASS_OPER	sh_Ops_Shape[] = {
	(CLASS_OPER)	sh_destroy_shape,
	(CLASS_OPER)	sh_init_shape,
	(CLASS_OPER)	NULL,		/* get */
	(CLASS_OPER)	NULL,		/* set */
	(CLASS_OPER)	sh_print_shape,
	(CLASS_OPER)	sh_close_shape,
	(CLASS_OPER)	union_shape,
	(CLASS_OPER)	diff_shape,
	(CLASS_OPER)	intersect_shape,
	(CLASS_OPER)	sh_copy_shape,
	(CLASS_OPER)	sh_translate_shape,
	(CLASS_OPER)	sh_position_shape,
	(CLASS_OPER)	inside_shape,
	(CLASS_OPER)	sh_read_shape,
	(CLASS_OPER)	overlap_shape,
	(CLASS_OPER)	sh_pointin_shape,
	(CLASS_OPER)	sh_compress_shape,
	(CLASS_OPER)	sh_size_shape,
	(CLASS_OPER)	sh_area_shape,
	(CLASS_OPER)	sh_isrectequal_shape,
	(CLASS_OPER)    sh_ellipse_shape,
	(CLASS_OPER)    sh_fellipse_shape,
	(CLASS_OPER)    sh_scale_shape,
};
