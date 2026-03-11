#ident "@(#)sh_ET.h	23.7 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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


/*
 * EDGE_TABLE Class 
 *
 * This object is a compact line data store.
 * The object has fields to store the ystart and
 * yend of a consecutive run of coordinates and a pointer
 * to a list of entries, each entry indicating 
 * a x coordinate for each of the scanlines between
 * (and including) ystart and yend. 
 */

#ifndef	_SH_CLASS_ET

#ifndef       swap_coord
#define swap_coord(a, b, c)   \
    { c = a;                  \
      a = b;                  \
      b = c;                  \
    }
#endif        /* swap_coord */

/*
 * Constants for Coord array flag field
 */
#define LINE_EDGE_TYPE 0        /* Flags used to identify current edge type */
#define SHAPE_EDGE_TYPE 1
#define CONIC_EDGE_TYPE 2
#define CUBIC_EDGE_TYPE 4
#define CURVE_EDGE_TYPE (CONIC_EDGE_TYPE | CUBIC_EDGE_TYPE)
#define LINE_EDGE_TYPE_FLT 8
#define EDGE_TYPE_FLT 8
#define EDGE_TYPE_RATIONAL 16
#define TABLE_INC 65		/* so X11 benchmark 64-gons will sprint */
#define EDGE_LEFT_TO_RIGHT 1
#define EDGE_RIGHT_TO_LEFT (-1)
#define EDGE_DECREASES 1
#define EDGE_INCREASES (-1)

typedef enum
  {
   ET_NEDGES,
   ET_START,
   ET_BOUND,
   ET_CUR,
   ET_LAST,
  } ET_attr;

#define	ET_ATTRS ((int) ET_BOUND)

#ifndef NEWSHAPE
typedef	union { float f; Sgn32 i; } EDGE_COORD;
#else
typedef	union { float f; float i; } EDGE_COORD;
#endif /* NEWSHAPE */

typedef struct sh_poly_edge_table
  {
   Sgn8		direction;	/* original edge orientation */
   Unsgn8	edge_type;	/* Indicates line or curve edge type */
   EDGE_COORD	xstart, ystart;	/* start of edge */
   EDGE_COORD	xend, yend;	/* end of edge */
   EDGE_COORD	wstart;		/* Start z coord of edge */
   EDGE_COORD	wend;		/* End z coord of edge */
   union {
	struct {
		Sgn32	breserr;	/* x bresenham error accumulator */
		Sgn32	in1, in2, in3, in4; /* bresenham increments  for x */
	} line_2d;
	struct {
		SHAPE	shape;		/* shape with curve pixel description*/
		ENTRY	*y_ptr;		/* Pointer to current y shape range */
		EDGE_COORD x[2], y[2], w[2];	/* Middle curve control pts */
	} curve_2d;
   } edge;
   struct sh_poly_edge_table *nxt;
  } POLY_EDGE;

typedef struct et_blk
  {
   struct et_blk *et_next;	/* next block */
   struct et_blk *et_prev;	/* previous block */
  } *ET_BLK;

struct class_ET
  {
#include "sh_ET.ah"
  };


#define	ET_INIT_SIZE	(TABLE_INC*sizeof(POLY_EDGE))

/****
 *
 * Edge Table Operations
 *
 * ET Create_Et()	Create edge table
 * Destroy_Et(et)	Destroy edge table
 * Clear_Et(et)		Clear all edges, initialize pointers
 * Get_Et(et)		Get edge table attribute
 * Next_Et(et)		Allocate new edge, set ET_CUR, link into list
 * GetNext_Et(et)	Allocate new edge, set ET_CUR
 * Print_Et(et)		Print edge table contents
 * Static_Et(et)	Initialize static edge table
 *
 ****/
#define	ET_OP_Destroy		0
#define	ET_OP_Init		1
#define	ET_OP_Get		2
#define	ET_OP_Set		3
#define	ET_OP_Print		4
#define	ET_OP_Next		5
#define	ET_OPERS		6

#define	Create_Et()	((ET) Create_Obj(CLASS_ET, 0, 0))
#define	Temp_Et()	((ET) Temp_Obj(CLASS_ET, 0, 0))
#define	Static_Et	sh_Static_Et

extern  ET    sh_Static_Et();

#define Destroy_Et	Destroy_Obj
#define Print_Et(et) (GetOper_Obj(et, ET_OP_Print)(et))

/*
 * Insert a new poly edge structure into the edge table
 * following p1. Return a pointer to the new edge in p2.
 */
#define	Insert_Et(et,p1,p2) 						\
	(p2) = (et)->ET_CUR;						\
	if ((p1) == (et)->ET_LAST) 					\
	  (et)->ET_LAST = (et)->ET_CUR;					\
	if ((p1)->nxt != (p2)) 						\
	  (p2)->nxt = (p1)->nxt;					\
	(p1)->nxt = (p2);						\
	((p2) >= (et)->et_end) ? 					\
		((POLY_EDGE *) GetOper_Obj(et, ET_OP_Next)(et)) : 	\
		++((et)->ET_CUR);					\
	if (((et)->ET_LAST)->nxt != NULL) 				\
	  ((et)->ET_LAST)->nxt = (et)->ET_CUR

#define	Next_Et(et,p) 							\
	(et)->ET_LAST = (et)->ET_CUR; 					\
	(p)->nxt = ((p) >= (et)->et_end) ? 				\
		((POLY_EDGE *) GetOper_Obj(et, ET_OP_Next)(et)) : 	\
		++((et)->ET_CUR);					\
	(p) = (p)->nxt

#define	Clear_Et(et)	{						\
	FAST	ET_BLK	nxt = (et)->et_next;				\
	(et)->et_this = nxt;						\
	(et)->ET_LAST = (et)->ET_START = (POLY_EDGE *) (nxt + 1);	\
	(et)->ET_START->nxt = (et)->ET_BOUND =				\
		(et)->ET_CUR = (et)->ET_START + 1;			\
	(et)->et_end = ((POLY_EDGE *) ((char *) (nxt + 1) +		\
		(Get_Obj(nxt, OBJ_SIZE) - sizeof(struct et_blk)))) - 1; \
	(et)->ET_NEDGES = 0;						\
	}

#define Get_Et(et,at) CAT(at,get)(et)
#define ET_NEDGESget(e) ((e)->ET_NEDGES)
#define ET_STARTget(e) ((e)->ET_START)
#define ET_BOUNDget(e) ((e)->ET_BOUND)
#define ET_CURget(e) ((e)->ET_CUR)
#define ET_LASTget(e) ((e)->ET_LAST)

#define Set_Et(et,at,v) CAT(at,set)(et, v)
#define ET_NEDGESset(e,v) ((e)->ET_NEDGES = (v))
#define ET_BOUNDset(e,v) ((e)->ET_BOUND = (v))
#define ET_LASTset(e,v) ((e)->ET_LAST = (v))

/****
 *
 * Polygon Edge table support macros
 *
 * Empty_Et	check if edge table empty contiguously.
 * Empty_Et_List check if edge table empty vias links.
 * Bound_Et	check if there is a bound
 * End_Et	end edge table list
 * Point_Edge	make new polygon edge from 2 points
 * Fract_Edge	make new polygon edge from 4 fracts
 * Float_Edge	make new polygon edge from 4 floats
 * Close_Bound	establish new bound
 *
 ****/
#define	Empty_Et(et)	(Get_Et(et, ET_CUR) == (Get_Et(et, ET_START) + 1))
#define Empty_Et_List(et) (Get_Et(et, ET_START)->nxt == (POLY_EDGE*)NULL)
#define	Bound_Et(et)	(Get_Et(et, ET_CUR) != Get_Et(et, ET_BOUND))
#define	End_Et(et)	(Get_Et(et, ET_LAST)->nxt = NULL)

/****
 * Point_Edge(et, p1, p2)		add edge from p1 to p2
 ****/
#ifndef NEWSHAPE
#define	Point_Edge(ET, P1, P2) {			\
	ET->edge_type = LINE_EDGE_TYPE;			\
	ET->xstart.i = frfloor(((POINT_B2D *) P1)->x);	\
	ET->ystart.i = frfloor(((POINT_B2D *) P1)->y);	\
	ET->xend.i = frfloor(((POINT_B2D *) P2)->x);	\
	ET->yend.i = frfloor(((POINT_B2D *) P2)->y);	\
	((POINT_B2D *) P1)->x = ((POINT_B2D *) P2)->x;	\
	((POINT_B2D *) P1)->y = ((POINT_B2D *) P2)->y;	\
	Get_Et(FB_et, ET_NEDGES) += 1;			\
	Next_Et(FB_et, ET);				\
}
#else
#define	Point_Edge(ET, P1, P2) {					\
	ET->edge_type = LINE_EDGE_TYPE;				\
	ET->xstart.f = ((POINT_F2D *)(P1))->x;				\
	ET->ystart.f = ((POINT_F2D *)(P1))->y;				\
	ET->xend.f = ((POINT_F2D *)(P1))->x = ((POINT_F2D *)(P2))->x;	\
	ET->yend.f = ((POINT_F2D *)(P1))->y = ((POINT_F2D *)(P2))->y;	\
	Get_Et(FB_et, ET_NEDGES) += 1;					\
	Next_Et(FB_et, ET);						\
}
#endif /* NEWSHAPE */

/*
 *  Close_Bound will enter a new edge into the edge table
 *  to close the current bound if necessary.
 *
 *  Close_Bound_Update enters a new edge and updates the pen.
 *
 *  Close_Pgon enters a new edge, does not check for open bound.
 *
 *  Close_Pgon_Pt adds a new edge from the current point to the
 *  specified point rather than the first point in the bound.
 */

#ifndef NEWSHAPE
#define Close_Pgon(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
	fract	x,y; 							\
	x = frfloor(((POINT_B2D *)pen)->x);				\
	y = frfloor(((POINT_B2D *)pen)->y);				\
        if ((x != frfloor(Get_Et(et, ET_BOUND)->xstart.i)) ||		\
            (y != frfloor(Get_Et(et, ET_BOUND)->ystart.i)))		\
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.i = x;						\
	   ep->ystart.i = y;						\
	   ep->xend.i = Get_Et(et, ET_BOUND)->xstart.i;			\
	   ep->yend.i = Get_Et(et, ET_BOUND)->ystart.i;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	((POINT_B2D *) pen)->x = Get_Et(et, ET_BOUND)->xstart.i;	\
	((POINT_B2D *) pen)->y = Get_Et(et, ET_BOUND)->ystart.i;	\
       }
#else
#define Close_Pgon(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
        if (( ((int) ((POINT_F2D *)pen)->x) !=                          \
	      ((int) Get_Et(et, ET_BOUND)->xstart.f)) ||                \
            ( ((int) ((POINT_F2D *)pen)->y) !=                          \
	      ((int) Get_Et(et, ET_BOUND)->ystart.f)))	                \
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.f = ((POINT_F2D *)(pen))->x;			\
	   ep->ystart.f = ((POINT_F2D *)(pen))->y;			\
	   ep->xend.f = Get_Et(et, ET_BOUND)->xstart.f;			\
	   ep->yend.f = Get_Et(et, ET_BOUND)->ystart.f;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	((POINT_F2D *) pen)->x = Get_Et(et, ET_BOUND)->xstart.f;	\
	((POINT_F2D *) pen)->y = Get_Et(et, ET_BOUND)->ystart.f;	\
       }
#endif /* NEWSHAPE */

#define Close_Pgon_Flt(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
        if ((((POINT_F2D *)pen)->x != Get_Et(et, ET_BOUND)->xstart.f) || \
            (((POINT_F2D *)pen)->y != Get_Et(et, ET_BOUND)->ystart.f))	\
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE_FLT;				\
	   ep->xstart.f = ((POINT_F2D *)(pen))->x;			\
	   ep->ystart.f = ((POINT_F2D *)(pen))->y;			\
	   ep->xend.f = Get_Et(et, ET_BOUND)->xstart.f;			\
	   ep->yend.f = Get_Et(et, ET_BOUND)->ystart.f;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	((POINT_B2D *) pen)->x = Get_Et(et, ET_BOUND)->xstart.i;	\
	((POINT_B2D *) pen)->y = Get_Et(et, ET_BOUND)->ystart.i;	\
       }

#ifndef NEWSHAPE
#define Close_Bound(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
	fract	x,y; 							\
	x = frfloor(((POINT_B2D *)pen)->x);				\
	y = frfloor(((POINT_B2D *)pen)->y);				\
        if ((x != frfloor(Get_Et(et, ET_BOUND)->xstart.i)) ||		\
            (y != frfloor(Get_Et(et, ET_BOUND)->ystart.i)))		\
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.i = x;						\
	   ep->ystart.i = y;						\
	   ep->xend.i = Get_Et(et, ET_BOUND)->xstart.i;			\
	   ep->yend.i = Get_Et(et, ET_BOUND)->ystart.i;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	Set_Et(et, ET_BOUND, ep);					\
       }
#else
#define Close_Bound(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
        if ((((POINT_F2D *)(pen))->x != Get_Et(et, ET_BOUND)->xstart.f) || \
            (((POINT_F2D *)(pen))->y != Get_Et(et, ET_BOUND)->ystart.f)) \
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.f = ((POINT_F2D *)(pen))->x;			\
	   ep->ystart.f = ((POINT_F2D *)(pen))->y;			\
	   ep->xend.f = Get_Et(et, ET_BOUND)->xstart.f;			\
	   ep->yend.f = Get_Et(et, ET_BOUND)->ystart.f;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	Set_Et(et, ET_BOUND, ep);					\
       }
#endif /* NEWSHAPE */

#define Close_Bound_Flt(et, ep, pen) 					\
      if (Bound_Et(et)) {						\
        if ((((POINT_F2D *)(pen))->x != Get_Et(et, ET_BOUND)->xstart.f) || \
            (((POINT_F2D *)(pen))->y != Get_Et(et, ET_BOUND)->ystart.f)) \
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE_FLT;				\
	   ep->xstart.f = ((POINT_F2D *)(pen))->x;			\
	   ep->ystart.f = ((POINT_F2D *)(pen))->y;			\
	   ep->xend.f = Get_Et(et, ET_BOUND)->xstart.f;			\
	   ep->yend.f = Get_Et(et, ET_BOUND)->ystart.f;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	Set_Et(et, ET_BOUND, ep);					\
       }

#ifndef NEWSHAPE
#define Close_Bound_Update(et, ep, pen) if (Bound_Et(et)) {		\
	fract	x,y; 							\
	x = frfloor(((POINT_B2D *)pen)->x);				\
	y = frfloor(((POINT_B2D *)pen)->y);				\
        if ((x != frfloor(Get_Et(et, ET_BOUND)->xstart.i)) ||		\
            (y != frfloor(Get_Et(et, ET_BOUND)->ystart.i)))		\
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.i = x;						\
	   ep->ystart.i = y;						\
	   ep->xend.i = Get_Et(et, ET_BOUND)->xstart.i;			\
	   ep->yend.i = Get_Et(et, ET_BOUND)->ystart.i;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	((POINT_B2D *) pen)->x = Get_Et(et, ET_BOUND)->xstart.i;	\
	((POINT_B2D *) pen)->y = Get_Et(et, ET_BOUND)->ystart.i;	\
	Set_Et(et, ET_BOUND, ep);					\
       }
#else
#define Close_Bound_Update(et, ep, pen) if (Bound_Et(et)) {		\
        if ((((POINT_F2D *)(pen))->x != Get_Et(et, ET_BOUND)->xstart.f) || \
            (((POINT_F2D *)(pen))->y != Get_Et(et, ET_BOUND)->ystart.f)) \
	  {								\
	   ep->edge_type = LINE_EDGE_TYPE;				\
	   ep->xstart.f = ((POINT_F2D *)(pen))->x;			\
	   ep->ystart.f = ((POINT_F2D *)(pen))->y;			\
	   ep->xend.f = Get_Et(et, ET_BOUND)->xstart.f;			\
	   ep->yend.f = Get_Et(et, ET_BOUND)->ystart.f;			\
	   Get_Et(et, ET_NEDGES) += 1;					\
	   Next_Et(et, ep);						\
	  }								\
	((POINT_F2D *)(pen))->x = Get_Et(et, ET_BOUND)->xstart.f;	\
	((POINT_F2D *)(pen))->y = Get_Et(et, ET_BOUND)->ystart.f;	\
	Set_Et(et, ET_BOUND, ep);					\
       }
#endif /* NEWSHAPE */
#define	_SH_CLASS_ET
#endif	/* _SH_CLASS_ET */
