/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GSGPINFO_H
#define _XGLI_GSGPINFO_H

#pragma ident	"@(#)GsGpInfo.h	1.21	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/Context3d.h"              // for Xgli_surf_attr_3d*
#include "xgli/UpdateTableMasks.h"       // for XGLI_GS_..._CONCERN_ATTRS
#include "xgli/UpdateTableMasks3d.h"     // for XGLI_GS_..._CONCERN_ATTRS_3D
#include "GsBuff.h"

//
//  Definition for the gpsi_ctx_info structure.  This structure
//  contains all the state values that we need to keep around
//  while rendering, setting/getting attributes, switching contexts,
//  etc.
//

//
//  Gpsi_cache:
//	Definition of all of the cached attributes; the current value of
//	attribiutes that have been sent to the gp, and other values that
//	are not stored in the context.
//


//
// The following bits are used on a per primitive per context
// basis to indicate if the last time through a particular
// primitive was accelerated or not accelerated.  Thus, if
// nothing has changed in the context attribute, we can immediately
// evaluate whether the context is accelerated or not.
//

//
// Marker attribtues which cannot be accelerated.
//
#define GS_ACCEL_MARKER_ANTI_ALIASING 0x00000001   // Anti aliased markers
#define GS_ACCEL_MARKER_USER_DEFINED  0x00000002   // User defined markers

//
// Polyline attribtues which cannot be accelerated.
//
#define GS_ACCEL_STROKE_ANTI_ALIASING   0x00000001 // Anti aliased lines
#define GS_ACCEL_STROKE_WIDTH           0x00000002 // Width >= 2.0 & non-sq ends

//
// Surface/lighting attributes which cannot be accelerated.
//
#define GS_ACCEL_SURF_LIGHT_MAX       0x00000001   // More than GS_MAX_LIGHTS.
#define GS_ACCEL_SURF_LIGHT_VISUAL    0x00000002   // Index color.
#define GS_ACCEL_SURF_FILL_STYLE      0x00000004   // Fill style

//
// Other/misc attributes which cannot be accelerated.
// Used in markers, lines, and surfaces.
//
// No hardware 8bit depth queing.
//
#define GS_ACCEL_DEPTH_CUE            0x00010000   // 8bit depth cueing


//
// Default maximum Z depth for GS Z-buffer.
//
#define	XGLI_GS_MAX_Z_DEPTH  ((1<<16)-1)


// 
// Used to determine where to get the color for 3D polygons/multi_polygons.
//
#define XGLI_GS_USE_FACET_COLOR    0x01
#define XGLI_GS_USE_FACET_NORMAL   0x02
#define XGLI_GS_USE_VERTEX_COLORS  0x04
#define XGLI_GS_USE_VERTEX_NORMALS 0x08
#define XGLI_GS_USE_COPY_PNORM     0x10
#define XGLI_GS_COPY_PNORM_TO_VNORM_OFF 0
#define XGLI_GS_COPY_PNORM_TO_VNORM_ON  1


#define XGLI_GS_MAX_LIGHTS  16

/* values for current_color */
#define XGLI_GS_GP_COLOR_UNDEFINED  0x01
#define XGLI_GS_GP_COLOR_STROKE     0x02
#define XGLI_GS_GP_COLOR_EDGE       0x04
#define XGLI_GS_GP_COLOR_SURF       0x08           // Front Surface if 3D
#define XGLI_GS_GP_COLOR_B_SURF     0x10           // N/A for 2D
#define XGLI_GS_GP_COLOR_TEXT       0x20
#define XGLI_GS_GP_COLOR_MARKER     0x40
#define XGLI_GS_GP_COLOR_B_HOLLOW   0x80           // N/A for 2D

#define XGLI_GS_GPSI_SET_COLOR_FLAG(cp, f)	\
   ((cp)->current_color = ((cp)->current_color & XGLI_GS_GP_COLOR_B_SURF) | (f))


//
// Values to handle viewport matrix switches between MC and DC.
//
#define XGLI_GS_VIEW_CHANGED        0x01
#define XGLI_GS_USE_VIEW_MC_TO_CC   0x02
#define XGLI_GS_USE_VIEW_DC_TO_CC   0x04


//
// Values to handle changing attributes of interest.
//
#define XGLI_GS_MARKER_CONCERN_ATTRS (XGLI_MARKER_AA_BLEND_EQ_MASK     | \
                                      XGLI_MARKER_AA_FILTER_WIDTH_MASK | \
                                      XGLI_MARKER_MASK 		       | \
                                      XGLI_MARKER_SCALE_FACTOR_MASK    | \
                                      XGLI_MARKER_COLOR_MASK)

#define XGLI_GS_STROKE_CONCERN_ATTRS (XGLI_LINE_AA_BLEND_EQ_MASK        | \
                                      XGLI_LINE_AA_FILTER_WIDTH_MASK    | \
                                      XGLI_LINE_WIDTH_SCALE_FACTOR_MASK | \
		                      XGLI_LINE_JOIN_MASK               | \
				      XGLI_LINE_CAP_MASK                | \
                                      XGLI_LINE_COLOR_MASK)

#define XGLI_GS_SURF_GEN_CONCERN_ATTRS     0
#define XGLI_GS_SURF_GEN_CONCERN_ATTRS_3D (XGLI_GS_SURF_GEN_CONCERN_ATTRS | \
					   XGLI_3D_LIGHT_NUM_MASK      | \
			                   XGLI_3D_LIGHTS_MASK         | \
				           XGLI_3D_LIGHT_SWITCHES_MASK)

#define XGLI_GS_SURF_FACE_CONCERN_ATTRS    (XGLI_SURF_COLOR_MASK       | \
                                            XGLI_SURF_FILL_STYLE_MASK)
#define XGLI_GS_SURF_FACE_CONCERN_ATTRS_3D (XGLI_GS_SURF_FACE_CONCERN_ATTRS  | \
					    XGLI_3D_SURF_ILLUMINATION_MASK   | \
                                            XGLI_3D_SURF_AMBIENT_MASK        | \
                                            XGLI_3D_SURF_DIFFUSE_MASK        | \
                                            XGLI_3D_SURF_SPECULAR_MASK       | \
                                            XGLI_3D_SURF_SPECULAR_COLOR_MASK | \
                                            XGLI_3D_SURF_SPECULAR_POWER_MASK | \
                                            XGLI_3D_SURF_LIGHT_COMPONENT_MASK |\
		                            XGLI_3D_SURF_LIGHT_TYPE_MASK     | \
		                            XGLI_3D_SURF_TRANSP_MASK)

#define XGLI_GS_GENERAL_CONCERN_ATTRS    (XGLI_PLANE_MASK_MASK | \
                                          XGLI_ROP_MASK        | \
					  XGLI_DEVICE_MASK)
#define XGLI_GS_GENERAL_CONCERN_ATTRS_3D (XGLI_GS_GENERAL_CONCERN_ATTRS | \
                                          XGLI_3D_HLHSR_MODE_MASK)

#define XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D (XGLI_3D_DEPTH_CUE_MODE_MASK    | \
	                                    XGLI_3D_DEPTH_CUE_COLOR_MASK   | \
	                                    XGLI_3D_DEPTH_CUE_INTERP_MASK  | \
	                                    XGLI_3D_DEPTH_CUE_REF_PLANES_MASK |\
	                                    XGLI_3D_DEPTH_CUE_SCALE_FACTORS_MASK)

#define XGLI_GS_RASTER_CONCERN_ATTRS 0


//
// Frame buffer information structure used in cg2_info.h, cg4_info.h
// and cg6_info.h 
// NOTE: these must be the first fields in your frame buffer device dependent
// data structure.
//
#define FB_INFO(TYPE)			\
	Xgl_sgn32	hw_fb_type;	\
	TYPE		*fb;		\
	Xgl_usgn8	*fb_base;	\
	Xgl_usgn32	length;		\
	Xgl_sgn32	linebytes;	\
	int		fb_fd;		\
	int		width, height;	\
	int		depth;

typedef struct {
	FB_INFO(void)
} Xgli_generic_fb_info;


typedef struct {
    Xgl_usgn16         no_accel_marker;     // Acceleration bits for markers
    Xgl_usgn16         no_accel_stroke;     // Acceleration bits for lines
    Xgl_usgn16         no_accel_surf;       // Acceleration bits for surfs
    Xgl_usgn32         use_matrix;          // mc-to-cc or dc-to-cc
    Xgl_usgn32         plane_mask;          // For 8bit visual
    Xgl_lpat           lpat;		    // Current line pattern
    short              vector_width;        // Current GP vector width
    Xgl_usgn32         update_flags;	    /* Update attr flags */
    Xgl_usgn32         poly_flags;	    // Polygon closed?
    Xgl_usgn8          current_color;       // color loaded in GP
    Xgl_usgn16         marker_size;	    // Size of marker desc
    Xgl_usgn16         marker_type;	    // Type of GP marker
    Xgl_usgn16         marker_scale;	    // Scale of GP marker
    Xgl_pt_type        pt_type;		    /* Type of last used pt */
    Xgl_usgn32         pt_size;		    // Size "   "    "   "
    Xgl_usgn32*        facet;        	    // facet list.
    Xgl_usgn32*        point_ofs;           /* X,Y,Z offset of pt. */
    Xgl_usgn32*        color;        	    // Color  of pt.
 // Xgl_usgn32*        normal;		    // Normal of pt.
    Xgl_usgn32         flags;		    // Flag   of pt.
    Xgl_usgn32*        pt_data;             // Api point data
    Xgl_pt_f3d*        norm_list;           // List of calculated normals
    const Xgli_surf_attr_3d* surf;          // Current surf attrs
} Gpsi_ctx_cache;


//
//  Gpsi_ctx_info:
//	This structure describes all information relevant to a hardware
//	context.  This includes a structure defining all gp-related variables,
//	and the current cache.
//

typedef struct {
    Gpsi_dev_info     *gpsi_dev_info;
    Gpsi_ctx_cache    *cache;
} Gpsi_ctx_info;

#endif  /* _XGLI_GSGPINFO_H */
