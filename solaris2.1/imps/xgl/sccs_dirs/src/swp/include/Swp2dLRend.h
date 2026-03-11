/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWP2DLREND_H
#define _XGLI_SWP2DLREND_H

#pragma ident	"@(#)Swp2dLRend.h	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs2d.h"

#define StepAround(v, incr, max) (((v) + (incr) < 0) ? (max - 1) : ((v) + (incr) == max) ? 0 : ((v) + (incr)))

#define CLIPSTEPEDGE(edgey,edge,edgeleft) \
    if (ybase == edgey) \
    { \
        if (edgeleft) \
        { \
            if (edge->x > xcl) \
                xcl = edge->x; \
        } \
        else \
        { \
            if (edge->x < xcr) \
                xcr = edge->x; \
        } \
        edgey++; \
        edge->x += edge->stepx; \
        edge->e += edge->dx; \
        if (edge->e > 0) \
        { \
            edge->x += edge->signdx; \
            edge->e -= edge->dy; \
        } \
    }

typedef struct {
    Xgli_span_list_2d* span_lists;    /* array of Xgli_span_list_2d */
    Xgl_usgn32     num_lists;     /* number of Xgli_span_list_2d in span_list */
} Xgli_span_list_group;

typedef struct {
    Xgli_span_list_group* span_groups;    /* array of Xgli_span_list_group */
    Xgli_span_list_2d* curr_spanlist;     /* begining of span_lists in the 
					    current span_groups */
    Xgl_usgn32     num_groups;     /* number of Xgli_span_list_group in 
								SpanGroup */
    Xgl_usgn32     ymin;         /* min Y values encountered */
    Xgl_usgn32     ymax;         /* max Y values encountered */
} Xgli_lspan_group;

typedef struct _PolyEdge {
    int     height;     /* number of scanlines to process */
    int     x;          /* starting x coordinate */
    int     stepx;      /* fixed integral dx */
    int     signdx;     /* variable dx sign */
    int     e;          /* initial error term */
    int     dy;
    int     dx;
} PolyEdgeRec, *PolyEdgePtr;

typedef struct _PolySlope {
    int     dx, dy;
    double  k;      /* x0 * dy - y0 * dx */
} PolySlopeRec, *PolySlopePtr;

typedef struct _PolyVertex {
    double  x, y;
} PolyVertexRec, *PolyVertexPtr;

typedef struct _LineFace {
    double  xa, ya;
    int     dx, dy;
    int     x, y;
    double  k;
} LineFaceRec, *LineFacePtr;

#define V_TOP       0
#define V_RIGHT     1
#define V_BOTTOM    2
#define V_LEFT      3

#define ICEIL(x) ((int)ceil(x))

//
// Definitions for 2d polygon renderer
//

struct BresInfo {
    int	minor;		// minor axis
    int	d;		// decision variable
    int	m, m1;		// slope and slope+1
    int	incr1, incr2;	// error increments
};

#define BRESINITPGON(dy, x1, x2, xStart, d, m, m1, incr1, incr2) { \
    int dx;      /* local storage */ \
\
    /* \
     *  if the edge is horizontal, then it is ignored \
     *  and assumed not to be processed.  Otherwise, do this stuff. \
     */ \
    if ((dy) != 0) { \
        xStart = x1; \
        dx = (x2 - xStart); \
        if (dx < 0) { \
            m = dx / dy; \
            m1 = m - 1; \
            incr1 = -2 * dx + 2 * (dy) * m1; \
            incr2 = -2 * dx + 2 * (dy) * m; \
            d = 2 * m * (dy) - 2 * dx - 2 * (dy); \
        } else { \
            m = dx / dy; \
            m1 = m + 1; \
            incr1 = 2 * dx - 2 * (dy) * m1; \
            incr2 = 2 * dx - 2 * (dy) * m; \
            d = -2 * m * (dy) + 2 * dx; \
        } \
    } \
}

#define BRESINCRPGON(d, minval, m, m1, incr1, incr2) { \
    if (m1 > 0) { \
        if (d > 0) { \
            minval += m1; \
            d += incr1; \
        } \
        else { \
            minval += m; \
            d += incr2; \
        } \
    } else {\
        if (d >= 0) { \
            minval += m1; \
            d += incr1; \
        } \
        else { \
            minval += m; \
            d += incr2; \
        } \
    } \
}

#define BRESINITPGONSTRUCT(dmaj, min1, min2, bres) \
        BRESINITPGON(dmaj, min1, min2, bres.minor, bres.d, \
                     bres.m, bres.m1, bres.incr1, bres.incr2)

#define BRESINCRPGONSTRUCT(bres) \
        BRESINCRPGON(bres.d, bres.minor, bres.m, bres.m1, bres.incr1, bres.incr2)

struct EdgeTableEntry {
    Xgl_sgn32		ymax;		// ycoord at which we exit this edge
    BresInfo		bres;		// Bresenham info to run the edge
    EdgeTableEntry*	next;		// next in the list
    EdgeTableEntry*	back;		// for insertion sort
    EdgeTableEntry*	nextWETE;	// for winding num rule
    int			ClockWise;	// flag for winding number rule
};


struct ScanLineList {
    Xgl_sgn32		scanline;	// the scanline represented
    EdgeTableEntry*	edgelist;	// header node
    ScanLineList*	next;		// next in the list
};


struct EdgeTable {
    Xgl_sgn32		ymax;		// ymax for the polygon
    Xgl_sgn32		ymin;		// ymin for the polygon
    ScanLineList	scanlines;	// header node
};


/*
 * Here is a struct to help with storage allocation
 * so we can allocate a big chunk at a time, and then take
 * pieces from this heap when we need to.
 */
#define SLLSPERBLOCK 25

struct ScanLineListBlock {
    ScanLineList	SLLs[SLLSPERBLOCK];
    ScanLineListBlock*	next;
};

/*
 * number of points to buffer before sending them off
 * to scanlines() :  Must be an even number
 */
#define NUMPTSTOBUFFER 200


/*
 *
 *     a few macros for the inner loops of the fill code where
 *     performance considerations don't allow a procedure call.
 *
 *     Evaluate the given edge at the given scanline.
 *     If the edge has expired, then we leave it and fix up
 *     the active edge table; otherwise, we increment the
 *     x value to be ready for the next scanline.
 *     The winding number rule is in effect, so we must notify
 *     the caller when the edge has been removed so he
 *     can reorder the Winding Active Edge Table.
 */
#define EVALUATEEDGEWINDING(pAET, pPrevAET, y, fixWAET) { \
   if (pAET->ymax == y) {          /* leaving this edge */ \
      pPrevAET->next = pAET->next; \
      pAET = pPrevAET->next; \
      fixWAET = 1; \
      if (pAET) \
         pAET->back = pPrevAET; \
   } \
   else { \
      BRESINCRPGONSTRUCT(pAET->bres); \
      pPrevAET = pAET; \
      pAET = pAET->next; \
   } \
}

/*
 *     Evaluate the given edge at the given scanline.
 *     If the edge has expired, then we leave it and fix up
 *     the active edge table; otherwise, we increment the
 *     x value to be ready for the next scanline.
 *     The even-odd rule is in effect.
 */
#define EVALUATEEDGEEVENODD(pAET, pPrevAET, y) { \
   if (pAET->ymax == y) {          /* leaving this edge */ \
      pPrevAET->next = pAET->next; \
      pAET = pPrevAET->next; \
      if (pAET) \
         pAET->back = pPrevAET; \
   } \
   else { \
      BRESINCRPGONSTRUCT(pAET->bres); \
      pPrevAET = pAET; \
      pAET = pAET->next; \
   } \
}

typedef struct {
    int                 x, y;         /* Center point */
    int                 width;         /* Radius */
    int                 height;         /* Radius */
    int                 angle1,    /* Start and stop angles */
                        angle2;
    Xgl_usgn32          flag;
} Xgli_arc;

#endif  /* _XGLI_SWP2DLREND_H */
