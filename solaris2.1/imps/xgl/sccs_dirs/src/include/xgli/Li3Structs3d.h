/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LI3STRUCTS3D_H
#define _XGLI_LI3STRUCTS3D_H

#pragma ident	"@(#)Li3Structs3d.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Li3Structs.h"
#include "xgli/FixedPoint.h"

//
// 3D Li3 types 
//
// // Notes on the 3d Li3 interface:
//	- All 3d functions are of the form
//		li3Prim(<geom>, color, picked)
//	  where <geom> is the geometry for the primitive
//	  and color is a pointer to the color. If the
//	  color pointer is NULL, then the functions use the color
//	  information associated with the geometry (i.e. the per 
//	  vertex color.) For vectors and spans, the color color information
//	  is interpolated.
//	
//	  For patterned lines, the alt color comes from the Vector Control.
//	  For patterned filled spans, the color pointer to MultiSpan
//	  is ignored and can be NULL.
//
//	  The "picked" paramter returns if the primitive was picked via
//	  Z buffer-based picking. This area is still under development.
//	  TODO: work out how picking operates for LI3.
//
//	- 3d Li3Vector returns number of pixels drawn. See comment in
//	  Li3Structs2d.h for more details.
//
//	- When the Color Type is indexed and interpolation is being done,
//	  The colors in Xgli_span_3d are treated as fixed point numbers 
//        (Xgli_fixed_xy in FixedPoint.h).
//	  As an example, in Xgli_span_3d, color_start.index should be cast
//	  to a Xgli_fixed_xy.
//
//	- 3d Li3 uses these Context Attributes:
//		- Plan Mask (ctx->getRealPlaneMask)
//		- Rop Mode
//		- Z buffer comparison method
//		- Z buffer write mask
//		- HLHSR mode
//		- Pick enable (for z buffer picking)
//		- Render Buffer
//		- Background color
//		- Other attributes as yet to be determined for data mapping.
//
//

typedef enum {
    XGLI_BLEND_TYPE_NONE,
    XGLI_BLEND_TYPE_SCREEN_DOOR,	/* screen door transparency */
    XGLI_BLEND_TYPE_TRANSP,		/* blending transparency  */
    XGLI_BLEND_TYPE_AA			/* anti aliasing */
} Xgli_blend_type;
	
typedef struct {
    Xgl_sgn32		filter_width;
    Xgl_filter_shape	filter_shape;
    Xgl_blend_eq	blend_eq;
}Xgli_aa_info;

typedef struct {
    float		transp_val;
    Xgl_blend_eq	blend_eq;	    
} Xgli_transp_info;



typedef struct {
    Xgl_boolean		do_aa;
    
    // This is ignored if do_aa is FALSE.
    Xgli_aa_info	aa_info;
    
    Xgl_usgn32		unused[4];
} Xgli_dot_control_3d;

typedef struct {
    Xgli_line_style_info	line_style_info;

    Xgli_blend_type	 	blend_type;
    union {
	Xgli_transp_info	transp_info;	/* a vector could be used to
						   draw hollow; in which case
						   it could be transparent.
						 */
	Xgli_aa_info		aa_info;
    } blend_info;

    Xgl_boolean			do_dc_offset;	// offset the line closer
                                                // to the observer byaDD value
    Xgl_usgn32			unused[4];
} Xgli_vector_control_3d;


typedef struct {
    Xgl_pt_f3d*		p1;		// end point 1
    Xgl_pt_f3d*		p2;		// end point2
    Xgl_color*		p1_color;
    Xgl_color*		p2_color;
    Xgl_color*		p1_alt_color;	// alt color for alt patterning
    Xgl_color*		p2_alt_color;
    Xgl_boolean		draw_last_pixel;// controls if last pixel is drawn.
    
    // the following is used for patterned vectors
    Xgl_usgn32		pat_offset;		// pattern offset
    
    
    Xgl_usgn32		unused[8];
    
} Xgli_vector_3d;


typedef struct {
   
    Xgli_fill_style_info	fill_style_info;

    Xgli_blend_type		blend_type;	// only NONE, SCREEN_DOOR or TRANSP
    Xgli_transp_info		transp_info;
    
    Xgl_boolean			do_dc_offset;	// offset the span away from
                                                // the observer by a DD value

    Xgl_usgn32			unused[4];
} Xgli_span_control_3d;

typedef struct {
    Xgl_usgn32		num_x;
	
    Xgl_usgn32		y_start;	// Y start value
    Xgl_usgn32		x_start;	// X start value
    Xgl_sgn32		x_delta;	// either +1 or -1
    Xgli_fixed_z	z_start;	// Z start
    Xgli_fixed_z	z_delta;	// Z increment

    /* These colors use Xgli_fixed_xy representation for indexed
       colors. The colors are interpolated in fixed point and LI3
       then truncates to an integer.
     */    
    Xgl_color		color_start;
    Xgl_color		color_delta;

    Xgl_usgn32		unused[8];
} Xgli_span_3d;

typedef struct {
    Xgl_usgn32		num_spans;
    Xgli_span_3d	*spans;
    
    Xgl_usgn32		unused[4];
} Xgli_span_list_3d;


#ifdef DATA_MAPPING

/* still working on this for support of data mapping */
typedef struct {
    float	ambient_reflectance;
    float	diffuse_reflectance;
    float	specular_reflectance;
} Xgli_light_reflectance;

typedef struct {
    Xgl_usn32			num_lights;
    Xgli_light_reflectance	*reflectances;
} Xgli_light_info;

#endif /* DATA_MAPPING */

#endif  /* _XGLI_LI3STRUCTS3D_H */
