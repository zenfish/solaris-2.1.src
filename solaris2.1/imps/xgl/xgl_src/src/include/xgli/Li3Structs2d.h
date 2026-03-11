/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LI3STRUCTS2D_H
#define _XGLI_LI3STRUCTS2D_H

#pragma ident	"@(#)Li3Structs2d.h	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Li3Structs.h"


//
// Notes on the 2d Li3 interface:
//	- All 2d functions are of the form
//		li3Prim(<geom>, color)
//	  where <geom> is the geometry for the primitive
//	  and color is a pointer to the color. If the
//	  color pointer is NULL, then LI3 dot will use the color
//	  information associated with the geometry (i.e. the per 
//	  vertex color.)
//
//	  For patterned lines, the alt color comes from the Vector Control.
//	  For patterned filled spans, the color pointer to MultiSpan
//	  is ignored and can be NULL.
//
//	- 2d Li3Vector returns the number of pixels to be drawn (regardless
//	  of window clipping). This information can be used by Li2 to help
//	  wrap the pattern around polylines.
//	  The draw_last_pixel field in Xgli_vector_2d affects the returned value.
//
//	- 2d Li3 uses these Context attributes
//		- Plane Mask (really ctx->getRealPlaneMask)
//		- Rop Mode
//

typedef struct {
    Xgli_line_style_info	line_style_info;

    Xgl_usgn32			unused[4];
} Xgli_vector_control_2d;
    
typedef struct {
    Xgl_pt_i2d*		p1;		// end point 1
    Xgl_pt_i2d*		p2;		// end point 2
    Xgl_boolean		draw_last_pixel; // controls if last pixel is drawn.
	
    // the following is used for PATTERNED or ALT_PATTERNED vectors;
    Xgl_usgn32		pat_offset;	// pattern offset
} Xgli_vector_2d;


typedef struct {
    Xgli_fill_style_info	fill_style_info;

    Xgl_usgn32			unused[4];
} Xgli_span_control_2d;

typedef struct {
    Xgl_usgn32	num_x;    

    Xgl_usgn32	y_start;
    Xgl_usgn32	x_start;
    Xgl_sgn32	x_delta;		// either +1 or -1
    Xgl_color*	color;
} Xgli_span_2d;


typedef struct {
    Xgl_usgn32		num_spans;
    Xgli_span_2d	*spans;
} Xgli_span_list_2d;

#endif  /* _XGLI_LI3STRUCTS2D_H */
