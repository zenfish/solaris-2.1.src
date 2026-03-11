
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */


#ifndef _XGLI_UPDATETABLEMASKS3D_H
#define _XGLI_UPDATETABLEMASKS3D_H

#pragma ident  "@(#)UpdateTableMasks3d.h 1.14     92/10/23 SMI"             

//
// WARNING: When making changes to this file make sure that the masks
// don't conflict with the masks in UpdateTableMasks.h (i.e. In a group,
// no 2 masks can have the same value).
//

//
// NOTE: In this file the masks within a group are added starting from
// MSB
//

// 3d specific masks for line
const Xgl_usgn32 XGLI_3D_LINE_COLOR_INTERP_MASK         = 0x80000000;
const Xgl_usgn32 XGLI_3D_LINE_DC_OFFSET_MASK            = 0x40000000;

// Attribute Masks for Depth Cueing
const Xgl_usgn32 XGLI_3D_DEPTH_CUE_INTERP_MASK          = 0x80000000;
const Xgl_usgn32 XGLI_3D_DEPTH_CUE_MODE_MASK            = 0x40000000;
const Xgl_usgn32 XGLI_3D_DEPTH_CUE_COLOR_MASK           = 0x20000000;
const Xgl_usgn32 XGLI_3D_DEPTH_CUE_REF_PLANES_MASK      = 0x10000000;
const Xgl_usgn32 XGLI_3D_DEPTH_CUE_SCALE_FACTORS_MASK   = 0x08000000;


// Attribute Masks for Front and Back Surf Surface
const Xgl_usgn32 XGLI_3D_SURF_ILLUMINATION_MASK          = 0x80000000;	
const Xgl_usgn32 XGLI_3D_SURF_AMBIENT_MASK               = 0x40000000;
const Xgl_usgn32 XGLI_3D_SURF_DIFFUSE_MASK               = 0x20000000;
const Xgl_usgn32 XGLI_3D_SURF_SPECULAR_MASK              = 0x10000000;
const Xgl_usgn32 XGLI_3D_SURF_SPECULAR_COLOR_MASK        = 0x08000000;
const Xgl_usgn32 XGLI_3D_SURF_SPECULAR_POWER_MASK        = 0x04000000;
const Xgl_usgn32 XGLI_3D_SURF_LIGHT_COMPONENT_MASK       = 0x02000000;
const Xgl_usgn32 XGLI_3D_SURF_LIGHT_TYPE_MASK            = 0x01000000;
const Xgl_usgn32 XGLI_3D_SURF_TRANSP_MASK                = 0x00800000;
const Xgl_usgn32 XGLI_3D_SURF_DMAP_NUM_MASK              = 0x00400000;
const Xgl_usgn32 XGLI_3D_SURF_DMAP_MASK                  = 0x00200000;
const Xgl_usgn32 XGLI_3D_SURF_DMAP_SWITCHES_MASK         = 0x00100000;

// Attribute Masks for general surface attributes
const Xgl_usgn32 XGLI_3D_LIGHT_NUM_MASK                  = 0x80000000;
const Xgl_usgn32 XGLI_3D_LIGHTS_MASK                     = 0x40000000;
const Xgl_usgn32 XGLI_3D_SURF_DC_OFFSET_MASK             = 0x20000000;
const Xgl_usgn32 XGLI_3D_SURF_FACE_CULL_MASK             = 0x10000000;
const Xgl_usgn32 XGLI_3D_SURF_FACE_DISTINGUISH_MASK      = 0x08000000;
const Xgl_usgn32 XGLI_3D_SURF_NORMAL_FLIP_MASK           = 0x04000000;
const Xgl_usgn32 XGLI_3D_SURF_SILHOUETTE_EDGE_FLAG_MASK  = 0x02000000;
const Xgl_usgn32 XGLI_3D_SURF_GEOM_NORMAL_MASK           = 0x01000000;
const Xgl_usgn32 XGLI_3D_LIGHT_SWITCHES_MASK             = 0x00800000;
const Xgl_usgn32 XGLI_SURF_TRANSP_METHOD_MASK            = 0x00400000;
const Xgl_usgn32 XGLI_SURF_TRANSP_BLEND_EQ_MASK          = 0x00200000;


// Attribute Masks for General Attributes
const Xgl_usgn32 XGLI_3D_HLHSR_MODE_MASK                 = 0x80000000;
const Xgl_usgn32 XGLI_3D_HLHSR_DATA_MASK                 = 0x40000000;
const Xgl_usgn32 XGLI_3D_Z_BUFFER_COMP_METHOD_MASK       = 0x20000000;
const Xgl_usgn32 XGLI_3D_Z_BUFFER_WRITE_MASK             = 0x10000000;
const Xgl_usgn32 XGLI_3D_JITTER_OFFSET_MASK              = 0x08000000;
const Xgl_usgn32 XGLI_3D_BLEND_DRAW_MODE_MASK            = 0x04000000;
const Xgl_usgn32 XGLI_3D_BLEND_FREEZE_Z_BUFFER_MASK      = 0x02000000;
const Xgl_usgn32 XGLI_3D_ACCUM_OP_DEST_MASK              = 0x01000000;

#endif  /* _XGLI_UPDATETABLEMASKS3D_H */
