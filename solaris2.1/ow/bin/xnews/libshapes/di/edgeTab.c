#ident "@(#)edgeTab.c	23.8 91/07/07 LIBSHAPES_DI SMI"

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
 *      @@@@@ @@@@   @@@@@  @@@@@  @@@@@   @@@   @@@@ 
 *      @     @   @  @      @        @    @   @  @   @
 *      @@@   @   @  @  @@  @@@@     @    @@@@@  @@@@
 *      @     @   @  @   @  @        @    @   @  @   @
 *      @@@@@ @@@@   @@@@@  @@@@@    @    @   @  @@@@
 *
 *	EDGE_TABLE Object Operators
 *
 *	The polygon edge table is maintained as a linked list of
 *	blocks containing POLY_EDGE structures.
 *
 *	The ET object header looks like:
 *	   et_next -> first block in edge list
 *	   ET_START -> first available edge in edge list
 *		       (past the header of the first block)
 *	   ET_BOUND -> start of current bound
 *	   et_end -> last available byte in current block
 *	   ET_CUR -> current edge table entry
 *
 *	The ET_BLK header is in all edge table data blocks:
 *	   et_next -> next block in edge list (NULL for end)
 *	   et_prev -> previous block in edge list (NULL for first block)
 *
 *	    ET                 ET_BLK #1           ET_BLK #2
 *      +----------+         +---------+         +---------+
 *	| et_next  |-------->| et_next |-------->| et_next |-->0
 *	| ET_START |-+   0<--| et_prev |<--------| et_prev |
 *      | ET_END   | +------>| edge #1 |         | edge N+1|
 *	| ET_CUR   |--+      | edge #2 |     +-->| edge N+2|
 *	+ ET_BOUND |  |      |  ...    |     |   | ....    |
 *	+----------+  |      | edge N  |     |   | edge M  |
 *	              |      +---------+     |   +--------+
 *		      +----------------------+
 *
 ****/
#include "di/shapes.h"
#include "sh_SHAPE.h" /* needed by sh_ET.h */
#include "di/shape.h" /* needed by sh_ET.h (for ENTRY) */
#include "di/sh_ET.h"

#ifdef NEWSHAPE
#undef floorfr
#define floorfr(x) ((int)(x))
#endif

static	CLASS_ID class_et;
	Unsgn8	sh_et_dbg;

/***
 *
 * blk_size(et)	Find the number of bytes in the current block
 * blk_end(et)	Find a pointer to the last POLY_EDGE in the block
 *
 ***/
#define	blk_siz(eb)	(Get_Obj(eb, OBJ_SIZE) - sizeof(struct et_blk))
#define blk_end(eb)	((POLY_EDGE *) ((char *) (eb + 1) + blk_siz(eb)))

/****
 *
 * Create_ET()
 * Temp_ET()
 * Create a edge table object. These are macro calls to Create_Obj/Temp_Obj.
 *
 * Init_Obj(et)
 * Initialize an edge table. Init_Obj always calls the generic
 * ET initialization routine in this module - init_et.
 *
 * returns:
 *   ET object (successful creation/initialization
 *   NULL on error
 *
 ****/
static ET
init_et(et)
/*    --needs--			 */
FAST	ET	et;		/* object to initialize */
{
FAST	ET_BLK	nxt;
	
	et->et_next = NULL;
	if (!(nxt = (ET_BLK)
		New_Obj(CLASS_ET_DATA, sizeof(struct et_blk) + ET_INIT_SIZE)))
	  {
	   Destroy_Obj(et);
	   return (NULL);	/* OOM OK */
	  }
	nxt->et_next = NULL;
	nxt->et_prev = NULL;
	et->et_this = et->et_next = nxt;
	et->et_end = blk_end(nxt) - 1;
	et->ET_START = (POLY_EDGE *) (nxt + 1);
	et->ET_START->nxt = et->ET_BOUND = et->ET_CUR = et->ET_START + 1;
        et->ET_CUR->nxt = NULL;
	et->ET_NEDGES = 0;
	return (et);
}

/****
 *
 * Static_Et(et)
 * Initialize a static ET object.
 *
 * returns:
 *   ET or NULL
 *
 ****/
ET
sh_Static_Et(et)
/*    --needs--			 */
FAST	ET	et;
{
	Class_Obj(et, CLASS_ET);
	Set_Obj(et, OBJ_FLAGS, OBJ_NOKILL);
	return ((ET) Init_Obj(et, 0, 0));
}

/****
 *
 * Destroy_Et(et, n)
 * Destroy an ET object.
 *
 ****/
static void
destroy_et(et)
/*    --needs--			 */
FAST	ET	et;
{
#ifdef	DEBUG
	if (sh_et_dbg) eprintf("Destroy_Et(0x%x)\n", et);
#endif
	while (et = (ET) et->et_next)
	   Destroy_Obj(et);
}

#ifdef	DEBUG
/****
 *
 * Print_Et(et, data)
 * Print the ET object.
 *
 *  data = 0 - Print the list of blocks in the ET object.
 *  data > 0 - Print the list of blocks and block edges in the ET object.
 *  data < 0 - Print the polygon edges following the polygon
 *             edge links.
 *
 ****/
static void
print_et(et, nodata)
FAST	ET	et;
	Sgn8	nodata;
{
FAST	ET_BLK	nxt;
FAST	POLY_EDGE *cur, *end;
	Unsgn16	n;
	Unsgn16 null_terminated;

     n = 0;
     printf("ET 0x%X: ET_START = 0x%x, ET_CUR = 0x%x, et_end = 0x%x\n",
		et, et->ET_START, et->ET_CUR, et->et_end);
     nxt = et->et_next;
     assert(nxt);
     if (nodata >= 0) 
       {
	do
	  {
	   printf("ET_BLK #%d at 0x%x, et_next = 0x%x, et_prev = 0x%x\n",
		n++, nxt, nxt->et_next, nxt->et_prev);
	   if (nodata) continue;
	   cur = (POLY_EDGE *) (nxt + 1);
	   end = (POLY_EDGE *) ((char *) nxt + blk_siz(nxt));
	   while (cur < end)
	     {
	      switch(cur->edge_type & (CURVE_EDGE_TYPE | EDGE_TYPE_FLT))
		{
	        case LINE_EDGE_TYPE:
	            printf("0x%x L xstart.i,ystart.i:%d,%d xend.i,yend.i:%d,%d nxt = 0x%x\n",
			cur, floorfr(cur->xstart.i), floorfr(cur->ystart.i),
		        floorfr(cur->xend.i), floorfr(cur->yend.i), cur->nxt);
		    break;
		case LINE_EDGE_TYPE_FLT:
	            printf("0x%x LF xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f, cur->xend.f, 
			cur->yend.f, cur->nxt);
		    break;
		case CUBIC_EDGE_TYPE:
		case CONIC_EDGE_TYPE:
#ifndef NEWSHAPE
	            printf("0x%x S xstart.i,ystart.i:%d,%d xend.i,yend.i:%d,%d nxt = 0x%x\n",
			cur, floorfr(cur->xstart.i), floorfr(cur->ystart.i),
		        floorfr(cur->xend.i), floorfr(cur->yend.i), cur->nxt);
#else
	            printf("0x%x S xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f,
		        cur->xend.f, cur->yend.f, cur->nxt);
#endif /*NEWSHAPE */
		    break;
		default:
	            printf("0x%x SF xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f,
		        cur->xend.f, cur->yend.f, cur->nxt);
		    break;
		}
	      if (cur->nxt == NULL) { nodata = 1; break; }
	      cur++;
	     }
	  }
	while (nxt = nxt->et_next);
       }
     else
       {
	cur = (POLY_EDGE *) (nxt + 1);
	while ((cur) && (cur != Get_Et(et, ET_CUR)))
	  {
	   switch(cur->edge_type & (CURVE_EDGE_TYPE | EDGE_TYPE_FLT))
		{
	        case LINE_EDGE_TYPE:
	            printf("0x%x L xstart.i,ystart.i:%d,%d xend.i,yend.i:%d,%d nxt = 0x%x\n",
			cur, floorfr(cur->xstart.i), floorfr(cur->ystart.i),
		        floorfr(cur->xend.i), floorfr(cur->yend.i), cur->nxt);
		    break;
		case LINE_EDGE_TYPE_FLT:
	            printf("0x%x LF xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f, cur->xend.f, 
			cur->yend.f, cur->nxt);
		    break;
		case CUBIC_EDGE_TYPE:
		case CONIC_EDGE_TYPE:
#ifndef NEWSHAPE
	            printf("0x%x S xstart.i,ystart.i:%d,%d xend.i,yend.i:%d,%d nxt = 0x%x\n",
			cur, floorfr(cur->xstart.i), floorfr(cur->ystart.i),
		        floorfr(cur->xend.i), floorfr(cur->yend.i), cur->nxt);
#else
	            printf("0x%x S xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f, 
			cur->xend.f, cur->yend.f, cur->nxt);
#endif /* NEWSHAPE */
		    break;
		default:
	            printf("0x%x SF xstart.f,ystart.f:%.2f,%.2f xend.f,yend.f:%.2f,%.2f nxt = 0x%x\n",
			cur, cur->xstart.f, cur->ystart.f,
		        cur->xend.f, cur->yend.f, cur->nxt);
		    break;
		}
	   cur = cur->nxt;
	  }
       }
}

static void
print_et_flt(et, nodata)
FAST	ET	et;
	Unsgn8	nodata;
{
FAST	ET_BLK	nxt;
FAST	POLY_EDGE *cur, *end;
	Unsgn16	n;

	n = 0;
	printf("ET 0x%X: ET_START = 0x%x, ET_CUR = 0x%x, et_end = 0x%x\n",
		et, et->ET_START, et->ET_CUR, et->et_end);
	nxt = et->et_next;
	assert(nxt);
	do
	  {
	   printf("ET_BLK #%d at 0x%x, et_next = 0x%x, et_prev = 0x%x\n",
		n++, nxt, nxt->et_next, nxt->et_prev);
	   if (nodata) continue;
	   cur = (POLY_EDGE *) (nxt + 1);
	   end = (POLY_EDGE *) ((char *) nxt + blk_siz(nxt));
	   while (cur < end)
	     {
	      printf("0x%x %c xstart.f,ystart.f:%7.3f,%7.3f xend.f,yend.f: %7.3f,%7.3f nxt = 0x%x\n",
		     cur, (cur->edge_type == SHAPE_EDGE_TYPE) ? 'S' : 'L', 
		     cur->xstart.f, cur->ystart.f, cur->xend.f, cur->yend.f, cur->nxt);
	      if (cur->nxt == NULL) { nodata = 1; break; }
	      cur++;
	     }
	  }
	while (nxt = nxt->et_next);
}

static void
print_ep(ep)
FAST	POLY_EDGE *ep;
{
	assert(ep);
	printf("0x%x %c %c shape = 0x%x nxt = 0x%x\n", ep,
		(ep->edge_type & (EDGE_TYPE_FLT-1)) ? 'S' : 'L',
		(ep->edge_type & EDGE_TYPE_FLT) ? 'F' : 'I',
		ep->edge.curve_2d.shape, ep->nxt);
	if (ep->edge_type & EDGE_TYPE_FLT)
	  {
	      printf("xstart.f,ystart.f: %7.3f,%7.3f \n",
		      ep->xstart.f, ep->ystart.f ); 
	      if (ep->edge_type & CUBIC_EDGE_TYPE) 
	        {
	         printf("x1.f,y1.f:         %7.3f,%7.3f \n",
		            ep->edge.curve_2d.x[0].f, ep->edge.curve_2d.y[0].f); 
	         printf("x2.f,y2.f:         %7.3f,%7.3f \n",
		            ep->edge.curve_2d.x[1].f, ep->edge.curve_2d.y[1].f); 
	        }
	      else if (ep->edge_type & CONIC_EDGE_TYPE)
	        {
	         printf("x1.f,y1.f,w1.f:    %7.3f,%7.3f,%7.3f \n",
		            ep->edge.curve_2d.x[0].f, ep->edge.curve_2d.y[0].f, ep->edge.curve_2d.w[0].f); 
	        }
	      printf("xend.f,yend.f:     %7.3f,%7.3f \n",
		      ep->xend.f, ep->yend.f);
	  }
	else
	  {
	      printf("xstart.i,ystart.i: %d,%d \n",
		      floorfr(ep->xstart.i), floorfr(ep->ystart.i)); 
	      if (ep->edge_type & CUBIC_EDGE_TYPE) 
	        {
	         printf("x1.i,y1.i:         %d,%d \n",
		            floorfr(ep->edge.curve_2d.x[0].i), floorfr(ep->edge.curve_2d.y[0].i)); 
	         printf("x2.i,y2.i:         %d,%d \n",
		            floorfr(ep->edge.curve_2d.x[1].i), floorfr(ep->edge.curve_2d.y[1].i)); 
	        }
	      else if (ep->edge_type & CONIC_EDGE_TYPE)
	        {
	         printf("x1.i,y1.i,w1.i:    %d,%d,%d \n",
		        floorfr(ep->edge.curve_2d.x[0].i), floorfr(ep->edge.curve_2d.y[0].i), 
			floorfr(ep->edge.curve_2d.w[0].i)); 
	        }
	      printf("xend.i,yend.i:     %d,%d \n",
		      floorfr(ep->xend.i), floorfr(ep->yend.i));
	  }
}

#else	/* DEBUG */
static void print_et() { }
static void print_et_flt() { }
#endif

/****
 *
 * Next_Et(et)
 * Get a pointer to the next polygon edge table entry.
 *
 * returns:
 *    (POLY_EDGE * ) -> next edge table entry
 *
 * notes:
 * If we are at the end of the current block, see if there
 * is another block following. If not, allocate a new one.
 *
 ****/
static POLY_EDGE *
next_et(et)
FAST	ET	et;
{
FAST	ET_BLK	old, new;

	old = et->et_this;
	if (!(new = old->et_next))		/* no following block ? */
	  {
           if (!(new = (ET_BLK)			/* allocate a new one */
		New_Obj(CLASS_ET_DATA, sizeof(struct et_blk) + ET_INIT_SIZE)))
	     {
              Error_Internal(SH_RND_EDGETAB,
		"Next_Et: Cannot enlarge edge table.");
              return (et->ET_CUR);		/* out of memory */ /* OOM OK */
	     }
	   old->et_next = new;			/* link into list */
	   new->et_prev = old;
	   new->et_next = NULL;			/* with no follower */
	  }
#ifdef	DEBUG
	if (sh_et_dbg) eprintf("Next_Et(0x%x) new blk = 0x%x\n", et, new);
#endif
	et->et_this = new;
	et->ET_CUR = (POLY_EDGE *) (new + 1);
	et->ET_CUR->nxt = NULL;
	et->et_end = blk_end(new) - 1;
	return (et->ET_CUR);
}

static OBJID nullfunc() { }

	CLASS_OPER	sh_Ops_Et[] = {
	(CLASS_OPER)	destroy_et,
	(CLASS_OPER)	init_et,
			nullfunc,		/* Get_Et */
			nullfunc,		/* Set_Et */
	(CLASS_OPER)	print_et,
	(CLASS_OPER)	next_et,
};
