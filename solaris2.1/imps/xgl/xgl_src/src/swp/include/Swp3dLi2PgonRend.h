#ifndef _XGLI_SWP3DLI2PGONREND_H
#define _XGLI_SWP3DLI2PGONREND_H

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2PgonRend.h	1.16	92/10/23 SMI"

#include "xgli/utils.h"
#include <math.h>

enum Xgli_color_interp_mode {
    XGLI_SWP_CMODE_NONE,	// No color interpolation
    XGLI_SWP_CMODE_INDEX,	// Indexed color interpolation
    XGLI_SWP_CMODE_RGB,		// RGB color interpolation
};

struct DdaInfo {
    Xgli_color_interp_mode	cmode;	// Color interpolation mode

    // Current values for x, z, and color
    double	x;
    double	z;
    double	r;		// Also used for indexed color
    double	g;
    double	b;

    // Delta values for x, z, and color down the edge
    double	dxdy;
    double	dzdy;
    double	drdy;		// Also used for indexed color
    double	dgdy;
    double	dbdy;
};


// TODO: verify that negative pixel values will never occur for X or Y
// Additionally, we should verify that a DC floating-point X or Y value
// of (0.0 - epsilon) will not cause a problem.

//
// TODO: The following should either be done as a macro or a static,
// off-line function since the (*^&*&%&^@$% C++ compiler thinks that it
// is "too complex"!
//

inline void
DDAINITPGONSTRUCT(
    Xgl_sgn32			top_y,
    const Xgl_pt_f3d*		top_pt,
    const Xgl_pt_f3d*		bot_pt,
    Xgli_color_interp_mode	cmode,
    float                       z_offset,
    const Xgl_color*		top_color,
    const Xgl_color*		bot_color,
    DdaInfo&			dda)
{
    double	dy = bot_pt->y - top_pt->y;
    double	dx = bot_pt->x - top_pt->x;
    double	dz = bot_pt->z - top_pt->z;
    double	dist_yoff = (double) top_y - top_pt->y;

    /* NOTE: dy is guaranteed to be positive */
    double	inv_dy = 1.0 / dy;

    dda.dxdy = dx * inv_dy;
    dda.dzdy = dz * inv_dy;
    dda.x = top_pt->x + dda.dxdy * dist_yoff;
    dda.z = top_pt->z + dda.dzdy * dist_yoff + double(z_offset);

    dda.cmode = cmode;
    switch (cmode) {
    case XGLI_SWP_CMODE_RGB:
      {
	double dr = bot_color->rgb.r - top_color->rgb.r;
	double dg = bot_color->rgb.g - top_color->rgb.g;
	double db = bot_color->rgb.b - top_color->rgb.b;

	dda.drdy = dr * inv_dy;
	dda.dgdy = dg * inv_dy;
	dda.dbdy = db * inv_dy;
	dda.r = top_color->rgb.r + dda.drdy * dist_yoff;
	dda.g = top_color->rgb.g + dda.dgdy * dist_yoff;
	dda.b = top_color->rgb.b + dda.dbdy * dist_yoff;

	break;
      }

    case XGLI_SWP_CMODE_INDEX:
      {
	double dr = (double) bot_color->index - (double) top_color->index;

	dda.drdy = dr * inv_dy;
	/* don't modulate initial index by dist_yoff; just add 0.5 to ensure
	   that the final indexed is reached during interpolation
	   old code: dda.r = top_color->index + dda.drdy * dist_yoff;
	 */
	dda.r = top_color->index + 0.5;

	break;
      }

    default:
	/* No color interpolation */
	break;
    }
}

inline void
DDAINCRPGONSTRUCT(DdaInfo& dda)
{
    // Step along the edge
    dda.x += dda.dxdy;
    dda.z += dda.dzdy;

    switch (dda.cmode) {
    case XGLI_SWP_CMODE_RGB:
      {
	dda.r += dda.drdy;
	dda.g += dda.dgdy;
	dda.b += dda.dbdy;

	break;
      }

    case XGLI_SWP_CMODE_INDEX:
      {
	dda.r += dda.drdy;

	break;
      }

    default:
	// No color interpolation
	break;
    }
}


//
// TODO: The following should either be done as a macro or a static,
// off-line function since the (*^&*&%&^@$% C++ compiler thinks that it
// is "too complex"!
//

inline void
COMPUTE_SPAN(
    Xgl_sgn32		y,
    const DdaInfo&	left,
    const DdaInfo&	right,
    Xgli_span_3d&	span)
{
    double dist_xoff, uu;
    Xgl_sgn32 count;

    dist_xoff = 1.0 - XGLI_FRACT(left.x);
    uu = left.x + dist_xoff;
    count = (Xgl_sgn32) (XGLI_FLOOR(right.x) - uu + 1.0);

    if (count > 0) {
	double dx, inv_dx;
	double dzdx, adj_z;

	// Compute delta values
	dx = right.x - left.x;
	inv_dx = 1.0 / dx;
	dzdx = (right.z - left.z) * inv_dx;

	adj_z = left.z + dzdx * dist_xoff;

	span.y_start = (Xgl_usgn32) y;
	span.num_x   = (Xgl_usgn32) count;
	span.x_start = (Xgl_usgn32) uu;
	span.x_delta = 1;
	span.z_start = XGLI_FLOAT_TO_FIX_Z(adj_z);
	span.z_delta = XGLI_FLOAT_TO_FIX_Z(dzdx);

	switch (left.cmode) {
	case XGLI_SWP_CMODE_RGB:
	  {
	    double drdx, adj_r;
	    double dgdx, adj_g;
	    double dbdx, adj_b;

	    drdx = (right.r - left.r) * inv_dx;
	    dgdx = (right.g - left.g) * inv_dx;
	    dbdx = (right.b - left.b) * inv_dx;
	    adj_r = left.r + drdx * dist_xoff;
	    adj_g = left.g + dgdx * dist_xoff;
	    adj_b = left.b + dbdx * dist_xoff;

	    span.color_start.rgb.r = (float) adj_r;
	    span.color_start.rgb.g = (float) adj_g;
	    span.color_start.rgb.b = (float) adj_b;
	    span.color_delta.rgb.r = (float) drdx;
	    span.color_delta.rgb.g = (float) dgdx;
	    span.color_delta.rgb.b = (float) dbdx;

	    break;
	  }

	case XGLI_SWP_CMODE_INDEX:
	  {
	    double drdx;
	    /* double adj_r;*/

	    drdx = (right.r - left.r) * inv_dx;

	    /* old code whic uses dist_xoff
	       adj_r = left.r + drdx * dist_xoff;
	       span.color_start.index = (Xgl_usgn32) XGLI_FLOAT_TO_FIX_XY(adj_r);

	       Ignore dist_xoff and just use left.r to ensure we interpoate to final index
	     */
	    span.color_start.index = (Xgl_usgn32) XGLI_FLOAT_TO_FIX_XY(left.r);
	    span.color_delta.index = (Xgl_usgn32) XGLI_FLOAT_TO_FIX_XY(drdx);

	    break;
	  }

	default:
	    // No color interpolation
	    break;
	}
    }
    else {
	span.num_x = 0;
    }
}

struct EdgeTableEntry {
    Xgl_sgn32		ymax;		// ycoord at which we exit this edge
    DdaInfo		dda;		// DDA info to run the edge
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
      DDAINCRPGONSTRUCT(pAET->dda); \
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
      DDAINCRPGONSTRUCT(pAET->dda); \
      pPrevAET = pAET; \
      pAET = pAET->next; \
   } \
}

#endif /* _XGLI_SWP3DLI2PGONREND_H */
