
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UPDATETABLEMASKS_H
#define _XGLI_UPDATETABLEMASKS_H

#pragma ident  "@(#)UpdateTableMasks.h 1.16     92/10/23 SMI"             


//
// WARNING: When making changes to this file make sure that the masks
// don't conflict with the masks in UpdateTableMasks3d.h (i.e. In a group,
// no 2 masks can have the same value).
//

//
// NOTE: In this file the masks within a group are added starting from
// LSB
//

// Attributes Masks for lines
const Xgl_usgn32 XGLI_LINE_ALT_COLOR_MASK               = 0x1;
const Xgl_usgn32 XGLI_LINE_ANTI_ALIASING_MASK           = 0x2;//TODO : Remove
const Xgl_usgn32 XGLI_LINE_CAP_MASK                     = 0x4;
const Xgl_usgn32 XGLI_LINE_COLOR_MASK                   = 0x8;
const Xgl_usgn32 XGLI_LINE_COLOR_SELECTOR_MASK          = 0x10;
const Xgl_usgn32 XGLI_LINE_JOIN_MASK                    = 0x20;
const Xgl_usgn32 XGLI_LINE_MITER_LIMIT_MASK             = 0x40;
const Xgl_usgn32 XGLI_LINE_PATTERN_MASK                 = 0x80;
const Xgl_usgn32 XGLI_LINE_STYLE_MASK                   = 0x100;
const Xgl_usgn32 XGLI_LINE_WIDTH_SCALE_FACTOR_MASK      = 0x200;
const Xgl_usgn32 XGLI_LINE_AA_BLEND_EQ_MASK             = 0x400;
const Xgl_usgn32 XGLI_LINE_AA_FILTER_WIDTH_MASK         = 0x800;
const Xgl_usgn32 XGLI_LINE_AA_FILTER_SHAPE_MASK         = 0x1000;
        
// Attributes Masks for Nurb curves/surfaces and
// 3d circles, arcs
const Xgl_usgn32 XGLI_MIN_TESSELLATION_MASK              = 0x1;
const Xgl_usgn32 XGLI_MAX_TESSELLATION_MASK              = 0x2;

// Attributes Masks for Nurb Curves
const Xgl_usgn32 XGLI_NURBS_CURVE_APPROX_MASK            = 0x1;
const Xgl_usgn32 XGLI_NURBS_CURVE_APPROX_VALUE_MASK      = 0x2;

// Attributes Masks for Nurb Surfaces
const Xgl_usgn32 XGLI_NURBS_SURF_APPROX_MASK             = 0x1;
const Xgl_usgn32 XGLI_NURBS_SURF_APPROX_VALUE_U_MASK     = 0x2;
const Xgl_usgn32 XGLI_NURBS_SURF_APPROX_VALUE_V_MASK     = 0x4;
const Xgl_usgn32 XGLI_NURBS_SURF_PARAM_STYLE_MASK        = 0x8;
const Xgl_usgn32 XGLI_NURBS_SURF_ISO_CURVE_PLACEMENT_MASK= 0x10;
const Xgl_usgn32 XGLI_NURBS_SURF_ISO_CURVE_U_NUM_MASK    = 0x20;
const Xgl_usgn32 XGLI_NURBS_SURF_ISO_CURVE_V_NUM_MASK    = 0x40;
const Xgl_usgn32 XGLI_NURBS_SURF_LEVEL_PLANE_NUM_MASK    = 0x80;
const Xgl_usgn32 XGLI_NURBS_SURF_LEVEL_PLANES_MASK       = 0x100;


// Attributes Masks for Markers
const Xgl_usgn32 XGLI_MARKER_ANTI_ALIASING_MASK          = 0x1;//TODO : Remove
const Xgl_usgn32 XGLI_MARKER_COLOR_MASK                  = 0x2;
const Xgl_usgn32 XGLI_MARKER_SCALE_FACTOR_MASK           = 0x4;
const Xgl_usgn32 XGLI_MARKER_MASK                        = 0x8;
const Xgl_usgn32 XGLI_MARKER_COLOR_SELECTOR_MASK         = 0x10;
const Xgl_usgn32 XGLI_MARKER_AA_BLEND_EQ_MASK            = 0x20;
const Xgl_usgn32 XGLI_MARKER_AA_FILTER_WIDTH_MASK        = 0x40;
const Xgl_usgn32 XGLI_MARKER_AA_FILTER_SHAPE_MASK        = 0x80;

// Attributes Masks for Text
const Xgl_usgn32 XGLI_STEXT_ANTI_ALIASING_MASK           = 0x1;//TODO : Remove
const Xgl_usgn32 XGLI_SFONT_0_MASK                       = 0x2;
const Xgl_usgn32 XGLI_SFONT_1_MASK                       = 0x4;
const Xgl_usgn32 XGLI_SFONT_2_MASK                       = 0x8;
const Xgl_usgn32 XGLI_SFONT_3_MASK                       = 0x10;
const Xgl_usgn32 XGLI_STEXT_CHAR_ENCODING_MASK           = 0x20;
const Xgl_usgn32 XGLI_STEXT_CHAR_HEIGHT_MASK             = 0x40;
const Xgl_usgn32 XGLI_STEXT_CHAR_SPACING_MASK            = 0x80;
const Xgl_usgn32 XGLI_STEXT_CHAR_EXPANSION_FACTOR_MASK   = 0x100;
const Xgl_usgn32 XGLI_STEXT_CHAR_UP_VECTOR_MASK          = 0x200;
const Xgl_usgn32 XGLI_STEXT_CHAR_SLANT_ANGLE_MASK        = 0x400;
const Xgl_usgn32 XGLI_STEXT_PATH_MASK                    = 0x800;
const Xgl_usgn32 XGLI_STEXT_ALIGN_HORIZ_MASK             = 0x1000;
const Xgl_usgn32 XGLI_STEXT_ALIGN_VERT_MASK              = 0x2000;
const Xgl_usgn32 XGLI_STEXT_PRECISION_MASK               = 0x4000;
const Xgl_usgn32 XGLI_STEXT_COLOR_MASK                   = 0x8000;
const Xgl_usgn32 XGLI_STEXT_AA_BLEND_EQ_MASK             = 0x10000;
const Xgl_usgn32 XGLI_STEXT_AA_FILTER_WIDTH_MASK         = 0x20000;
const Xgl_usgn32 XGLI_STEXT_AA_FILTER_SHAPE_MASK         = 0x40000;

// Attributes Masks for atextation text
const Xgl_usgn32 XGLI_ATEXT_CHAR_HEIGHT_MASK             = 0x1;
const Xgl_usgn32 XGLI_ATEXT_CHAR_UP_VECTOR_MASK	         = 0x2;
const Xgl_usgn32 XGLI_ATEXT_CHAR_SLANT_ANGLE_MASK        = 0x4;
const Xgl_usgn32 XGLI_ATEXT_STYLE_MASK	                 = 0x8;
const Xgl_usgn32 XGLI_ATEXT_PATH_MASK                    = 0x10;
const Xgl_usgn32 XGLI_ATEXT_ALIGN_HORIZ_MASK             = 0x20;
const Xgl_usgn32 XGLI_ATEXT_ALIGN_VERT_MASK              = 0x40;

// Attribute Masks for edges
const Xgl_usgn32 XGLI_EDGE_ANTI_ALIASING_MASK	         = 0x1;//TODO : Remove
const Xgl_usgn32 XGLI_EDGE_COLOR_MASK		         = 0x2;
const Xgl_usgn32 XGLI_EDGE_STYLE_MASK                    = 0x4;
const Xgl_usgn32 XGLI_EDGE_PATTERN_MASK		         = 0x8;
const Xgl_usgn32 XGLI_EDGE_ALT_COLOR_MASK                = 0x10;
const Xgl_usgn32 XGLI_EDGE_WIDTH_SCALE_FACTOR_MASK       = 0x20;
const Xgl_usgn32 XGLI_EDGE_AA_BLEND_EQ_MASK              = 0x40;
const Xgl_usgn32 XGLI_EDGE_AA_FILTER_WIDTH_MASK          = 0x80;
const Xgl_usgn32 XGLI_EDGE_AA_FILTER_SHAPE_MASK          = 0x100;
const Xgl_usgn32 XGLI_EDGE_CAP_MASK                      = 0x200;
const Xgl_usgn32 XGLI_EDGE_JOIN_MASK                     = 0x400;
const Xgl_usgn32 XGLI_EDGE_MITER_LIMIT_MASK              = 0x800;

// Attribute Masks for Picking
const Xgl_usgn32 XGLI_PICK_ID_1_MASK                     = 0x1;
const Xgl_usgn32 XGLI_PICK_ID_2_MASK                     = 0x2;
const Xgl_usgn32 XGLI_PICK_BUFFER_SIZE_MASK              = 0x4;
const Xgl_usgn32 XGLI_PICK_ENABLE_MASK                   = 0x8;
const Xgl_usgn32 XGLI_PICK_STYLE_MASK                    = 0x10;
const Xgl_usgn32 XGLI_PICK_APERTURE_MASK                 = 0x20;
const Xgl_usgn32 XGLI_PICK_SURF_STYLE_MASK               = 0x40;

// Attribute Masks for raster
const Xgl_usgn32 XGLI_RASTER_FILL_STYLE_MASK             = 0x1;
const Xgl_usgn32 XGLI_RASTER_STIPPLE_COLOR_MASK          = 0x2;
const Xgl_usgn32 XGLI_RASTER_FPAT_POSITION_MASK          = 0x4;
const Xgl_usgn32 XGLI_RASTER_FPAT_MASK                   = 0x8;


// Attribute Masks for General Attributes
const Xgl_usgn32 XGLI_THRESHOLD_MASK                     = 0x1;
const Xgl_usgn32 XGLI_PLANE_MASK_MASK                    = 0x2;
const Xgl_usgn32 XGLI_ROP_MASK                           = 0x4;
const Xgl_usgn32 XGLI_BACKGROUND_COLOR_MASK              = 0x8;
const Xgl_usgn32 XGLI_NEW_FRAME_ACTION_MASK              = 0x10;
const Xgl_usgn32 XGLI_DEVICE_MASK                        = 0x20;
const Xgl_usgn32 XGLI_DEFERRAL_MODE_MASK                 = 0x40;
const Xgl_usgn32 XGLI_RENDER_BUFFER_MASK                 = 0x80;
const Xgl_usgn32 XGLI_GEOM_DATA_IS_VOLATILE_MASK         = 0x100;
// TODO: get rid of XGLI_WIN_RAS_PIXEL_MAPPING_MASK when
// DpCtx3dXlib.cc does not use it anymore
// Set this mask when pixelMapping array changes in the 
// winRas or if the color table size changes in the cmap
const Xgl_usgn32 XGLI_WIN_RAS_PIXEL_MAPPING_MASK         = 0x200;

// Attribute Masks for arcs
const Xgl_usgn32 XGLI_ARC_FILL_STYLE_MASK                = 0x1;


// Attribute Masks for Front and Back Surf attributes
const Xgl_usgn32 XGLI_SURF_COLOR_MASK	                 = 0x1;
const Xgl_usgn32 XGLI_SURF_FILL_STYLE_MASK               = 0x2;
const Xgl_usgn32 XGLI_SURF_FPAT_POSITION_MASK            = 0x4;
const Xgl_usgn32 XGLI_SURF_FPAT_MASK                     = 0x8;
const Xgl_usgn32 XGLI_SURF_COLOR_SELECTOR_MASK           = 0x10;

// Attribute Masks for general surface attributes
const Xgl_usgn32 XGLI_SURF_INTERIOR_RULE_MASK           = 0x1;
const Xgl_usgn32 XGLI_SURF_EDGE_FLAG_MASK               = 0x2;
const Xgl_usgn32 XGLI_SURF_AA_BLEND_EQ_MASK             = 0x4;
const Xgl_usgn32 XGLI_SURF_AA_FILTER_WIDTH_MASK         = 0x8;
const Xgl_usgn32 XGLI_SURF_AA_FILTER_SHAPE_MASK         = 0x10;

#endif  /* _XGLI_UPDATETABLEMASKS_H */
