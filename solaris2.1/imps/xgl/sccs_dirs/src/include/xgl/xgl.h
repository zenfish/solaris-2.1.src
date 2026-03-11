/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGL_XGL_H
#define _XGL_XGL_H

#pragma ident	"@(#)xgl.h 1.43     92/10/23 SMI"

/*      Derived from XGL 2.0 FCS        */
/*	@(#)xgl.h 1.95 91/08/12 SMI	*/

/*
 *
 *	Important Notice:
 *
 *	The attributes and enumerated values preceeded by "NI", in a comment,
 *	are not implemented in the current version of XGL. The programmer
 *	can use this file to check the spelling of Xgl attributes
 *	and structures, but should always refer to the reference and
 *	programmer's manuals provided with his version of XGL to 
 *	determine if a functionality is completely supported.
 *
 */


#include <stdio.h>
#include "xgl_data.h"

#ifndef XGL_INTERNAL
#include "xgl_compat.h"
#endif XGL_INTERNAL

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  Object
 */
typedef void	    *Xgl_object;

typedef Xgl_object		Xgl_sys_state;
typedef	Xgl_object		Xgl_win_ras;
typedef	Xgl_object		Xgl_mem_ras;
typedef	Xgl_object		Xgl_cmap;
typedef	Xgl_object		Xgl_trans;
typedef	Xgl_object		Xgl_light;
typedef	Xgl_object		Xgl_sfont;
typedef Xgl_object		Xgl_2d_ctx;
typedef Xgl_object		Xgl_3d_ctx;
typedef Xgl_object		Xgl_lpat;
/*NI*/typedef Xgl_object		Xgl_cgm;
/*NI*/typedef Xgl_object		Xgl_parcel;
typedef Xgl_object		Xgl_gcache;
typedef Xgl_object		Xgl_marker;
/*NI*/typedef Xgl_object		Xgl_data_map;
/*NI*/typedef Xgl_object		Xgl_dmap_texture;
/*NI*/typedef Xgl_object		Xgl_texture;
/*NI*/typedef Xgl_object		Xgl_mipmap_texture;

typedef	Xgl_object		Xgl_obj;
typedef	Xgl_object		Xgl_ctx;
typedef	Xgl_object		Xgl_dev;
typedef	Xgl_object		Xgl_ras;


/* Object types -- keep in sync with di/SysState.cc */
typedef enum {
    XGL_OBJ,		/* Generic object (not valid in xgl_object_create()) */
    XGL_2D_CTX,		/* 2D Xgl context */
    XGL_3D_CTX,		/* 3D Xgl context */
    XGL_MEM_RAS,	/* Memory raster device */
    XGL_WIN_RAS,	/* Window raster device */
/*NI*/    XGL_CGM_DEV,	/* CGM output device */
    XGL_CMAP,		/* Color map */
    XGL_TRANS,		/* Transform */
    XGL_LIGHT,		/* Light */
    XGL_MARKER,		/* Marker */
    XGL_SFONT,		/* Stroke font */
    XGL_LPAT,		/* Line pattern */
    XGL_SYS_STATE, 	/* System state */
    XGL_GCACHE,		/* Geometry Cache */
/*NI*/    XGL_DMAP,		/* Data map */
/*NI*/    XGL_DMAP_TEXTURE,	/* Data Map Texture */
/*NI*/    XGL_TEXTURE,	/* Texture */
/*NI*/    XGL_MIPMAP_TEXTURE	/* MipMap Texture */
} Xgl_obj_type;


/*
 * Enumerated types.
 */

/* Accumulation buffer depth */
typedef enum {
    XGL_ACCUM_DEPTH_1X, 
    XGL_ACCUM_DEPTH_2X  
} Xgl_accum_depth;


/* Arc fill styles */
typedef enum {
    XGL_ARC_OPEN,
    XGL_ARC_SECTOR,
    XGL_ARC_CHORD
} Xgl_arc_fill_style;


/* Attributes */
typedef enum {
    XGL_UNUSED = 0, 			/* This is not an attribute; 
					 * a value of 0 ends attr-val lists.
					 */
    /*
     * Generic object attributes
     */
    XGL_OBJ_ATTR = 100,			/* Unused */
    XGL_OBJ_TYPE,			/* Xgl_obj_type :: */
    XGL_OBJ_APPLICATION_DATA,		/* void * :: NULL */
    XGL_OBJ_SYS_STATE,			/* Xgl_sys_state :: */
    /* 
     * System state attributes
     */
    XGL_SYS_ST_ATTR = 200,		/* Unused */
    XGL_SYS_ST_ERROR_DETECTION, 	/* Xgl_boolean :: FALSE */
    XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION, /* void (*)() :: */
    XGL_SYS_ST_ERROR_INFO,		/* Xgl_error_info* :: NULL */
/*NI*/    XGL_SYS_ST_ERROR_FILE_NAME,		/* char * :: */
    XGL_SYS_ST_VERSION, 		/* char * :: "XGL 3.0" */
    XGL_SYS_ST_SFONT_DIRECTORY, 	/* char * ::
					 * "$XGLHOME/lib/xglfonts/stroke"
					 */
    /*
     * Color map attributes
     */
    XGL_CMAP_ATTR = 300,		/* Unused */
    XGL_CMAP_NAME,			/* void * :: NULL */
/*NI*/    XGL_CMAP_OFFSET,			/* Xgl_sgn32 :: 0 */
    XGL_CMAP_COLOR_MAPPER,		/* void (*)() :: NULL */
    XGL_CMAP_INVERSE_COLOR_MAPPER,	/* void (*)() :: 
					 * xgl_cmap_convert_rgb_to_index
					 */
    XGL_CMAP_COLOR_TABLE_SIZE,		/* Xgl_usgn32 :: 2 */
    XGL_CMAP_MAX_COLOR_TABLE_SIZE,	/* Xgl_usgn32 :: 256 */
    XGL_CMAP_COLOR_TABLE,		/* Xgl_color_list * :: */
    XGL_CMAP_RAMP_NUM,			/* Xgl_usgn32 :: 0 */
    XGL_CMAP_RAMP_LIST,			/* Xgl_segment * :: NULL */
    XGL_CMAP_COLOR_CUBE_SIZE,		/* Xgl_usgn32 [3] :: 6, 9, 4 */
    XGL_CMAP_COLOR_CUBE_RSIZE,		/* Xgl_usgn32 :: 6 */
    XGL_CMAP_COLOR_CUBE_GSIZE,		/* Xgl_usgn32 :: 9 */
    XGL_CMAP_COLOR_CUBE_BSIZE,		/* Xgl_usgn32 :: 4 */
/*NI*/    XGL_CMAP_DITHER_MASK_N,		/* Xgl_usgn32 :: 8 */
/*NI*/    XGL_CMAP_DITHER_MASK,		/* Xgl_usgn32 ** :: NULL */
    /*
     * Device attributes
     */
    XGL_DEV_ATTR = 400,			/* Unused */
    XGL_DEV_CONTEXTS_NUM,		/* Xgl_usgn32 :: 0 */
    XGL_DEV_CONTEXTS,			/* Xgl_ctx [] :: NULL*/
    XGL_DEV_MAXIMUM_COORDINATES,	/* Xgl_pt_d3d * :: */
/*NI*/    XGL_DEV_NOMINAL_LINE_WIDTH,		/* float :: 1.0 */
/*NI*/    XGL_DEV_NOMINAL_EDGE_WIDTH,		/* float :: 1.0 */
/*NI*/    XGL_DEV_NOMINAL_MARKER_WIDTH,	/* float :: 1.0 */
    XGL_DEV_PICK_BUFFER_SIZE,		/* Xgl_usgn32 :: */
/*NI*/    XGL_DEV_NEW_FRAME_ACTION,		/* Xgl_dev_new_frame_action ::
					 * XGL_DEV_NEW_FRAME_CLEAR
                                         */
    XGL_DEV_COLOR_TYPE,			/* Xgl_color_type :: */
    XGL_DEV_COLOR_MAP,			/* Xgl_cmap :: */
    XGL_DEV_REAL_COLOR_TYPE,		/* Xgl_color_type :: */
    /*
     * Raster attributes
     */
    XGL_RAS_ATTR = 500,			/* Unused */
    XGL_RAS_DEPTH,			/* Xgl_usgn32 :: */
    XGL_RAS_WIDTH,			/* Xgl_usgn32 :: */
    XGL_RAS_HEIGHT,			/* Xgl_usgn32 :: */
    XGL_RAS_RECT_NUM,			/* Xgl_sgn32 :: 0 */
    XGL_RAS_RECT_LIST,			/* Xgl_irect :: NULL */
    XGL_RAS_SOURCE_BUFFER,		/* Xgl_buffer_sel :: 
					 * XGL_BUFFER_SEL_DRAW
					 */
    /*
     * Window raster attributes
     */
    XGL_WIN_RAS_ATTR = 600,		/* Unused */
    XGL_WIN_RAS_TYPE,			/* Xgl_window_type :: */
    XGL_WIN_RAS_DESCRIPTOR,		/* void * :: */
    XGL_WIN_RAS_POSITION,		/* Xgl_pt_i2d * :: */
    XGL_WIN_RAS_PIXEL_MAPPING,		/* Xgl_usgn32 [] :: */
/*NI*/    XGL_WIN_RAS_CLIP_UPDATE_FUNC,	/* void * :: */
/*NI*/    XGL_WIN_RAS_CLIP_STATUS,		/* Xgl_sgn32 * :: */
/*NI*/    XGL_WIN_RAS_CLIP_RECT_NUM,		/* Xgl_sgn32 :: 0 */
/*NI*/    XGL_WIN_RAS_CLIP_RECT_LIST,		/* Xgl_irect :: NULL */
    XGL_WIN_RAS_BACKING_STORE,		/* Xgl_boolean :: FALSE */
    /*
     * Window raster attributes - multiple buffers
     */
    XGL_WIN_RAS_BUFFERS_REQUESTED,	/* Xgl_usgn32 :: 1 */
    XGL_WIN_RAS_BUFFERS_ALLOCATED,	/* Xgl_usgn32 :: 1 */
    XGL_WIN_RAS_BUF_DRAW,		/* Xgl_usgn32 :: 0 */
    XGL_WIN_RAS_BUF_DISPLAY,		/* Xgl_usgn32 :: 0 */
    XGL_WIN_RAS_BUF_MIN_DELAY,		/* Xgl_usgn32 :: 0 */
    XGL_WIN_RAS_STEREO_MODE,		/* Xgl_stereo_mode :: XGL_STEREO_NONE */
    /*
     * Memory raster attributes
     */
    XGL_MEM_RAS_ATTR = 700,		/* Unused */
    XGL_MEM_RAS_IMAGE_BUFFER_ADDR,	/* void * ::  NULL */
    XGL_MEM_RAS_Z_BUFFER_ADDR,		/* void * ::  NULL */
    /*
     * CGM device attributes
     */
    XGL_CGM_ATTR  = 800,		/* Unused */
/*NI*/    XGL_CGM_TYPE,			/* Xgl_cgm_type :: XGL_CGM_V1 */
/*NI*/    XGL_CGM_DESCRIPTION,		/* Xgl_cgm_description :: NULL */
/*NI*/    XGL_CGM_PICTURE_DESCRIPTION,	/* char * :: NULL */
/*NI*/    XGL_CGM_ENCODING,			/* Xgl_cgm_encoding :: 
					 * XGL_CGM_CLEAR_TEXT
					 */
/*NI*/    XGL_CGM_VDC_EXTENT,            	/* Xgl_cgm_vdc_extent :: 
					 * XGL_CGM_VDC_EXT_SHORT
					 */
/*NI*/    XGL_CGM_SCALE_MODE,         	/* Xgl_cgm_scale_mode :: 
					 * XGL_CGM_ABSTRACT
					 */
/*NI*/    XGL_CGM_SCALE_FACTOR,         	/* float :: 1.0 */
    /*
     * Gcache attributes
     */
    XGL_GCACHE_ATTR = 900,		/* Unused */
    XGL_GCACHE_IS_EMPTY,		/* Xgl_boolean :: TRUE  */
    XGL_GCACHE_USE_APPL_GEOM,		/* Xgl_boolean :: FALSE */
    XGL_GCACHE_BYPASS_MODEL_CLIP,	/* Xgl_boolean :: FALSE */
    XGL_GCACHE_ORIG_PRIM_TYPE,		/* Xgl_primitive_type :: (R/O) 
					 * XGL_PRIM_NONE
					 */
    XGL_GCACHE_DISPLAY_PRIM_TYPE,	/* Xgl_primitive_type :: (R/O) 
					 * XGL_PRIM_NONE
					 */
    XGL_GCACHE_PT_LIST_LIST,		/* Xgl_pt_list_list * :: (R/O) <none> */
    XGL_GCACHE_FACET_LIST_LIST,		/* Xgl_facet_list_list * :: 
					 * (R/O) <none>
					 */
    XGL_GCACHE_DO_POLYGON_DECOMP,	/* Xgl_boolean :: FALSE */
    XGL_GCACHE_SHOW_DECOMP_EDGES,	/* Xgl_boolean :: FALSE */
    XGL_GCACHE_POLYGON_TYPE,		/* Xgl_polygon_type :: 
					 * XGL_POLYGON_COMPLEX
					 */
    XGL_GCACHE_NURBS_CURVE_MODE,	/* Xgl_gcache_nurbs_mode :: 
					 * XGL_GCACHE_NURBS_DYNAMIC
					 */
    XGL_GCACHE_NURBS_SURF_MODE,		/* Xgl_gcache_nurbs_mode :: 
					 * XGL_GCACHE_NURBS_DYNAMIC
					 */
    /*
     * Transform attributes
     */
    XGL_TRANS_ATTR = 1000,		/* Unused */
    XGL_TRANS_DIMENSION,		/* Xgl_trans_dimension ::XGL_TRANS_3D */
    XGL_TRANS_DATA_TYPE,		/* Xgl_data_type :: XGL_DATA_FLT */
    /*
     * Marker attributes
     */
    XGL_MARKER_ATTR = 1100,		/* Unused */
    XGL_MARKER_DESCRIPTION,		/* Xgl_pt_list_list * :: NULL */
    /*
     * Line pattern attributes
     */
    XGL_LPAT_ATTR = 1200,		/* Unused */
    XGL_LPAT_COORD_SYS,			/* Xgl_lpat_coord_sys :: XGL_LPAT_DC */
    XGL_LPAT_DATA_TYPE,			/* Xgl_data_type :: XGL_DATA_FLT */
    XGL_LPAT_DATA_SIZE,			/* Xgl_usgn32 :: 0 */
    XGL_LPAT_DATA,			/* Xgl_sgn32 []||float [] :: */
    XGL_LPAT_OFFSET,			/* float :: 0.0 */
    XGL_LPAT_STYLE,			/* Xgl_lpat_style: 
					 * XGL_LPAT_FIXED_OFFSET
					 */
    XGL_LPAT_BALANCED_DASH,		/* Xgl_lpat_bal_dash:
					 * XGL_LPAT_BAL_DASH_0
					 */
    /*
     * Stroke font attributes.
     */
    XGL_SFONT_ATTR = 1300,		/* Unused */
    XGL_SFONT_NAME,			/* char * :: "Roman_M" */
    XGL_SFONT_COMMENT,			/* char * :: */
    XGL_SFONT_IS_MONO_SPACED,		/* Xgl_boolean :: */
    XGL_SFONT_DEFAULT_CHARACTER,	/* Xgl_usgn32 :: */
    /*
     * Light source attributes
     */
    XGL_LIGHT_ATTR = 1400,		/* Unused */
    XGL_LIGHT_TYPE,                     /* Xgl_light_type ::XGL_LIGHT_AMBIENT */
    XGL_LIGHT_COLOR,                    /* Xgl_color * :: white RGB(1.,1.,1.) */
    XGL_LIGHT_DIRECTION,                /* Xgl_pt_f3d * :: (0.0,0.0,1.0) */
    XGL_LIGHT_POSITION,                 /* Xgl_pt_d3d * :: (0.0,0.0,0.0) */
    XGL_LIGHT_ATTENUATION_1,            /* float :: 1.0 */
    XGL_LIGHT_ATTENUATION_2,            /* float :: 0.0 */
    XGL_LIGHT_SPOT_ANGLE,               /* float :: 3.141592 */
    XGL_LIGHT_SPOT_EXPONENT,            /* float :: 1.0 */
    /*
     * Data map attributes
     */
    XGL_DMAP_ATTR = 1500,		/* Unused */
    /*
     * Data map texture attributes
     */
    XGL_DMAP_TEXTURE_ATTR = 1600,	/* Unused */
/*NI*/    XGL_DMAP_TEXTURE_PARAM_TYPE,	/* Xgl_texture_param_type::
					 * XGL_TEXTURE_PARAM_EXPLICIT
					 */
/*NI*/    XGL_DMAP_TEXTURE_PARAM_INFO,	/* void * :: */
/*NI*/    XGL_DMAP_TEXTURE_U_INDEX,		/* Xgl_usgn32 :: 0 */
/*NI*/    XGL_DMAP_TEXTURE_V_INDEX,		/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_DMAP_TEXTURE_ORIENTATION_MATRIX,/* Xgl_matrix_f2d :: identity */
/*NI*/    XGL_DMAP_TEXTURE_NUM_DESCRIPTORS,	/* Xgl_usgn32 :: 0 */
/*NI*/    XGL_DMAP_TEXTURE_DESCRIPTORS,	/* Xgl_texture_desc :: NULL */
    /*
     * Texture attributes
     */
    XGL_TEXTURE_ATTR = 1700,		/* Unused */
    /*
     * Mip Map Texture attributes
     */
    XGL_MIPMAP_TEXTURE_ATTR = 1800,	/* Unused */
/*NI*/    XGL_MIPMAP_TEXTURE_WIDTH,		/* Xgl_usgn32 :: 0 NULL (RO) */
/*NI*/    XGL_MIPMAP_TEXTURE_HEIGHT,		/* Xgl_usgn32 :: 0 NULL (RO) */
/*NI*/    XGL_MIPMAP_TEXTURE_DEPTH,		/* Xgl_usgn32 :: 0 NULL (RO) */
/*NI*/    XGL_MIPMAP_TEXTURE_LEVELS,		/* Xgl_usgn32 :: 0 NULL */
/*NI*/    XGL_MIPMAP_TEXTURE_MEM_RAS_LIST,	/* Xgl_mem_ras [] :: NULL */
    /*
     * Attributes for yet to be defined objects can be added here.
     */
    XGL_TBD_ATTR = 1900,		/* Unused */
    /*
     * Environment context attributes (non-pushable)
     */
    XGL_CTX_ATTR_ENV = 2500,		/* Unused */
    XGL_CTX_DEVICE,			/* Xgl_dev :: NULL */
    XGL_CTX_DEFERRAL_MODE,		/* Xgl_deferral_mode ::XGL_DEFER_ASTI */
    XGL_CTX_RENDERING,			/* Xgl_boolean :: TRUE */
    XGL_CTX_RENDER_BUFFER,		/* Xgl_render_mode :: 
					 * XGL_RENDER_DRAW_BUFFER
					 */
    XGL_CTX_RENDERING_ORDER,		/* Xgl_rendering_order :: 
					 * XGL_RENDERING_ORDER_GIVEN
					 */
    XGL_CTX_MODEL_TRANS,		/* Xgl_trans :: (identity) */
    XGL_CTX_MC_TO_DC_TRANS,		/* Xgl_trans :: (identity) */
    XGL_CTX_VDC_ORIENTATION,		/* Xgl_vdc_orientation :: 
					 * XGL_Y_DOWN_Z_AWAY
					 */
    XGL_CTX_MODEL_TRANS_STACK_SIZE,	/* Xgl_usgn32 :: 0 */
    XGL_CTX_PICK_BUFFER_SIZE,		/* Xgl_usgn32 :: 256 */
    XGL_CTX_PICK_ENABLE,		/* Xgl_boolean :: FALSE */
    XGL_CTX_PICK_STYLE,			/* Xgl_pick_style :: XGL_PICK_LAST_N */
    XGL_CTX_PICK_APERTURE,		/* Xgl_bounds_d2d * (for 2D) :: 
					 * [-1,1]x[-1,1]
					 * Xgl_bounds_d3d * (for 3D) ::
					 * [-1,1]x[-1,1]x[-1,1]
					 */
    XGL_CTX_PICK_SURF_STYLE,		/* Xgl_pick_surf_style :: 
					 * XGL_PICK_SURF_AS_SOLID
					 */
    XGL_CTX_VIEW_MODEL_DATA_TYPE,	/* Xgl_data_type :: XGL_DATA_FLT */
    XGL_CTX_GEOM_DATA_IS_VOLATILE,	/* Xgl_boolean :: TRUE */
    XGL_3D_CTX_NORMAL_TRANS,		/* Xgl_trans :: (identity) */
    XGL_3D_CTX_LIGHT_NUM,		/* Xgl_usgn32 :: 0 */
    XGL_3D_CTX_LIGHTS,			/* Xgl_light [] :: NULL */
/*NI*/    XGL_3D_CTX_SURF_FRONT_DMAP_NUM,	/* Xgl_usgn32 :: 0 */
/*NI*/    XGL_3D_CTX_SURF_FRONT_DMAP,		/* Xgl_data_map [] :: NULL */
/*NI*/    XGL_3D_CTX_SURF_BACK_DMAP_NUM,	/* Xgl_usgn32 :: 0 */
/*NI*/    XGL_3D_CTX_SURF_BACK_DMAP,		/* Xgl_data_map [] :: NULL */
/*NI*/    XGL_CTX_GCACHE_ADVICE,		/* Xgl_gcache_advice * :: */
    /*
     * Graphics context attributes -- view model
     */
    XGL_CTX_ATTR_GFX = 2600,		/* Unused */
    XGL_CTX_LOCAL_MODEL_TRANS,		/* Xgl_trans :: (identity) */
    XGL_CTX_GLOBAL_MODEL_TRANS,		/* Xgl_trans :: (identity) */
    XGL_CTX_VIEW_TRANS,			/* Xgl_trans :: (identity) */
    XGL_CTX_VIEW_CLIP_BOUNDS,		/* Xgl_bounds_d2d * (for 2D) ::
					 * [-1,1]x[-1,1]
					 * Xgl_bounds_d3d * (for 3D) ::
					 * [-1,1]x[-1,1]x[0,1]
					 */
    XGL_CTX_VDC_WINDOW,			/* Xgl_bounds_d2d * (for 2D) :: 
					 * [-1,1]x[-1,1]
					 * Xgl_bounds_d3d * (for 3D) ::
					 * [-1,1]x[-1,1]x[0,1]
					 */
    XGL_CTX_DC_VIEWPORT,		/* Xgl_bounds_d2d * (for 2D) :: 
					 * [-1,1]x[-1,1]
					 * Xgl_bounds_d3d * (for 3D) ::
					 * [-1,1]x[-1,1]x[0,1]
					 */
    XGL_CTX_CLIP_PLANES,		/* Xgl_clip_planes :: NULL */
    XGL_CTX_VDC_MAP,			/* Xgl_vdc_map :: XGL_VDC_MAP_DEVICE */
    XGL_3D_CTX_MODEL_CLIP_PLANE_NUM,	/* Xgl_usgn32 :: 0 */
    XGL_3D_CTX_MODEL_CLIP_PLANES,	/* Xgl_plane * :: NULL */
    XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY,	/* Xgl_boolean :: TRUE */
    /*
     * Graphics context attributes -- depth cueing
     */
    XGL_3D_CTX_DEPTH_CUE_INTERP,	/* Xgl_boolean :: TRUE */
    XGL_3D_CTX_DEPTH_CUE_MODE,		/* Xgl_depth_cue_mode :: 
					 * XGL_DEPTH_CUE_OFF
					 */
    XGL_3D_CTX_DEPTH_CUE_COLOR,		/* Xgl_color * :: RGB (0,0,0) */
    XGL_3D_CTX_DEPTH_CUE_REF_PLANES,	/* double [2] :: (0.0,1.0) */
    XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS,	/* float [2] :: (1.0,0.0) */
    /*
     * Graphics context attributes -- general rendering
     */
    XGL_CTX_THRESHOLD,			/* Xgl_threshold :: (1,1,1) */
    XGL_CTX_PLANE_MASK,			/* Xgl_usgn32 :: (Xgl_usgn32)-1 */
    XGL_CTX_ROP,			/* Xgl_rop_mode :: XGL_ROP_COPY */
    XGL_CTX_BACKGROUND_COLOR,		/* Xgl_color * :: */
    XGL_CTX_RASTER_FILL_STYLE,		/* Xgl_raster_fill_style :: 
					 * XGL_RAS_FILL_COPY
					 */
    XGL_CTX_RASTER_STIPPLE_COLOR,	/* Xgl_color * :: */
    XGL_CTX_RASTER_FPAT_POSITION,	/* Xgl_pt_i2d * :: (0,0) */
    XGL_CTX_RASTER_FPAT,		/* Xgl_mem_ras :: NULL */
    XGL_CTX_NEW_FRAME_ACTION,		/* Xgl_ctx_new_frame_action ::
                                         * XGL_CTX_NEW_FRAME_CLEAR
                                         */
    XGL_3D_CTX_HLHSR_MODE,		/* Xgl_hlhsr_mode :: XGL_HLHSR_NONE */
    XGL_3D_CTX_HLHSR_DATA,		/* Xgl_hlhsr_data :: */
    XGL_3D_CTX_Z_BUFFER_COMP_METHOD,	/* Xgl_z_comp_method ::
					 * XGL_Z_COMP_LESS_THAN_OR_EQUAL
					 */
    XGL_3D_CTX_Z_BUFFER_WRITE_MASK,	/* Xgl_usgn32 :: 0xffffffff */
    XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER,	/* Xgl_boolean :: TRUE */
/*NI*/    XGL_3D_CTX_BLEND_DRAW_MODE,		/* Xgl_blend_draw_mode ::
					 * XGL_BLEND_DRAW_ALL
					 */
    XGL_3D_CTX_ACCUM_OP_DEST,		/* Xgl_buffer_sel :: 
					 * XGL_BUFFER_SEL_NONE
					 */
    XGL_3D_CTX_JITTER_OFFSET,		/* Xgl_pt_d2d * :: {0.0,0.0} */
    /*
     * Graphics context attributes -- line rendering
     */
/*NI*/    XGL_CTX_LINE_AA_BLEND_EQ,		/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_CTX_LINE_AA_FILTER_WIDTH,	/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_CTX_LINE_AA_FILTER_SHAPE,	/* Xgl_filter_shape :: 
					 * XGL_FILTER_GAUSSIAN
					 */
    XGL_CTX_LINE_COLOR,			/* Xgl_color * :: */
    XGL_CTX_LINE_CAP,			/* Xgl_line_cap :: XGL_CAP_BUTT */
    XGL_CTX_LINE_JOIN,			/* Xgl_line_join :: XGL_JOIN_MITER */
    XGL_CTX_LINE_MITER_LIMIT,		/* float :: 10.0 */
    XGL_CTX_LINE_STYLE,			/* Xgl_line_style :: XGL_LINE_SOLID */
    XGL_CTX_LINE_PATTERN,		/* Xgl_lpat :: xgl_lpat_dotted */
    XGL_CTX_LINE_ALT_COLOR,		/* Xgl_color * :: */
    XGL_CTX_LINE_WIDTH_SCALE_FACTOR,	/* float :: 0.0 */
    XGL_CTX_LINE_COLOR_SELECTOR,	/* Xgl_line_color_sel :: 
					 * XGL_LINE_COLOR_VERTEX
					 */
    /*
     * Graphics context attributes -- line rendering (3D)
     */
    XGL_3D_CTX_LINE_COLOR_INTERP,	/* Xgl_boolean :: FALSE */
    /*
     * Graphics context attributes -- curve and surface maximum tesselation
     */
    XGL_CTX_MIN_TESSELLATION,		/* Xgl_usgn32 :: 1 */
    XGL_CTX_MAX_TESSELLATION,		/* Xgl_usgn32 :: 64 */
    /*
     * Graphics context attributes -- curve rendering
     */
    XGL_CTX_NURBS_CURVE_APPROX,		/* Xgl_curve_approx ::
					 * XGL_CURVE_CONST_PARAM_SUBDIV_
					 * BETWEEN_KNOTS
					 */
    XGL_CTX_NURBS_CURVE_APPROX_VAL,	/* float :: 10.0 */
    /*
     * Graphics context attributes -- surface rendering
     */
/*NI*/    XGL_CTX_SURF_AA_BLEND_EQ,		/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_CTX_SURF_AA_FILTER_WIDTH,	/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_CTX_SURF_AA_FILTER_SHAPE,	/* Xgl_filter_shape :: 
					 * XGL_FILTER_GAUSSIAN
					 */
    XGL_CTX_SURF_FRONT_COLOR,		/* Xgl_color * :: */
    XGL_CTX_SURF_FRONT_FILL_STYLE,	/* Xgl_surf_fill_style ::
					 * XGL_SURF_FILL_SOLID
					 */
    XGL_CTX_SURF_INTERIOR_RULE,		/* Xgl_interior_rule :: XGL_EVEN_ODD */
    XGL_CTX_SURF_FRONT_FPAT_POSITION,	/* Xgl_pt_i2d * :: (0,0) */
    XGL_CTX_SURF_FRONT_FPAT,		/* Xgl_mem_ras :: NULL */
    XGL_CTX_SURF_FRONT_COLOR_SELECTOR,	/* Xgl_surf_color_sel :: 
					 * XGL_SURF_COLOR_VERTEX_ILLUM_DEP
					 */
    XGL_CTX_SURF_EDGE_FLAG,		/* Xgl_boolean :: FALSE */
/*NI*/    XGL_CTX_EDGE_AA_BLEND_EQ,		/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_CTX_EDGE_AA_FILTER_WIDTH,	/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_CTX_EDGE_AA_FILTER_SHAPE,	/* Xgl_filter_shape :: 
					 * XGL_FILTER_GAUSSIAN
					 */
    XGL_CTX_EDGE_COLOR,			/* Xgl_color * :: */
    XGL_CTX_EDGE_CAP,			/* Xgl_line_cap :: XGL_CAP_BUTT */
    XGL_CTX_EDGE_JOIN,			/* Xgl_line_join :: XGL_JOIN_MITER */
    XGL_CTX_EDGE_MITER_LIMIT,		/* float :: 10.0 */
    XGL_CTX_EDGE_STYLE,			/* Xgl_line_style :: XGL_LINE_SOLID */
    XGL_CTX_EDGE_PATTERN,		/* Xgl_lpat :: xgl_lpat_dotted */
    XGL_CTX_EDGE_ALT_COLOR,		/* Xgl_color * :: */
    XGL_CTX_EDGE_WIDTH_SCALE_FACTOR,	/* float :: 0.0 */
    XGL_CTX_ARC_FILL_STYLE,		/* Xgl_arc_fill_style ::
					 * XGL_ARC_SECTOR
					 */
    /*
     * Graphics context attributes -- surface rendering (3D)
     */
    XGL_3D_CTX_SURF_DC_OFFSET,		/* Xgl_boolean :: FALSE */
    XGL_3D_CTX_SURF_FACE_CULL,		/* Xgl_surf_cull_mode :: XGL_CULL_OFF */
    XGL_3D_CTX_SURF_FACE_DISTINGUISH,	/* Xgl_boolean :: FALSE */
    XGL_3D_CTX_SURF_NORMAL_FLIP,	/* Xgl_boolean :: FALSE */
/*NI*/    XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG,/* Xgl_boolean :: FALSE */
    XGL_3D_CTX_SURF_BACK_COLOR,		/* Xgl_color * :: */
    XGL_3D_CTX_SURF_BACK_FILL_STYLE,	/* Xgl_surf_fill_style ::
					 * XGL_SURF_FILL_SOLID
					 */
    XGL_3D_CTX_SURF_BACK_FPAT_POSITION,	/* Xgl_pt_i2d * :: (0,0) */
    XGL_3D_CTX_SURF_BACK_FPAT,		/* Xgl_ras :: NULL */
    XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR,/* Xgl_surf_color_sel :: 
					 * XGL_SURF_COLOR_VERTEX_ILLUM_DEP
					 */
/*NI*/    XGL_3D_CTX_SURF_FRONT_TRANSP,	/* float :: 0.0 */
/*NI*/    XGL_3D_CTX_SURF_BACK_TRANSP,	/* float :: 0.0 */
    XGL_3D_CTX_SURF_FRONT_ILLUMINATION,	/* Xgl_surf_illumination :: 
					 * XGL_ILLUM_NONE
					 */
    XGL_3D_CTX_SURF_BACK_ILLUMINATION,	/* Xgl_surf_illumination :: 
					 * XGL_ILLUM_NONE
					 */
    XGL_3D_CTX_SURF_FRONT_AMBIENT,	/* float :: 0.0 */
    XGL_3D_CTX_SURF_BACK_AMBIENT,	/* float :: 0.0 */
    XGL_3D_CTX_SURF_FRONT_DIFFUSE,	/* float :: 1.0 */
    XGL_3D_CTX_SURF_BACK_DIFFUSE,	/* float :: 1.0 */
    XGL_3D_CTX_SURF_FRONT_SPECULAR,	/* float :: 0.0 */
    XGL_3D_CTX_SURF_BACK_SPECULAR,	/* float :: 0.0 */
    XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR, /* Xgl_color * :: */
    XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR,  /* Xgl_color * :: */
    XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER, /* float :: 32.0 */
    XGL_3D_CTX_SURF_BACK_SPECULAR_POWER,  /* float :: 32.0 */
/*NI*/    XGL_3D_CTX_SURF_FRONT_HIGHLIGHT,	/* float :: 0.5 */
/*NI*/    XGL_3D_CTX_SURF_BACK_HIGHLIGHT,	/* float :: 0.5 */
    XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT,/* Xgl_light_enable_component :: 
					   * XGL_LIGHT_ENABLE_COMP_AMBIENT | 
					   * XGL_LIGHT_ENABLE_COMP_DIFFUSE
					   */
    XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT, /* Xgl_light_enable_component ::
					   * XGL_LIGHT_ENABLE_COMP_AMBIENT | 
					   * XGL_LIGHT_ENABLE_COMP_DIFFUSE
					   */
/*NI*/    XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE,	/* Xgl_light_enable_type :: 
					 * XGL_LIGHT_ENABLE_TYPE_AMBIENT | 
					 * XGL_LIGHT_ENABLE_TYPE_DIRECTIONAL |
					 * XGL_LIGHT_ENABLE_TYPE_POSITIONAL |
					 * XGL_LIGHT_ENABLE_TYPE_SPOT
					 */
/*NI*/    XGL_3D_CTX_SURF_BACK_LIGHT_TYPE,	/* Xgl_light_enable_type :: 
					 * XGL_LIGHT_ENABLE_AMBIENT | 
					 * XGL_LIGHT_ENABLE_DIRECTIONAL |
					 * XGL_LIGHT_ENABLE_POSITIONAL |
					 * XGL_LIGHT_ENABLE_SPOT
					 */
/*NI*/    XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES,/* Xgl_boolean [] :: NULL */
/*NI*/    XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES,	/* Xgl_boolean [] :: NULL */
    XGL_3D_CTX_SURF_GEOM_NORMAL,	/* Xgl_geom_normal :: 
					 * XGL_GEOM_NORMAL_FIRST_POINTS
					 */
/*NI*/    XGL_3D_CTX_SURF_TRANSP_BLEND_EQ,	/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_3D_CTX_SURF_TRANSP_METHOD,	/* Xgl_transp_method ::
					 * XGL_TRANSP_NONE
					 */
    XGL_3D_CTX_LIGHT_SWITCHES,		/* Xgl_boolean [] :: NULL */
    /*
     * Graphics context attributes -- curved surface rendering
     */
    XGL_CTX_NURBS_SURF_APPROX,		/* Xgl_surf_approx ::
					 * XGL_SURF_CONST_PARAM_SUBDIV_
					 * BETWEEN_KNOTS
					 */
    XGL_CTX_NURBS_SURF_APPROX_VAL_U,	/* float :: 10.0 */
    XGL_CTX_NURBS_SURF_APPROX_VAL_V,	/* float :: 10.0 */
    XGL_CTX_NURBS_SURF_PARAM_STYLE,	/* Xgl_nurbs_surf_param_style ::
					 * XGL_SURF_PLAIN
					 */
    XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT, /* Xgl_iso_curve_placement ::
					     * XGL_ISO_CURVE_BETWEEN_KNOTS
					     */
    XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM,	/* Xgl_usgn32 :: 0 */
    XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM, /* Xgl_usgn32 :: 0 */
/* NI */    XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM,	/* Xgl_usgn32 :: 0 */
/* NI */    XGL_CTX_NURBS_SURF_LEVEL_PLANES,	/* Xgl_level_planes * :: */

    /*
     * Graphics context attributes -- marker rendering
     */
    XGL_CTX_MARKER,			/* Xgl_marker :: xgl_marker_plus */
/*NI*/    XGL_CTX_MARKER_AA_BLEND_EQ,		/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_CTX_MARKER_AA_FILTER_WIDTH,	/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_CTX_MARKER_AA_FILTER_SHAPE,	/* Xgl_filter_shape :: 
					 * XGL_FILTER_GAUSSIAN
					 */
    XGL_CTX_MARKER_COLOR,		/* Xgl_color * :: */
    XGL_CTX_MARKER_SCALE_FACTOR,	/* float :: 1.0 */
    XGL_CTX_MARKER_COLOR_SELECTOR,	/* Xgl_marker_color_sel :: 
					 * XGL_MARKER_COLOR_POINT
					 */
    /*
     * Graphics context attributes -- stroke text
     */
    XGL_CTX_SFONT_0,			/* Xgl_sfont :: */
    XGL_CTX_SFONT_1,			/* Xgl_sfont :: */
    XGL_CTX_SFONT_2,			/* Xgl_sfont :: */
    XGL_CTX_SFONT_3,			/* Xgl_sfont :: */
/*NI*/    XGL_CTX_STEXT_AA_BLEND_EQ,		/* Xgl_blend_eq :: XGL_BLEND_NONE */
/*NI*/    XGL_CTX_STEXT_AA_FILTER_WIDTH,	/* Xgl_usgn32 :: 1 */
/*NI*/    XGL_CTX_STEXT_AA_FILTER_SHAPE,	/* Xgl_filter_shape :: 
					 * XGL_FILTER_GAUSSIAN
					 */
    XGL_CTX_STEXT_CHAR_ENCODING,	/* Xgl_char_encoding ::
					 * XGL_SINGLE_STR | XGL_CHAR_MBY
					 */
    XGL_CTX_STEXT_CHAR_HEIGHT,		/* float :: 100.0 */
    XGL_CTX_STEXT_CHAR_SPACING,		/* float :: 0.0 */
    XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR,/* float :: 1.0 */
    XGL_CTX_STEXT_PATH,			/* Xgl_stext_path :: 
					 * XGL_STEXT_PATH_RIGHT
					 */
    XGL_CTX_STEXT_CHAR_UP_VECTOR,	/* Xgl_pt_f2d * :: (0.0, 1.0) */
    XGL_CTX_STEXT_CHAR_SLANT_ANGLE,	/* float :: 0.0 */
    XGL_CTX_STEXT_ALIGN_HORIZ,		/* Xgl_stext_align_horiz :: 
					 * XGL_STEXT_ALIGN_HORIZ_NORMAL
					 */
    XGL_CTX_STEXT_ALIGN_VERT,		/* Xgl_stext_align_vert :: 
					 * XGL_STEXT_ALIGN_VERT_NORMAL
					 */
    XGL_CTX_STEXT_PRECISION,		/* Xgl_stext_precision :: 
					 * XGL_STEXT_PRECISION_STROKE
					 */
    XGL_CTX_STEXT_COLOR,		/* Xgl_color * :: */
    /*
     * Graphics context attributes -- annotation text
     */
    XGL_CTX_ATEXT_CHAR_HEIGHT,		/* float :: 100.0 */
    XGL_CTX_ATEXT_CHAR_UP_VECTOR,	/* Xgl_pt_f2d * :: (0.0, 1.0) */
    XGL_CTX_ATEXT_CHAR_SLANT_ANGLE,	/* float :: 0.0 */
    XGL_CTX_ATEXT_STYLE,		/* Xgl_atext_style ::
					 * XGL_ATEXT_STYLE_NORMAL 
					 */
    XGL_CTX_ATEXT_PATH,			/* Xgl_stext_path :: 
					 * XGL_STEXT_PATH_RIGHT
					 */
    XGL_CTX_ATEXT_ALIGN_HORIZ,		/* Xgl_stext_align_horiz ::
                                         * XGL_STEXT_ALIGN_HORIZ_NORMAL
                                         */
    XGL_CTX_ATEXT_ALIGN_VERT, 		/* Xgl_stext_align_vert ::
                                         * XGL_STEXT_ALIGN_VERT_NORMAL
                                         */
    /*
     * Graphics context attributes -- picking
     */
    XGL_CTX_PICK_ID_1,			/* Xgl_usgn32 :: 0 */
    XGL_CTX_PICK_ID_2,			/* Xgl_usgn32 :: 0 */
    /*
     * Add graphics context attributes BELOW after FCS of XGL 3.0.
     *vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv*/

    /*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*
     * Add graphics context attributes ABOVE after FCS of XGL 3.0.
     * The enumerated values of all graphics context attributes must
     * not exceed XGL_CTX_ATTR_GFX_MAX, which is used to determine
     * how many attributes can be pushed.
     */
    XGL_CTX_ATTR_GFX_MAX = 2850		/* Unused */

} Xgl_attribute;


/* Axes for rotation transforms */
typedef enum {
    XGL_AXIS_X, 
    XGL_AXIS_Y, 
    XGL_AXIS_Z
} Xgl_axis;


/* Blend equation */
/*NI*/typedef enum {
/*NI*/    XGL_BLEND_NONE,
/*NI*/    XGL_BLEND_ARBITRARY_BG,
/*NI*/    XGL_BLEND_CONST_BG,
/*NI*/    XGL_BLEND_ADD_TO_BG
/*NI*/} Xgl_blend_eq;


/* Blend draw mode */
/*NI*/typedef enum {
/*NI*/    XGL_BLEND_DRAW_ALL,
/*NI*/    XGL_BLEND_DRAW_NOT_BLENDED,
/*NI*/    XGL_BLEND_DRAW_BLENDED
/*NI*/} Xgl_blend_draw_mode;


/* Buffer selector */
typedef		Xgl_sgn32	Xgl_buffer_sel;
#define		XGL_BUFFER_SEL_Z        -5
#define		XGL_BUFFER_SEL_ACCUM    -4
#define		XGL_BUFFER_SEL_DRAW     -3
#define		XGL_BUFFER_SEL_DISPLAY  -2
#define		XGL_BUFFER_SEL_NONE     -1


/* Flags for enabling view clip planes */
typedef		Xgl_usgn32	Xgl_clip_planes;
#define		XGL_CLIP_XMIN		0x01
#define		XGL_CLIP_XMAX		0x02
#define		XGL_CLIP_YMIN		0x04
#define		XGL_CLIP_YMAX		0x08
#define		XGL_CLIP_ZMIN		0x10
#define		XGL_CLIP_ZMAX		0x20


/* Context new-frame action */
typedef         Xgl_usgn32       Xgl_ctx_new_frame_action;
#define         XGL_CTX_NEW_FRAME_NONE           0x00
#define         XGL_CTX_NEW_FRAME_VRETRACE       0x01
#define         XGL_CTX_NEW_FRAME_CLEAR          0x02
#define         XGL_CTX_NEW_FRAME_HLHSR_ACTION   0x04
#define         XGL_CTX_NEW_FRAME_SWITCH_BUFFER  0x08


/* Curve approximation methods */
typedef enum {
    XGL_CURVE_UNUSED,	/* was XGL_CURVE_CONST_PARAM_SUBDIV */
    XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
    XGL_CURVE_METRIC_WC,
    XGL_CURVE_METRIC_VDC,
    XGL_CURVE_METRIC_DC,
    XGL_CURVE_CHORDAL_DEVIATION_WC,
    XGL_CURVE_CHORDAL_DEVIATION_VDC,
    XGL_CURVE_CHORDAL_DEVIATION_DC,
    XGL_CURVE_RELATIVE_WC,
    XGL_CURVE_RELATIVE_VDC,
    XGL_CURVE_RELATIVE_DC
} Xgl_curve_approx;



/* Data types */
typedef enum {
    XGL_DATA_INT,
    XGL_DATA_FLT,
    XGL_DATA_DBL
} Xgl_data_type;


/* Deferral modes for determining whether to buffer rendering operations */
typedef enum {
    XGL_DEFER_ASTI,
    XGL_DEFER_ASAP
} Xgl_deferral_mode;


/* Depth cue modes */
typedef enum {
    XGL_DEPTH_CUE_OFF,
    XGL_DEPTH_CUE_LINEAR,
    XGL_DEPTH_CUE_SCALED
} Xgl_depth_cue_mode;


/*NI*//* Device new-frame action */
/*NI*/typedef         Xgl_usgn32       Xgl_dev_new_frame_action;
/*NI*/
#define         XGL_DEV_NEW_FRAME_NONE           0x00	/*NI*/
#define         XGL_DEV_NEW_FRAME_VRETRACE       0x01	/*NI*/
#define         XGL_DEV_NEW_FRAME_CLEAR          0x02	/*NI*/
/*NI*/


/* Graphics library error types */
typedef enum {
    XGL_ERROR_RECOVERABLE,
    XGL_ERROR_NONRECOVERABLE
} Xgl_error_type;


/* Information available with polygonal facets */
#define	XGL_F_NCLR	0x0	/* Contains no color */
#define	XGL_F__CLR	0x1	/* Contains color */
#define	XGL_F_NNOR	0x0	/* Contains no normal */
#define	XGL_F__NOR	0x2	/* Contains normal */
#define	XGL_F_NDAT	0x0	/* Contains no data-mapping values */
#define	XGL_F__DAT	0x4	/* Contains data-mapping values */

typedef enum {
    XGL_FACET_NONE		= XGL_F_NCLR | XGL_F_NNOR | XGL_F_NDAT, 
    XGL_FACET_COLOR		= XGL_F__CLR | XGL_F_NNOR | XGL_F_NDAT, 
    XGL_FACET_NORMAL		= XGL_F_NCLR | XGL_F__NOR | XGL_F_NDAT, 
    XGL_FACET_COLOR_NORMAL	= XGL_F__CLR | XGL_F__NOR | XGL_F_NDAT,
/*NI*/    XGL_FACET_DATA		= XGL_F_NCLR | XGL_F_NNOR | XGL_F__DAT,
/*NI*/    XGL_FACET_COLOR_DATA	= XGL_F__CLR | XGL_F_NNOR | XGL_F__DAT,
/*NI*/    XGL_FACET_NORMAL_DATA	= XGL_F_NCLR | XGL_F__NOR | XGL_F__DAT,
/*NI*/    XGL_FACET_COLOR_NORMAL_DATA	= XGL_F__CLR | XGL_F__NOR | XGL_F__DAT
} Xgl_facet_type;


/* Filter shape */
/*NI*/typedef enum {
/*NI*/    XGL_FILTER_GAUSSIAN
/*NI*/} Xgl_filter_shape;


/* Flush actions */
typedef         Xgl_usgn32       Xgl_flush_action;
#define		XGL_FLUSH_GEOM_DATA		0x01
#define		XGL_FLUSH_BUFFERS		0x02
#define		XGL_FLUSH_SYNCHRONIZE		0x04
#define		XGL_FLUSH_INSERT_QMARK		0x08	/*NI*/
#define		XGL_FLUSH_GEOM_DATA_TO_QMARK	0x10	/*NI*/


/* Advice for caching of geometric primitives */
/*NI*/typedef		Xgl_usgn32	Xgl_gcache_advice;
#define XGL_CTX_GCACHE_ADVICE_2D_PRIMITIVES		0x00000001  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_3D_PRIMITIVES		0x00000002  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_ANNOTATION_TEXT		0x00000004  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTI_ELLIPTICAL_ARC	0x00000008  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTI_SIMPLE_POLYGON	0x00000010  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTIARC			0x00000020  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTICIRCLE		0x00000040  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTIMARKER		0x00000080  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTIPOLYLINE		0x00000100  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_MULTIRECTANGLE		0x00000200  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_NURBS_CURVE		0x00000400  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_NURBS_SURFACE		0x00000800  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_POLYGON			0x00001000  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_QUADRILATERAL_MESH	0x00002000  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_STROKE_TEXT		0x00004000  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_TRIANGLE_LIST		0x00008000  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_TRIANGLE_STRIP		0x00010000  /*NI*/
#define XGL_CTX_GCACHE_ADVICE_IMAGE			0x00020000  /*NI*/
/*NI*/


/* Modes for storing NURBS geometry in Gcaches */
typedef enum {
    XGL_GCACHE_NURBS_DYNAMIC,
    XGL_GCACHE_NURBS_COMBINED,
    XGL_GCACHE_NURBS_STATIC
} Xgl_gcache_nurbs_mode;


/* Points used in calculation of geometric normals of polygons */
typedef enum {
    XGL_GEOM_NORMAL_FIRST_POINTS,
    XGL_GEOM_NORMAL_LAST_POINTS
} Xgl_geom_normal;


/* Geometry status (bounding box and facet orientation) */
typedef		Xgl_usgn32	Xgl_geom_status;
#define		XGL_GEOM_STATUS_VIEW_ACCEPT	0x01
#define		XGL_GEOM_STATUS_VIEW_REJECT	0x02
#define		XGL_GEOM_STATUS_VIEW_SMALL	0x04
#define		XGL_GEOM_STATUS_MODEL_ACCEPT	0x08
#define		XGL_GEOM_STATUS_MODEL_REJECT	0x10
#define		XGL_GEOM_STATUS_FACING_FRONT	0x20
#define		XGL_GEOM_STATUS_FACING_BACK	0x40


/* Hidden-line/hidden-surface mode */
typedef enum {
    XGL_HLHSR_NONE,
    XGL_HLHSR_Z_BUFFER
} Xgl_hlhsr_mode;


/* Hidden-line/hidden-surface data */
typedef union {
    struct {
	float   z_value;
    } z_buffer;
} Xgl_hlhsr_data;

/* Data structures for xgl_inquire and xgl_inquire_property */

/*NI*/typedef enum {
/*NI*/    XGL_INQ_XGL_20,
/*NI*/    XGL_INQ_FRAME_BUFFER_NAME,
/*NI*/    XGL_INQ_DGA_FLAG,
/*NI*/    XGL_INQ_COLOR_TYPE,
/*NI*/    XGL_INQ_FRAME_BUFFER_DEPTH,
/*NI*/    XGL_INQ_FRAME_BUFFER_WIDTH,
/*NI*/    XGL_INQ_FRAME_BUFFER_HEIGHT,
/*NI*/    XGL_INQ_MAXIMUM_BUFFER_NUM,
/*NI*/    XGL_INQ_PT_TYPE,
/*NI*/    XGL_INQ_HLHSR_MODE,
/*NI*/    XGL_INQ_DB_BUFFER_IS_COPY,
/*NI*/    XGL_INQ_PICKING,
/*NI*/    XGL_INQ_DOUBLE_BUFFER,
/*NI*/    XGL_INQ_INDEXED_COLOR,
/*NI*/    XGL_INQ_TRUE_COLOR,
/*NI*/    XGL_INQ_DEPTH_CUEING,
/*NI*/    XGL_INQ_LIGHTING,
/*NI*/    XGL_INQ_SHADING,
/*NI*/    XGL_INQ_HLHSR,
/*NI*/    XGL_INQ_ANTIALIASING,
/*NI*/    XGL_INQ_MAXIMUM_LIGHT_NUM,
/*NI*/    XGL_INQ_TEXTURE_MAPPING,
/*NI*/    XGL_INQ_TEXTURE_MAP_MEMORY_SIZE,
/*NI*/    XGL_INQ_BACKING_STORE,
/*NI*/    XGL_INQ_ACCUMULATION_BUFFER,
/*NI*/    XGL_INQ_CONVOLUTION_FILTER,
/*NI*/    XGL_INQ_BLINKING,
/*NI*/    XGL_INQ_TRANSPARENCY,
/*NI*/    XGL_INQ_Z_BUFFER_TEST_LE,
/*NI*/    XGL_INQ_Z_BUFFER_TEST_LT,
/*NI*/    XGL_INQ_Z_BUFFER_TEST_EQ,
/*NI*/    XGL_INQ_Z_BUFFER_TEST_GT,
/*NI*/    XGL_INQ_Z_BUFFER_TEST_GE
/*NI*/} Xgl_inq_property;

typedef enum {
    XGL_INQ_NOT_SUPPORTED,
    XGL_INQ_SOFTWARE,
    XGL_INQ_HARDWARE
} Xgl_inq_support_level;

/* Color models returned by inquiry */
typedef struct {
	unsigned	index:1;
	unsigned	rgb:1;
} Xgl_color_type_supported;

/* Point types returned by inquiry */
typedef struct {
	unsigned	pt_dim_2d:1;
	unsigned	pt_dim_3d:1;
	unsigned	pt_type_int:1;
	unsigned	pt_type_float:1;
	unsigned	pt_type_double:1;
} Xgl_pt_type_supported;

/* The essential inquiry data structure */
typedef struct {
    char			*name;
    Xgl_boolean			dga_flag;
    Xgl_color_type_supported	color_type;
    Xgl_sgn32			depth, width, height;
    Xgl_sgn32			maximum_buffer;
    Xgl_boolean			db_buffer_is_copy;
    Xgl_pt_type_supported	pt_type;
    Xgl_hlhsr_mode		hlhsr_mode;
    Xgl_inq_support_level	picking;
    Xgl_inq_support_level	double_buffer;
    Xgl_inq_support_level	indexed_color;
    Xgl_inq_support_level	true_color;
    Xgl_inq_support_level	depth_cueing;
    Xgl_inq_support_level	lighting;
    Xgl_inq_support_level	shading;
    Xgl_inq_support_level	hlhsr;
    Xgl_inq_support_level	antialiasing;
    Xgl_boolean			stereo;
/*NI*/    Xgl_usgn32		reserved[8];
} Xgl_inquire;

/* Rules for determining the interior of filled regions */
typedef enum {
/*NI*/    XGL_NONZERO_WINDING_NUM,
    XGL_EVEN_ODD
} Xgl_interior_rule;


/* Light enable component */
typedef		Xgl_usgn32		Xgl_light_enable_component;
#define		XGL_LIGHT_ENABLE_COMP_AMBIENT		0x01
#define		XGL_LIGHT_ENABLE_COMP_DIFFUSE		0x02
#define		XGL_LIGHT_ENABLE_COMP_SPECULAR		0x04


/* Light enable type */
/*NI*/typedef		Xgl_usgn32		Xgl_light_enable_type;
#define		XGL_LIGHT_ENABLE_TYPE_AMBIENT		0x01	/*NI*/
#define		XGL_LIGHT_ENABLE_TYPE_DIRECTIONAL	0x02	/*NI*/
#define		XGL_LIGHT_ENABLE_TYPE_POSITIONAL	0x04	/*NI*/
#define		XGL_LIGHT_ENABLE_TYPE_SPOT		0x08	/*NI*/
/*NI*/

/* Light types */
typedef enum {
    XGL_LIGHT_AMBIENT,
    XGL_LIGHT_DIRECTIONAL,
    XGL_LIGHT_POSITIONAL,
    XGL_LIGHT_SPOT
} Xgl_light_type;


/* Line cap types */
typedef enum {
    XGL_CAP_BUTT,
    XGL_CAP_ROUND,
    XGL_CAP_SQUARE
} Xgl_line_cap;


/* Line color selector for choosing the source(s) of color for rendering */
typedef enum {
    XGL_LINE_COLOR_CONTEXT,
    XGL_LINE_COLOR_VERTEX
} Xgl_line_color_sel;


/* Line join types */
typedef enum {
    XGL_JOIN_MITER,
    XGL_JOIN_ROUND,
    XGL_JOIN_BEVEL,
    XGL_JOIN_DEVICE
} Xgl_line_join;


/* Line styles (dashing) */
typedef enum {
    XGL_LINE_SOLID,
    XGL_LINE_PATTERNED,
    XGL_LINE_ALT_PATTERNED
} Xgl_line_style;


/* Coordinate system where line pattern is defined */
typedef enum {
    XGL_LPAT_DC,
/*NI*/    XGL_LPAT_WC
} Xgl_lpat_coord_sys;


/* Line pattern offset style */
typedef enum {
    XGL_LPAT_FIXED_OFFSET,
    XGL_LPAT_BALANCED_SEGMENT
} Xgl_lpat_style;


/* Line pattern balanced dash */
typedef enum {
    XGL_LPAT_BAL_DASH_0,
    XGL_LPAT_BAL_DASH_1
} Xgl_lpat_bal_dash;


/* Marker color selector for choosing the source(s) of color for rendering */
typedef enum {
    XGL_MARKER_COLOR_CONTEXT,
    XGL_MARKER_COLOR_POINT
} Xgl_marker_color_sel;


/* Flags for updating the context model transforms */
typedef 	Xgl_usgn32	Xgl_model_trans_request;
#define 	XGL_MTR_PUSH		0x01
#define 	XGL_MTR_POP		0x02
#define 	XGL_MTR_LOCAL_TRANS	0x04
#define 	XGL_MTR_GLOBAL_TRANS	0x08
#define		XGL_MTR_NEW_LEVEL	0x10


/* Picking styles */
typedef enum {
    XGL_PICK_LAST_N,
    XGL_PICK_FIRST_N
} Xgl_pick_style;


/* Quality knob settings */
/*NI*/typedef enum {
/*NI*/    XGL_QUALITY_OFF,
/*NI*/    XGL_QUALITY_HW,
/*NI*/    XGL_QUALITY_FAIR,
/*NI*/    XGL_QUALITY_GOOD
/*NI*/} Xgl_quality;


/* Raster fill styles */
typedef enum {
    XGL_RAS_FILL_COPY,
    XGL_RAS_FILL_STIPPLE,
    XGL_RAS_FILL_OPAQUE_STIPPLE,
/*NI*/    XGL_RAS_FILL_PATTERN,
/*NI*/    XGL_RAS_FILL_STENCIL
} Xgl_raster_fill_style;


/* Color to modify during texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_RENDER_COMP_ALPHA,
/*NI*/    XGL_RENDER_COMP_DIFFUSE_COLOR,
/*NI*/    XGL_RENDER_COMP_REFLECTED_COLOR,
/*NI*/    XGL_RENDER_COMP_FINAL_COLOR
/*NI*/} Xgl_render_component;


/* Rendering order of graphics primitives */
typedef enum {
    XGL_RENDERING_ORDER_GIVEN,
    XGL_RENDERING_ORDER_HLHSR,
    XGL_RENDERING_ORDER_ANY
} Xgl_rendering_order;


/* Raster operations (two styles: Pixrect and X11) */
typedef		Xgl_usgn32		Xgl_rop_mode;

/* Raster operations (Pixrect): XGL_ROP_SRC and XGL_ROP_DST can be combined
 * with the C the binary operators |, &, ^, and the macro XGL_ROP_NOT.
 */
#define		XGL_ROP_CLR		0x0
#define		XGL_ROP_SET		0xF
#define		XGL_ROP_NOT(op)		((op) ^ 0xF)
#define		XGL_ROP_SRC		0xC
#define		XGL_ROP_DST		0xA

/* Raster operations (X11) */
#define		XGL_ROP_CLEAR		(XGL_ROP_CLR)
#define		XGL_ROP_AND		(XGL_ROP_SRC & XGL_ROP_DST)
#define		XGL_ROP_AND_REVERSE	(XGL_ROP_SRC & XGL_ROP_NOT(XGL_ROP_DST))
#define		XGL_ROP_COPY		(XGL_ROP_SRC)
#define		XGL_ROP_AND_INVERTED	(XGL_ROP_NOT(XGL_ROP_SRC) & XGL_ROP_DST)
#define		XGL_ROP_NOOP		(XGL_ROP_DST)
#define		XGL_ROP_XOR		(XGL_ROP_SRC ^ XGL_ROP_DST)
#define		XGL_ROP_OR		(XGL_ROP_SRC | XGL_ROP_DST)
#define		XGL_ROP_NOR		(XGL_ROP_NOT(XGL_ROP_SRC | XGL_ROP_DST))
#define		XGL_ROP_EQUIV		(XGL_ROP_NOT(XGL_ROP_SRC ^ XGL_ROP_DST))
#define		XGL_ROP_INVERT		(XGL_ROP_NOT(XGL_ROP_DST))
#define		XGL_ROP_OR_REVERSE	(XGL_ROP_SRC | XGL_ROP_NOT(XGL_ROP_DST))
#define		XGL_ROP_COPY_INVERTED	(XGL_ROP_NOT(XGL_ROP_SRC))
#define		XGL_ROP_OR_INVERTED	(XGL_ROP_NOT(XGL_ROP_SRC) | XGL_ROP_DST)
#define		XGL_ROP_NAND		(XGL_ROP_NOT(XGL_ROP_SRC & XGL_ROP_DST))


/* Render mode */
typedef		Xgl_usgn32	Xgl_render_mode;
#define		XGL_RENDER_NONE			0x0
#define		XGL_RENDER_DISPLAY_BUFFER	0x1
#define		XGL_RENDER_DRAW_BUFFER		0x2
#define		XGL_RENDER_Z_BUFFER		0x4
#define		XGL_RENDER_ACCUM_BUFFER		0x8


/* Surface approximation methods */
typedef enum {
    XGL_SURF_UNUSED, /* was XGL_SURF_CONST_PARAM_SUBDIV */
    XGL_SURF_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
    XGL_SURF_METRIC_WC,
    XGL_SURF_METRIC_VDC,
    XGL_SURF_METRIC_DC,
    XGL_SURF_PLANAR_DEVIATION_WC,
    XGL_SURF_PLANAR_DEVIATION_VDC,
    XGL_SURF_PLANAR_DEVIATION_DC,
    XGL_SURF_RELATIVE_WC,
    XGL_SURF_RELATIVE_VDC,
    XGL_SURF_RELATIVE_DC
} Xgl_surf_approx;



/* Surface color selector for choosing the source(s) of color for rendering */
typedef enum {
    XGL_SURF_COLOR_CONTEXT,
    XGL_SURF_COLOR_FACET,
    XGL_SURF_COLOR_VERTEX_ILLUM_DEP,
    XGL_SURF_COLOR_VERTEX_ILLUM_INDEP
} Xgl_surf_color_sel;


/* Surface cull modes for polygonal facets */
typedef enum {
    XGL_CULL_OFF,
    XGL_CULL_FRONT,
    XGL_CULL_BACK
} Xgl_surf_cull_mode;


/* Fill styles for polygonal facets */
typedef enum {
    XGL_SURF_FILL_SOLID,
    XGL_SURF_FILL_STIPPLE,
    XGL_SURF_FILL_OPAQUE_STIPPLE,
    XGL_SURF_FILL_PATTERN,
    XGL_SURF_FILL_HOLLOW,
    XGL_SURF_FILL_EMPTY
} Xgl_surf_fill_style;


/* Illumination calculations for polygonal surfaces */
typedef enum {
    XGL_ILLUM_NONE,
    XGL_ILLUM_NONE_INTERP_COLOR,
    XGL_ILLUM_PER_FACET,
    XGL_ILLUM_PER_VERTEX,
/*NI*/    XGL_ILLUM_HIGHLIGHT,
/*NI*/    XGL_ILLUM_PER_PIXEL_DOT,
/*NI*/    XGL_ILLUM_PER_PIXEL_NORMAL
} Xgl_surf_illumination;


/* Character encoding schemes and string structures for XGL text */
typedef struct {
    Xgl_object		font_obj;	/* Each mono-encoded string has its */
    char		*text;		/* font and C type sting of characters */
} Xgl_mono_text;

typedef struct {
    Xgl_usgn32		mono_num;	/* number of mono-encoded strings */
    Xgl_mono_text	*mono_list;	/* array of mono-encoded strings */
} Xgl_mono_text_list;

/* Defines for the text/character encoding */
typedef		Xgl_usgn32	Xgl_char_encoding;
#define 	XGL_CHAR_MBY	0x0
#define 	XGL_CHAR_ISO	0x1
#define 	XGL_SINGLE_STR	0x0
#define 	XGL_MULTI_STR	0x2


/* Horizontal text alignment for stroke text */
typedef enum {
    XGL_STEXT_ALIGN_HORIZ_LEFT,
    XGL_STEXT_ALIGN_HORIZ_CENTER,
    XGL_STEXT_ALIGN_HORIZ_RIGHT,
    XGL_STEXT_ALIGN_HORIZ_NORMAL
} Xgl_stext_align_horiz;


/* Vertical text alignment for stroke text */
typedef enum {
    XGL_STEXT_ALIGN_VERT_TOP,
    XGL_STEXT_ALIGN_VERT_CAP,
    XGL_STEXT_ALIGN_VERT_HALF,
    XGL_STEXT_ALIGN_VERT_BASE,
    XGL_STEXT_ALIGN_VERT_BOTTOM,
    XGL_STEXT_ALIGN_VERT_NORMAL
} Xgl_stext_align_vert;


/* Text path for stroke text */
typedef enum {
    XGL_STEXT_PATH_RIGHT,
    XGL_STEXT_PATH_LEFT,
    XGL_STEXT_PATH_UP,
    XGL_STEXT_PATH_DOWN
} Xgl_stext_path;


/* Text precision for stroke text */
typedef enum {
    XGL_STEXT_PRECISION_STROKE,
/*NI*/    XGL_STEXT_PRECISION_CHAR,
/*NI*/    XGL_STEXT_PRECISION_STRING
} Xgl_stext_precision;


/* Annotation text style */
typedef enum {
    XGL_ATEXT_STYLE_NORMAL,
    XGL_ATEXT_STYLE_LINE
} Xgl_atext_style;


/* Boundary operation for texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_TEXTURE_BOUNDARY_CLAMP,
/*NI*/    XGL_TEXTURE_BOUNDARY_WRAP, 
/*NI*/    XGL_TEXTURE_BOUNDARY_TRANSPARENT
/*NI*/} Xgl_texture_boundary;


/* Interpolation method for texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_TEXTURE_INTERP_POINT,
/*NI*/    XGL_TEXTURE_INTERP_BILINEAR,
/*NI*/    XGL_TEXTURE_INTERP_MIPMAP_POINT,
/*NI*/    XGL_TEXTURE_INTERP_MIPMAP_BILINEAR,
/*NI*/    XGL_TEXTURE_INTERP_MIPMAP_TRILINEAR
/*NI*/} Xgl_texture_interp_method;


/* Operation for texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_TEXTURE_OP_NONE,
/*NI*/    XGL_TEXTURE_OP_MODULATE,
/*NI*/    XGL_TEXTURE_OP_REPLACE,
/*NI*/    XGL_TEXTURE_OP_DECAL,
/*NI*/    XGL_TEXTURE_OP_BLEND
/*NI*/} Xgl_texture_op;

/* Parametrization type for texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_TEXTURE_PARAM_EXPLICIT,
/*NI*/    XGL_TEXTURE_PARAM_GEN_LINEAR,
/*NI*/    XGL_TEXTURE_PARAM_GEN_AFFINE, 
/*NI*/    XGL_TEXTURE_PARAM_GEN_PLANAR,
/*NI*/    XGL_TEXTURE_PARAM_GEN_SPHERE,
/*NI*/    XGL_TEXTURE_PARAM_GEN_CUBE,
/*NI*/    XGL_TEXTURE_PARAM_GEN_CYLINDER,
/*NI*/    XGL_TEXTURE_PARAM_GEN_CONE,
/*NI*/    XGL_TEXTURE_PARAM_GEN_QUADRIC,
/*NI*/    XGL_TEXTURE_PARAM_GEN_CUBIC,
/*NI*/    XGL_TEXTURE_PARAM_GEN_POLYNOM   
/*NI*/} Xgl_texture_param_type;


/* Type of texture mapping */
/*NI*/typedef enum {
/*NI*/    XGL_TEXTURE_TYPE_MIPMAP
/*NI*/} Xgl_texture_type;


/* Transform spatial dimensions */
typedef enum {
    XGL_TRANS_2D,
    XGL_TRANS_3D
} Xgl_trans_dimension;


/* Transform indices */
typedef enum {
    XGL_TRANS_INDEX_IDENTITY = 0,
    XGL_TRANS_INDEX_TRANSLATION,
    XGL_TRANS_INDEX_SCALE,
    XGL_TRANS_INDEX_ROTATION,
    XGL_TRANS_INDEX_WINDOW,
    XGL_TRANS_INDEX_SHEAR_SCALE,
    XGL_TRANS_INDEX_LENGTH_PRESERV,
    XGL_TRANS_INDEX_ANGLE_PRESERV,
    XGL_TRANS_INDEX_AFFINE,
    XGL_TRANS_INDEX_LIM_PERSPECTIVE,
    XGL_TRANS_INDEX_MAX
} Xgl_trans_index;


/* Transform groups */
typedef		Xgl_usgn32	Xgl_trans_group;
#define	XGL_TRANS_GROUP_IDENTITY	(1 << XGL_TRANS_INDEX_IDENTITY)
#define	XGL_TRANS_GROUP_TRANSLATION	(1 << XGL_TRANS_INDEX_TRANSLATION)
#define	XGL_TRANS_GROUP_SCALE		(1 << XGL_TRANS_INDEX_SCALE)
#define	XGL_TRANS_GROUP_ROTATION	(1 << XGL_TRANS_INDEX_ROTATION)
#define	XGL_TRANS_GROUP_WINDOW		(1 << XGL_TRANS_INDEX_WINDOW)
#define	XGL_TRANS_GROUP_SHEAR_SCALE	(1 << XGL_TRANS_INDEX_SHEAR_SCALE)
#define	XGL_TRANS_GROUP_LENGTH_PRESERV	(1 << XGL_TRANS_INDEX_LENGTH_PRESERV)
#define	XGL_TRANS_GROUP_ANGLE_PRESERV	(1 << XGL_TRANS_INDEX_ANGLE_PRESERV)
#define	XGL_TRANS_GROUP_AFFINE		(1 << XGL_TRANS_INDEX_AFFINE)
#define	XGL_TRANS_GROUP_LIM_PERSPECTIVE	(1 << XGL_TRANS_INDEX_LIM_PERSPECTIVE)

/*
 * Transform memberships to groups
 */
typedef		Xgl_usgn32	Xgl_trans_member;
#define	XGL_TRANS_MEMBER_IDENTITY	(XGL_TRANS_GROUP_IDENTITY | \
					XGL_TRANS_GROUP_TRANSLATION | \
					XGL_TRANS_GROUP_SCALE | \
					XGL_TRANS_GROUP_ROTATION | \
					XGL_TRANS_GROUP_WINDOW | \
					XGL_TRANS_GROUP_SHEAR_SCALE | \
					XGL_TRANS_GROUP_LENGTH_PRESERV | \
					XGL_TRANS_GROUP_ANGLE_PRESERV | \
					XGL_TRANS_GROUP_AFFINE | \
					XGL_TRANS_GROUP_LIM_PERSPECTIVE)
#define	XGL_TRANS_MEMBER_TRANSLATION	(XGL_TRANS_GROUP_TRANSLATION | \
					XGL_TRANS_GROUP_WINDOW | \
					XGL_TRANS_GROUP_LENGTH_PRESERV | \
					XGL_TRANS_GROUP_ANGLE_PRESERV | \
					XGL_TRANS_GROUP_AFFINE | \
					XGL_TRANS_GROUP_LIM_PERSPECTIVE)
#define	XGL_TRANS_MEMBER_SCALE		(XGL_TRANS_GROUP_SCALE | \
					XGL_TRANS_GROUP_WINDOW | \
					XGL_TRANS_GROUP_SHEAR_SCALE | \
					XGL_TRANS_GROUP_AFFINE | \
					XGL_TRANS_GROUP_LIM_PERSPECTIVE)
#define	XGL_TRANS_MEMBER_ROTATION	(XGL_TRANS_GROUP_ROTATION | \
					XGL_TRANS_GROUP_LENGTH_PRESERV | \
					XGL_TRANS_GROUP_ANGLE_PRESERV | \
					XGL_TRANS_GROUP_AFFINE)
#define	XGL_TRANS_MEMBER_WINDOW		(XGL_TRANS_GROUP_WINDOW | \
					XGL_TRANS_GROUP_AFFINE | \
					XGL_TRANS_GROUP_LIM_PERSPECTIVE)
#define	XGL_TRANS_MEMBER_SHEAR_SCALE	(XGL_TRANS_GROUP_SHEAR_SCALE | \
					XGL_TRANS_GROUP_AFFINE | \
					XGL_TRANS_GROUP_LIM_PERSPECTIVE)
#define	XGL_TRANS_MEMBER_LENGTH_PRESERV	(XGL_TRANS_GROUP_LENGTH_PRESERV | \
					XGL_TRANS_GROUP_ANGLE_PRESERV | \
					XGL_TRANS_GROUP_AFFINE)
#define	XGL_TRANS_MEMBER_ANGLE_PRESERV	(XGL_TRANS_GROUP_ANGLE_PRESERV | \
					XGL_TRANS_GROUP_AFFINE)
#define	XGL_TRANS_MEMBER_AFFINE		XGL_TRANS_GROUP_AFFINE
#define	XGL_TRANS_MEMBER_LIM_PERSPECTIVE  XGL_TRANS_GROUP_LIM_PERSPECTIVE


/* Methods for updating transforms using operators scale, rotate, translate */
typedef enum {
    XGL_TRANS_REPLACE,
    XGL_TRANS_PRECONCAT,
    XGL_TRANS_POSTCONCAT
} Xgl_trans_update;


/* Method used to achieve transparent primitives */
/*NI*/typedef enum {
/*NI*/    XGL_TRANSP_NONE,
/*NI*/    XGL_TRANSP_SCREEN_DOOR,
/*NI*/    XGL_TRANSP_BLENDED
/*NI*/} Xgl_transp_method;


/* Window resizing policy for mapping VDC to DC */
typedef enum {
    XGL_VDC_MAP_OFF,
    XGL_VDC_MAP_ALL,
    XGL_VDC_MAP_ASPECT,
    XGL_VDC_MAP_DEVICE
} Xgl_vdc_map;


/* Orientations for Virtual Device Coordinates */
typedef enum {
    XGL_Y_DOWN_Z_AWAY,
    XGL_Y_UP_Z_TOWARD
} Xgl_vdc_orientation;


/* Raster types */
/*NI*/typedef enum {
/*NI*/    XGL_RAS_MEMORY,
/*NI*/    XGL_RAS_WINDOW
/*NI*/} Xgl_raster_type;


typedef Xgl_usgn32      Xgl_window_type;

/* Window types; upto 0xff */
#define XGL_WIN_MASK		(0xff)
#define XGL_WIN_X		(0x01)	/* Client X window */
#define XGL_WIN_NONE		(0x02)	/* (NI) */
#define XGL_WIN_SRVR		(0x03)	/* (NI) server dga */
#define XGL_WIN_SCREEN_RAS	(0x04)	/* (NI) raw framebuffer, desc is name*/
#define XGL_WIN_CGM		(0x05)	/* (NI) cgm file */
#define XGL_WIN_MEM		(0x06)	/* (NI) memory raster */
#define XGL_WIN_PIXMAP		(0x07)	/* (NI) X pixmap */
#define XGL_WIN_BACKING_STORE	(0x08)  /* (NI) Internal use only */
#define XGL_WIN_OTHER		(0x09)	/* (NI) other: desc is Xgl_other_window */

/* Protocols are in the upper 24 bits */
#define XGL_WIN_PROTO_MASK            (0xffffff00)

/* WIN_X protocols */
#define XGL_WIN_X_PROTO_DEFAULT         (0x000)
#define XGL_WIN_X_PROTO_XLIB            (0x100)
#define XGL_WIN_X_PROTO_PEX             (0x200)		/*NI*/
#define XGL_WIN_X_PROTO_DGA             (0x400)


/*
 * X11 data structure for create raster call with XGL_WIN_X
 */
typedef struct {
    void	*X_display;	/* pointer to X display */
    int		X_screen;	/* X screen number */
    Xgl_usgn32	X_window;	/* X window or drawable from server */
} Xgl_X_window;


/*
 * X11 data structure for create raster call with XGL_WIN_OTHER
 */
typedef struct {
    void	*drawable_func;	/* function to return dga handle */
    void	*handle;	/* handle passed to this function */
} Xgl_other_window;


/*
 * Object descriptor as used with the xgl_object_create call
 */
typedef union {
    struct {
	Xgl_window_type	type; /* window type */
	void		*desc;
    } win_ras;
    char *sfont_name;
    struct {
	Xgl_object raster;
    } accum_buf;
} Xgl_obj_desc;


/* Window locking types */
/*NI*/typedef enum {
/*NI*/    XGL_NO_LOCK,
/*NI*/    XGL_WINDOW_LOCK,
/*NI*/    XGL_BATCH_LOCK
/*NI*/} Xgl_window_lock_type;


/* Z-buffer comparison methods */
typedef enum {
    XGL_Z_COMP_LESS_THAN,
    XGL_Z_COMP_LESS_THAN_OR_EQUAL,
    XGL_Z_COMP_EQUAL,
    XGL_Z_COMP_GREATER_THAN,
    XGL_Z_COMP_GREATER_THAN_OR_EQUAL,
    XGL_Z_COMP_NOT_EQUAL,
    XGL_Z_COMP_NEVER,
    XGL_Z_COMP_ALWAYS
}  Xgl_z_comp_method;


/*
 * CGM types
 */
/*NI*/typedef enum {
/*NI*/  XGL_CGM_V1		/* version 1 compliant */
/*NI*/} Xgl_cgm_type;

/*
 * CGM encoding types
 */
/*NI*/typedef enum {
/*NI*/  XGL_CGM_BINARY = 1,		/* binary encoding */
/*NI*/  XGL_CGM_CHARACTER,		/* character encoding */
/*NI*/  XGL_CGM_CLEAR_TEXT		/* clear text encoding */
/*NI*/} Xgl_cgm_encoding;

/*
 * CGM description for creation of CGM device
 */
/*NI*/typedef struct {
/*NI*/  FILE		*cgm_fp;		/* OPEN file pointer */
/*NI*/  char		*cgm_signature;		/* signature for metafile */
/*NI*/  char		*cgm_description;	/* description for metafile */
/*NI*/} Xgl_cgm_description;

/*
 * CGM VDC Extent
 */
/*NI*/typedef enum {
/*NI*/    XGL_CGM_VDC_EXT_FLOAT,      /* floating point VDC extent (0.0 - 1.0) */
/*NI*/    XGL_CGM_VDC_EXT_SHORT,      /* 16 bit VDC extent (0 -> 16 bits)      */
/*NI*/    XGL_CGM_VDC_EXT_LONG        /* 32 bit VDC extent (0 -> 32 bits)      */
/*NI*/} Xgl_cgm_vdc_extent;

/*
 * CGM scale mode
 */
/*NI*/typedef enum {
/*NI*/   XGL_CGM_ABSTRACT,    /* No mapping to physical dimensions */
/*NI*/   XGL_CGM_METRIC       /* Mapped to physical dimensions (in mm) */
/*NI*/} Xgl_cgm_scale_mode;



/*
 * General data structures
 */

/* Context threshold structure */
typedef struct {
    Xgl_usgn32	vectors;
    Xgl_usgn32	circles;
    Xgl_usgn32	polygons;
} Xgl_threshold;


/* Matrices for reading data from or writing data to transforms */
typedef Xgl_sgn32  Xgl_matrix_i2d [3][2];  /* 2D integer matrix */
typedef float	   Xgl_matrix_f2d [3][2];  /* 2D 32-bit floating-point matrix */
typedef double	   Xgl_matrix_d2d [3][2];  /* 2D 64-bit floating-point matrix */
typedef float	   Xgl_matrix_f3d [4][4];  /* 3D 32-bit floating-point matrix */
typedef double	   Xgl_matrix_d3d [4][4];  /* 3D 64-bit floating-point matrix */

/* Bounds */
typedef	struct {
    float	bmin;
    float	bmax;
} Xgl_bounds_f1d;

typedef	struct {
    double	bmin;
    double	bmax;
} Xgl_bounds_d1d;

typedef	struct {
    Xgl_sgn32	xmin;
    Xgl_sgn32	xmax;
    Xgl_sgn32	ymin;
    Xgl_sgn32	ymax;
} Xgl_bounds_i2d;

typedef	struct {
    float	xmin;
    float	xmax;
    float	ymin;
    float	ymax;
} Xgl_bounds_f2d;

typedef	struct {
    double	xmin;
    double	xmax;
    double	ymin;
    double	ymax;
} Xgl_bounds_d2d;

typedef	struct {
    float	xmin;
    float	xmax;
    float	ymin;
    float	ymax;
    float	zmin;
    float	zmax;
} Xgl_bounds_f3d;

typedef	struct {
    double	xmin;
    double	xmax;
    double	ymin;
    double	ymax;
    double	zmin;
    double	zmax;
} Xgl_bounds_d3d;

typedef enum {
    XGL_BBOX_I2D,
    XGL_BBOX_F2D,
    XGL_BBOX_F3D,
    XGL_BBOX_STATUS,
    XGL_BBOX_D2D,
    XGL_BBOX_D3D
} Xgl_bbox_type;

typedef struct {
    Xgl_bbox_type       bbox_type;
    union {
        Xgl_bounds_i2d  i2d;
        Xgl_bounds_f2d  f2d;
        Xgl_bounds_f3d  f3d;
    } box;
} Xgl_bbox;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_bounds_i2d	i2d;
    } box;
} Xgl_bbox_i2d;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_bounds_f2d	f2d;
    } box;
} Xgl_bbox_f2d;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_bounds_f3d	f3d;
    } box;
} Xgl_bbox_f3d;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_geom_status	status;
    } box;
} Xgl_bbox_status;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_bounds_d2d	d2d;
    } box;
} Xgl_bbox_d2d;

typedef	struct {
    Xgl_bbox_type	bbox_type;
    union {
	Xgl_bounds_d3d	d3d;
    } box;
} Xgl_bbox_d3d;


typedef	struct {
    Xgl_sgn32	xmin;
    Xgl_sgn32	xmax;
    Xgl_sgn32	ymin;
    Xgl_sgn32	ymax;
} Xgl_irect;

typedef struct {
    Xgl_usgn32	num_irects;
    Xgl_irect	*rects;
} Xgl_irect_list;


/* Color structures */
typedef		Xgl_usgn32	Xgl_color_index;

typedef		float		Xgl_color_gray;

typedef		Xgl_usgn32	Xgl_color_z;

typedef struct {
    float	r, g, b;
} Xgl_color_rgb;

/* Color types  */
typedef enum {
    XGL_COLOR_INDEX,
    XGL_COLOR_GRAY,
    XGL_COLOR_RGB,
    XGL_COLOR_Z,
} Xgl_color_type;

typedef union {
    Xgl_color_index	index;
    Xgl_color_gray	gray;
    Xgl_color_rgb	rgb;
    Xgl_color_z		z;
} Xgl_color;

/* Homogeneous color structures */
typedef struct {
    float r, g, b;
    float	w;
} Xgl_color_rgbw;
 
/* Homogeneous color types  */
typedef enum {
    XGL_COLOR_RGBW,
} Xgl_color_homogeneous_type;

typedef union {
    Xgl_color_rgbw rgbw;
} Xgl_color_homogeneous;


/* Structure for setting part of a color table */
typedef struct {
    Xgl_usgn32	start_index;
    Xgl_usgn32	length;
    Xgl_color	*colors;
} Xgl_color_list;

/* Structure for defining ramps in color table */
typedef struct {
    Xgl_usgn32	offset;
    Xgl_usgn32	length;
} Xgl_segment;


/* Packed RGB color */
/*NI*/typedef union {
/*NI*/    Xgl_usgn32		all;	/* all bits packed together */
#ifdef sparc
/*NI*/    struct {
/*NI*/	unsigned	a : 8;	/* hi order byte */
/*NI*/	unsigned	b : 8;
/*NI*/	unsigned	g : 8;
/*NI*/	unsigned	r : 8;	/* low order byte */
/*NI*/    } indiv;
#else
/*NI*/    /* Alternate definition for other CPU architectures */
#endif /* sparc */
/*NI*/} Xgl_packed_rgb;
     

/* Packed color */
/*NI*/typedef union {
/*NI*/    Xgl_color_index	index;
/*NI*/    Xgl_packed_rgb	rgb;
/*NI*/} Xgl_packed_color;



/* 
 * Geometrical data structures
 */

/* Point structures */

/* Floating point */

typedef struct {
    float	x;
    float	y;
} Xgl_pt_f2d;

typedef struct {
    float	x;
    float	y;
    Xgl_color	color;
} Xgl_pt_color_f2d;

typedef struct {
    float	x;
    float	y;
    Xgl_usgn32	flag;
} Xgl_pt_flag_f2d;

typedef struct {
    float	x;
    float	y;
    float	w;
} Xgl_pt_f2h;
    
typedef struct {
    float	x;
    float	y;
    float	z;
} Xgl_pt_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_color	color;
} Xgl_pt_color_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_pt_f3d	normal;
} Xgl_pt_normal_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_color	color;
    Xgl_pt_f3d	normal;
} Xgl_pt_color_normal_f3d;
    
typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_usgn32	flag;
} Xgl_pt_flag_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_color	color;
    Xgl_usgn32	flag;
} Xgl_pt_color_flag_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_pt_f3d	normal;
    Xgl_usgn32	flag;
} Xgl_pt_normal_flag_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    Xgl_color	color;
    Xgl_pt_f3d	normal;
    Xgl_usgn32	flag;
} Xgl_pt_color_normal_flag_f3d;

typedef struct {
    float	x;
    float	y;
    float	z;
    float	w;
} Xgl_pt_f3h;
    
/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_color	color;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_normal_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_normal_data_f3d;
    
/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_flag_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_flag_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_normal_flag_data_f3d;

/*NI*/typedef struct {
/*NI*/    float	x;
/*NI*/    float	y;
/*NI*/    float	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_normal_flag_data_f3d;


/* Double-precision floating-point */
typedef struct {
    double	x;
    double	y;
} Xgl_pt_d2d;

typedef struct {
    double	x;
    double	y;
    Xgl_color	color;
} Xgl_pt_color_d2d;

typedef struct {
    double	x;
    double	y;
    Xgl_usgn32	flag;
} Xgl_pt_flag_d2d;

typedef struct {
    double	x;
    double	y;
    double	w;
} Xgl_pt_d2h;
    
typedef struct {
    double	x;
    double	y;
    double	z;
} Xgl_pt_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_color	color;
} Xgl_pt_color_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_pt_f3d	normal;
} Xgl_pt_normal_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_color	color;
    Xgl_pt_f3d	normal;
} Xgl_pt_color_normal_d3d;
    
typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_usgn32	flag;
} Xgl_pt_flag_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_color	color;
    Xgl_usgn32	flag;
} Xgl_pt_color_flag_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_pt_f3d	normal;
    Xgl_usgn32	flag;
} Xgl_pt_normal_flag_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    Xgl_color	color;
    Xgl_pt_f3d	normal;
    Xgl_usgn32	flag;
} Xgl_pt_color_normal_flag_d3d;

typedef struct {
    double	x;
    double	y;
    double	z;
    double	w;
} Xgl_pt_d3h;
    
/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_color	color;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_normal_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_normal_data_d3d;
    
/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_flag_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_flag_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_normal_flag_data_d3d;

/*NI*/typedef struct {
/*NI*/    double	x;
/*NI*/    double	y;
/*NI*/    double	z;
/*NI*/    Xgl_color	color;
/*NI*/    Xgl_pt_f3d	normal;
/*NI*/    Xgl_usgn32	flag;
/*NI*/    float	data[1];
/*NI*/} Xgl_pt_color_normal_flag_data_d3d;


/* Integer */

typedef struct {
    Xgl_sgn32	x;
    Xgl_sgn32	y;
} Xgl_pt_i2d;

typedef struct {
    Xgl_sgn32	x;
    Xgl_sgn32	y;
    Xgl_color	color;
} Xgl_pt_color_i2d;

typedef struct {
    Xgl_sgn32	x;
    Xgl_sgn32	y;
    Xgl_usgn32	flag;
} Xgl_pt_flag_i2d;

typedef struct {
    Xgl_sgn32	x;
    Xgl_sgn32	y;
    Xgl_sgn32	w;
} Xgl_pt_i2h;

/* Number of spatial dimensions */
#define XGL_D_0		0x0		/* Not used */
#define	XGL_D_1		0x1		/* One: x */
#define XGL_D_2		0x2		/* Two: x, y */
#define XGL_D_3		0x3		/* Three: x, y, z */

#ifdef XGL_INTERNAL
#define	XGL_DIM_MASK	(XGL_D_0 | XGL_D_1 | XGL_D_2 | XGL_D_3)
#endif XGL_INTERNAL

/* Spatial data type */
#define XGL_INT		0x0		/* 32-bit integer */
#define	XGL_FLT		0x4		/* Single-precision floating point */
/* NI */
#define	XGL_DBL		0xc		/* Double-precision floating point */

#ifdef XGL_INTERNAL
#define	XGL_DT_MASK	(XGL_INT | XGL_FLT | XGL_DBL)
#endif XGL_INTERNAL

/* Normal vectors */
#define	XGL_NNOR	0x0		/* Contains no normal */
#define XGL__NOR	0x10		/* Contains a normal */

#ifdef XGL_INTERNAL
#define	XGL_NOR_MASK	(XGL_NNOR | XGL__NOR)
#endif XGL_INTERNAL

/* Color */
#define XGL_NCLR	0x0		/* Contains no color */
#define XGL__CLR	0x20		/* Contains a color */
#define XGL_ICLR	0x0		/* Indexed color (32-bit integer) */
#define XGL_TCLR	0x40		/* True color (three floats) */

#ifdef XGL_INTERNAL
#define	XGL_CLR_MASK	(XGL_NCLR | XGL__CLR | XGL_ICLR | XGL_TCLR)
#endif XGL_INTERNAL

/* Flag */
#define	XGL_NFLG	0x0		/* Contains no flag word */
#define	XGL__FLG	0x80		/* Contains a flag word */

#ifdef XGL_INTERNAL
#define	XGL_FLG_MASK	(XGL_NFLG | XGL__FLG)
#endif XGL_INTERNAL

/* Homogeneous value */
#define	XGL_NHOM	0x0		/* Contains no homogeneous value */
#define	XGL__HOM	0x100		/* Contains a homogeneous value */

#ifdef XGL_INTERNAL
#define	XGL_HOM_MASK	(XGL_NHOM | XGL__HOM)
#endif XGL_INTERNAL

/* pts in Xgl_pt_list is a union of pointers to ... */
#define XGL_DIRECT	0x0		/* an array of structures */
/* NI */
#define XGL_INDIRECT	0x200		/* a pointer to an array of structures*/

#ifdef XGL_INTERNAL
#define XGL_DIR_MASK	(XGL_DIRECT | XGL_INDIRECT)
#endif XGL_INTERNAL

/* Data mapping values */
#define XGL_NDAT	0x0		/* Contains no data-mapping values */
#define XGL__DAT	0x400		/* Contains data-mapping values */

#ifdef XGL_INTERNAL
#define	XGL_DAT_MASK	(XGL_NDAT | XGL__DAT)
#endif XGL_INTERNAL


/* All possible point types */
typedef enum {
    XGL_PT_I2D =			XGL_D_2 | XGL_INT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT, 
    XGL_PT_COLOR_I2D =			XGL_D_2 | XGL_INT | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT, 
    XGL_PT_FLAG_I2D = 			XGL_D_2 | XGL_INT | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_I2H = 			XGL_D_2 | XGL_INT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL__HOM | XGL_DIRECT | XGL_NDAT,

    XGL_PT_F2D = 			XGL_D_2 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_F2D = 			XGL_D_2 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_FLAG_F2D = 			XGL_D_2 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_F2H = 			XGL_D_2 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL__HOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_F3D = 			XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_F3D = 			XGL_D_3 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_NORMAL_F3D = 		XGL_D_3 | XGL_FLT | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_NORMAL_F3D = 		XGL_D_3 | XGL_FLT | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_FLAG_F3D = 			XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_FLAG_F3D = 		XGL_D_3 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_NORMAL_FLAG_F3D = 		XGL_D_3 | XGL_FLT | XGL__NOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_NORMAL_FLAG_F3D = 	XGL_D_3 | XGL_FLT | XGL__NOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_F3H = 			XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL__HOM | XGL_DIRECT | XGL_NDAT,
/*NI*/    XGL_PT_F3D_PTR = 		XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_COLOR_F3D_PTR = 	XGL_D_3 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_NORMAL_F3D_PTR = 	XGL_D_3 | XGL_FLT | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_COLOR_NORMAL_F3D_PTR = XGL_D_3 | XGL_FLT | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
    XGL_PT_DATA_F3D = 			XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_DATA_F3D = 		XGL_D_3 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_NORMAL_DATA_F3D = 		XGL_D_3 | XGL_FLT | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_NORMAL_DATA_F3D = 	XGL_D_3 | XGL_FLT | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_FLAG_DATA_F3D = 		XGL_D_3 | XGL_FLT | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_FLAG_DATA_F3D = 	XGL_D_3 | XGL_FLT | XGL_NNOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_NORMAL_FLAG_DATA_F3D = 	XGL_D_3 | XGL_FLT | XGL__NOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_NORMAL_FLAG_DATA_F3D = XGL_D_3 | XGL_FLT | XGL__NOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,

    XGL_PT_D2D = 			XGL_D_2 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_D2D = 			XGL_D_2 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_FLAG_D2D = 			XGL_D_2 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_D2H = 			XGL_D_2 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL__HOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_D3D = 			XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_D3D = 			XGL_D_3 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_NORMAL_D3D = 		XGL_D_3 | XGL_DBL | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_NORMAL_D3D = 		XGL_D_3 | XGL_DBL | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_FLAG_D3D = 			XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_FLAG_D3D = 		XGL_D_3 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_NORMAL_FLAG_D3D = 		XGL_D_3 | XGL_DBL | XGL__NOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_COLOR_NORMAL_FLAG_D3D = 	XGL_D_3 | XGL_DBL | XGL__NOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL_NDAT,
    XGL_PT_D3H = 			XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL__HOM | XGL_DIRECT | XGL_NDAT,
/*NI*/    XGL_PT_D3D_PTR = 		XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_COLOR_D3D_PTR = 	XGL_D_3 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_NORMAL_D3D_PTR = 	XGL_D_3 | XGL_DBL | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
/*NI*/    XGL_PT_COLOR_NORMAL_D3D_PTR = XGL_D_3 | XGL_DBL | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_INDIRECT | XGL_NDAT,
    XGL_PT_DATA_D3D = 			XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_DATA_D3D = 		XGL_D_3 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_NORMAL_DATA_D3D = 		XGL_D_3 | XGL_DBL | XGL__NOR | XGL_NCLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_NORMAL_DATA_D3D = 	XGL_D_3 | XGL_DBL | XGL__NOR | XGL__CLR | XGL_NFLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_FLAG_DATA_D3D = 		XGL_D_3 | XGL_DBL | XGL_NNOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_FLAG_DATA_D3D = 	XGL_D_3 | XGL_DBL | XGL_NNOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_NORMAL_FLAG_DATA_D3D = 	XGL_D_3 | XGL_DBL | XGL__NOR | XGL_NCLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT,
    XGL_PT_COLOR_NORMAL_FLAG_DATA_D3D = XGL_D_3 | XGL_DBL | XGL__NOR | XGL__CLR | XGL__FLG | XGL_NHOM | XGL_DIRECT | XGL__DAT
} Xgl_pt_type;


/* Union of pointers to points with only position information */
typedef union {
    Xgl_pt_i2d		*i2d;
    Xgl_pt_f2d		*f2d;
    Xgl_pt_d2d		*d2d;
    Xgl_pt_f3d		*f3d;
    Xgl_pt_d3d		*d3d;
} Xgl_pt_position;


/* Union of pointers to points with position and 
 * perhaps color, normal, flag, and data information.
 */
typedef union {
    Xgl_pt_i2d				*i2d; 
    Xgl_pt_color_i2d			*color_i2d; 
    Xgl_pt_flag_i2d			*flag_i2d; 
    Xgl_pt_i2h				*i2h; 

    Xgl_pt_f2d				*f2d; 
    Xgl_pt_color_f2d			*color_f2d; 
    Xgl_pt_flag_f2d			*flag_f2d; 
    Xgl_pt_f2h				*f2h;
    Xgl_pt_f3d				*f3d; 
    Xgl_pt_color_f3d			*color_f3d; 
    Xgl_pt_normal_f3d			*normal_f3d; 
    Xgl_pt_color_normal_f3d		*color_normal_f3d; 
    Xgl_pt_flag_f3d			*flag_f3d; 
    Xgl_pt_color_flag_f3d		*color_flag_f3d; 
    Xgl_pt_normal_flag_f3d		*normal_flag_f3d; 
    Xgl_pt_color_normal_flag_f3d	*color_normal_flag_f3d; 
    Xgl_pt_f3h				*f3h;
/*NI*/    Xgl_pt_f3d				**f3d_ptr; 
/*NI*/    Xgl_pt_color_f3d			**color_f3d_ptr; 
/*NI*/    Xgl_pt_normal_f3d			**normal_f3d_ptr; 
/*NI*/    Xgl_pt_color_normal_f3d		**color_normal_f3d_ptr;
/*NI*/    Xgl_pt_data_f3d			*data_f3d;
/*NI*/    Xgl_pt_color_data_f3d		*color_data_f3d;
/*NI*/    Xgl_pt_normal_data_f3d		*normal_data_f3d;
/*NI*/    Xgl_pt_color_normal_data_f3d	*color_normal_data_f3d;
/*NI*/    Xgl_pt_flag_data_f3d		*flag_data_f3d;
/*NI*/    Xgl_pt_color_flag_data_f3d		*color_flag_data_f3d;
/*NI*/    Xgl_pt_normal_flag_data_f3d		*normal_flag_data_f3d;
/*NI*/    Xgl_pt_color_normal_flag_data_f3d	*color_normal_flag_data_f3d;
    Xgl_pt_d2d				*d2d; 
    Xgl_pt_color_d2d			*color_d2d; 
    Xgl_pt_flag_d2d			*flag_d2d; 
    Xgl_pt_d2h				*d2h;
    Xgl_pt_d3d				*d3d; 
    Xgl_pt_color_d3d			*color_d3d; 
    Xgl_pt_normal_d3d			*normal_d3d; 
    Xgl_pt_color_normal_d3d		*color_normal_d3d; 
    Xgl_pt_flag_d3d			*flag_d3d; 
    Xgl_pt_color_flag_d3d		*color_flag_d3d; 
    Xgl_pt_normal_flag_d3d		*normal_flag_d3d; 
    Xgl_pt_color_normal_flag_d3d	*color_normal_flag_d3d; 
    Xgl_pt_d3h				*d3h;
/*NI*/    Xgl_pt_d3d				**d3d_ptr; 
/*NI*/    Xgl_pt_color_d3d			**color_d3d_ptr; 
/*NI*/    Xgl_pt_normal_d3d			**normal_d3d_ptr; 
/*NI*/    Xgl_pt_color_normal_d3d		**color_normal_d3d_ptr;
/*NI*/    Xgl_pt_data_d3d			*data_d3d;
/*NI*/    Xgl_pt_color_data_d3d		*color_data_d3d;
/*NI*/    Xgl_pt_normal_data_d3d		*normal_data_d3d;
/*NI*/    Xgl_pt_color_normal_data_d3d	*color_normal_data_d3d;
/*NI*/    Xgl_pt_flag_data_d3d		*flag_data_d3d;
/*NI*/    Xgl_pt_color_flag_data_d3d		*color_flag_data_d3d;
/*NI*/    Xgl_pt_normal_flag_data_d3d		*normal_flag_data_d3d;
/*NI*/    Xgl_pt_color_normal_flag_data_d3d	*color_normal_flag_data_d3d;
} Xgl_pt_ptr_union;


/* A single point with only position information */
typedef struct {
    Xgl_pt_type		pt_type;	/* Type of point */
    Xgl_pt_position	pt;		/* Union of pointers to one point */
} Xgl_pt;


/* A list of points with position and perhaps other information */
typedef struct {
    Xgl_pt_type		pt_type;	/* Type of point */
    Xgl_bbox		*bbox;		/* Optional box containing all points */
    Xgl_usgn32		num_pts;	/* Number of points */
/*NI*/    Xgl_usgn32		num_data_values;/* Number of data values 
					 * at each point
					 */
    Xgl_pt_ptr_union	pts;		/* Union of pointers to array 
					 * of points
					 */
} Xgl_pt_list;


/* A list of point lists */
typedef struct {
    Xgl_bbox		*bbox;		/* Optional bounding box; not used by 
					 * Marker Description 
					 */
    Xgl_usgn32		num_pt_lists;
    Xgl_pt_list		*pt_lists;
} Xgl_pt_list_list;


/* Nonuniform B-spline curve (XGL 1.0 and 2.0 definition of Xgl_nurbs_curve) */
typedef struct {
    Xgl_usgn32		order;		/* Order of curve */
    Xgl_usgn32		num_knots;	/* Number of knots */
    float		*knot_vector;	/* Knot vector */
    Xgl_bounds_f1d	range;		/* Range of parameter */
    Xgl_pt_list		ctrl_pts;	/* List of control points */
    Xgl_boolean		trim_curve_vis;	/* If this is a trim curve, is
					 * its outline edge drawn?
					 */
} Xgl_nu_bspline_curve;


/* Nonuniform B-spline curve (definition for XGL 3.0 and subsequent releases) */
typedef struct {
    Xgl_usgn32		order;		/* Order of curve */
    Xgl_usgn32		num_knots;	/* Number of knots */
    float		*knot_vector;	/* Knot vector */
    Xgl_pt_list		ctrl_pts;	/* List of control points */
} Xgl_nurbs_curve;


/* Color Spline for color-mapped NURBS curves */
typedef struct {
    Xgl_usgn32			order;
    Xgl_usgn32			num_knots;
    float			*knot_vector;
    Xgl_color_homogeneous	*colors;
} Xgl_curve_color_spline;


/* Surface data structures */

/* Facet with normal */
typedef struct {
    Xgl_pt_f3d		normal;
} Xgl_normal_facet;

/* Facet with color */
typedef struct {
    Xgl_color		color;
} Xgl_color_facet;

/* Facet with color and normal */
typedef struct {
    Xgl_color		color;
    Xgl_pt_f3d		normal;
} Xgl_color_normal_facet;

typedef union {
    Xgl_color_facet		color_facet;
    Xgl_normal_facet		normal_facet;
    Xgl_color_normal_facet	color_normal_facet;
} Xgl_facet;


/* List of polygonal facets */
typedef struct {
    Xgl_facet_type		facet_type;	/* type of facet */
    Xgl_usgn32			num_facets;	/* number of facets */
    union {
	Xgl_color_facet		*color_facets;
	Xgl_normal_facet	*normal_facets;
	Xgl_color_normal_facet	*color_normal_facets;
    } facets;
} Xgl_facet_list;

/* List of facet lists */
typedef struct {
    Xgl_usgn32		num_facet_lists;	/* number of facet lists */
    Xgl_facet_list	*facet_lists;		/* array of facet lists */
} Xgl_facet_list_list;

/* Facet flags to speed up polygon display */
typedef	Xgl_usgn32	Xgl_facet_flags;

/* mask and flags for facet sides */
#define	XGL_FACET_FLAG_SIDES_MASK		0x003
#define	XGL_FACET_FLAG_SIDES_UNSPECIFIED	0x000
#define	XGL_FACET_FLAG_SIDES_ARE_3		0x001
#define	XGL_FACET_FLAG_SIDES_ARE_4		0x002
/* Unused side info				0x003 */

/* mask and flags for convexity information */
#define	XGL_FACET_FLAG_SHAPE_MASK		0x00c
#define XGL_FACET_FLAG_SHAPE_UNKNOWN            0x000
#define	XGL_FACET_FLAG_SHAPE_NONCONVEX		0x004
#define	XGL_FACET_FLAG_SHAPE_CONVEX		0x008

/* mask and flag to indicate that Facet Normals are consistent */
#define	XGL_FACET_FLAG_FN_CONSISTENT_MASK	0x030
#define	XGL_FACET_FLAG_FN_NOT_CONSISTENT	0x000
#define	XGL_FACET_FLAG_FN_CONSISTENT		0x010
#define XGL_FACET_FLAG_FN_CONSISTENT_CW		0x020
#define XGL_FACET_FLAG_FN_CONSISTENT_CCW	0x030

/* mask and flag for geometry data */
#define XGL_FACET_FLAG_DATA_CONTIG_MASK		0x040
#define XGL_FACET_FLAG_DATA_NOT_CONTIG		0x000
#define XGL_FACET_FLAG_DATA_CONTIG		0x040
 
/*NI*//* flag bits used for triangle stars */
#define XGL_FACET_FLAG_IS_PLANAR		0x080
#define XGL_FACET_FLAG_SHOW_INT_EDGES		0x100

/* OR all facet flag mask */
#define	XGL_FACET_FLAG_ALL_MASKS    (XGL_FACET_FLAG_SIDES_MASK | XGL_FACET_FLAG_SHAPE_MASK | XGL_FACET_FLAG_FN_CONSISTENT_MASK | XGL_FACET_FLAG_DATA_CONTIG_MASK)


/* Triangle List global flag word */
typedef Xgl_usgn32      Xgl_tlist_flags;

/* mutually exclusive tri_list flag bits */
#define XGL_TLIST_FLAG_TRI_RESTART		0x00
#define XGL_TLIST_FLAG_TRI_STRIP		0x01
#define XGL_TLIST_FLAG_TRI_STAR			0x02
#define XGL_TLIST_FLAG_USE_VTX_FLAGS		0x03
#define XGL_TLIST_FLAG_TRI_MASK			0x03

/* other tri_list flag bits */
#define XGL_TLIST_FLAG_EDGES_ON			0x04
#define XGL_TLIST_FLAG_IS_PLANAR		0x08

/* mask and flag to indicate that Facet Normals are consistent */
#define	XGL_TLIST_FLAG_FN_CONSISTENT_MASK	0x30
#define	XGL_TLIST_FLAG_FN_NOT_CONSISTENT	0x00
#define	XGL_TLIST_FLAG_FN_CONSISTENT		0x10
#define XGL_TLIST_FLAG_FN_CONSISTENT_CW		0x20
#define XGL_TLIST_FLAG_FN_CONSISTENT_CCW	0x30

#define XGL_TLIST_FLAG_ALL_MASKS \
    (XGL_TLIST_FLAG_TRI_MASK | XGL_TLIST_FLAG_EDGES_ON | \
     XGL_TLIST_FLAG_IS_PLANAR | XGL_TLIST_FLAG_FN_CONSISTENT_MASK)


/* Polygon structure: for creating a list of polygons */
/*NI*/typedef struct {
/*NI*/        Xgl_bbox         *bbox;
/*NI*/        Xgl_facet_type   facet_type;
/*NI*/        Xgl_facet        *facet;
/*NI*/        Xgl_usgn32       num_pt_lists;
/*NI*/        Xgl_pt_list      *pl;
/*NI*/} Xgl_polygon;


typedef enum {
    XGL_POLYGON_COMPLEX,	/* General, complex polygon */
    XGL_POLYGON_NSI,		/* Not Self Intersecting complex polygon */ 
} Xgl_polygon_type;
    
/* Types of multirectangles */
typedef enum {
    XGL_MULTIRECT_I2D,
    XGL_MULTIRECT_F2D,
    XGL_MULTIRECT_D2D,
    XGL_MULTIRECT_F3D,
    XGL_MULTIRECT_AF3D,
    XGL_MULTIRECT_D3D,
    XGL_MULTIRECT_AD3D
} Xgl_multirect_type;

/* Rectangle structures: flag determines whether edges are drawn and also
 * provides storage for an identification number to label individual rectangles
 * when picking multirectangles
 */
typedef struct {
    Xgl_pt_flag_i2d	corner_min;
    Xgl_pt_i2d		corner_max;
} Xgl_rect_i2d;

typedef struct {
    Xgl_pt_flag_f2d	corner_min;
    Xgl_pt_f2d		corner_max;
} Xgl_rect_f2d;

typedef struct {
    Xgl_pt_flag_d2d	corner_min;
    Xgl_pt_d2d		corner_max;
} Xgl_rect_d2d;

typedef struct {
    Xgl_pt_flag_f3d	corner_min;	/* reference corner of the rectangle */
    Xgl_pt_f2d		corner_max;	/* width & height of the rectangle, in MC */
    Xgl_pt_f3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
} Xgl_rect_f3d;

typedef struct {
    Xgl_pt_flag_f3d	corner_min;	/* 1st corner = ref point in MC */
    Xgl_pt_f2d		corner_max;	/* deltas x&y in VDC, rel. to 1st point */
} Xgl_rect_af3d;			/* Annotation 3D rectangle */

typedef struct {
    Xgl_pt_flag_d3d	corner_min;	/* reference corner of the rectangle */
    Xgl_pt_d2d		corner_max;	/* width & height of the rectangle, in MC */
    Xgl_pt_d3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
} Xgl_rect_d3d;

typedef struct {
    Xgl_pt_flag_d3d	corner_min;	/* 1st corner = ref point in MC */
    Xgl_pt_d2d		corner_max;	/* deltas x&y in VDC, rel. to 1st point */
} Xgl_rect_ad3d;			/* Annotation 3D rectangle */

/* Rectangle list */
typedef struct {
    Xgl_usgn32		num_rects;	/* Number of rectangles */
    Xgl_multirect_type	rect_type;	/* Data type of multirectangle */
    Xgl_bbox		*bbox;		/* Optional box containing all 
					 * rectangles; NULL means no box.
					 */
    union {				/* Union of pointers to rectangles */
	Xgl_rect_i2d	*i2d;
	Xgl_rect_f2d	*f2d;
	Xgl_rect_d2d	*d2d;
	Xgl_rect_f3d	*f3d;
	Xgl_rect_af3d	*af3d;
	Xgl_rect_d3d	*d3d;
	Xgl_rect_ad3d	*ad3d;
    } rects;
} Xgl_rect_list;


/* Types of multiarcs */
typedef enum {
    XGL_MULTIARC_I2D,
    XGL_MULTIARC_F2D,
    XGL_MULTIARC_D2D,
    XGL_MULTIARC_F3D,
    XGL_MULTIARC_AF3D,
    XGL_MULTIARC_D3D,
    XGL_MULTIARC_AD3D
} Xgl_multiarc_type;

/* Arc structures: flag determines whether edges are drawn and also
 * provides storage for an identification number to label individual arcs
 * when picking multiarcs
 */
typedef struct {
    Xgl_pt_flag_i2d	center;		/* Center point */
    Xgl_usgn32 		radius;		/* Radius */
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_i2d;

typedef struct {
    Xgl_pt_flag_f2d	center;		/* Center point */
    float 		radius;		/* Radius */
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_f2d;

typedef struct {
    Xgl_pt_flag_d2d	center;		/* Center point */
    double 		radius;		/* Radius */
    double		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_d2d;

typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point */
    Xgl_pt_f3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    float 		radius;		/* Radius */
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_f3d;

typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point = ref point in MC */
    float 		radius;		/* Radius in VDC*/
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_af3d;				/* Annotation 3D arc */

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point */
    Xgl_pt_d3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    double 		radius;		/* Radius */
    double		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_d3d;

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point = ref point in MC */
    double 		radius;		/* Radius in VDC*/
    double		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_arc_ad3d;				/* Annotation 3D arc */

/* Arc list */
typedef struct {
    Xgl_usgn32		num_arcs;	/* Number of arcs */
    Xgl_multiarc_type	type;		/* Data type of multiarc */
    Xgl_bbox		*bbox;		/* Optional box containing all 
					 * arcs; NULL means no box.
					 */
    union {				/* Union of pointers to arcs */
	Xgl_arc_i2d	*i2d;
	Xgl_arc_f2d	*f2d;
	Xgl_arc_d2d	*d2d;
	Xgl_arc_f3d	*f3d;
	Xgl_arc_af3d	*af3d;
	Xgl_arc_d3d	*d3d;
	Xgl_arc_ad3d	*ad3d;
    } arcs;
} Xgl_arc_list;


/* Types of multicircles */
typedef enum {
    XGL_MULTICIRCLE_I2D,
    XGL_MULTICIRCLE_F2D,
    XGL_MULTICIRCLE_D2D,
    XGL_MULTICIRCLE_F3D,
    XGL_MULTICIRCLE_AF3D,
    XGL_MULTICIRCLE_D3D,
    XGL_MULTICIRCLE_AD3D
} Xgl_multicircle_type;

/* Circle structures: flag determines whether edges are drawn and also
 * provides storage for an identification number to label individual circles
 * when picking multicircles
 */
typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point = ref point in MC */
    float 		radius;		/* Radius in VDC */
} Xgl_circle_af3d;			/* Annotation 3D circle */

typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point */
    Xgl_pt_f3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    float 		radius;		/* Radius */
} Xgl_circle_f3d;

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point = ref point in MC */
    double 		radius;		/* Radius in VDC */
} Xgl_circle_ad3d;			/* Annotation 3D circle */

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point */
    Xgl_pt_d3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    double 		radius;		/* Radius */
} Xgl_circle_d3d;

typedef struct {
    Xgl_pt_flag_i2d	center;		/* Center point */
    Xgl_usgn32 		radius;		/* Radius */
} Xgl_circle_i2d;

typedef struct {
    Xgl_pt_flag_f2d	center;		/* Center point */
    float 		radius;		/* Radius */
} Xgl_circle_f2d;

typedef struct {
    Xgl_pt_flag_d2d	center;		/* Center point */
    double 		radius;		/* Radius */
} Xgl_circle_d2d;

/* Circle list */
typedef struct {
    Xgl_usgn32		 num_circles;	/* Number of circles */
    Xgl_multicircle_type type;		/* Data type of multicircle */
    Xgl_bbox		 *bbox;		/* Optional box containing all 
					 * circles; NULL means no box.
					 */
    union {				/* Union of pointers to circles */
	Xgl_circle_i2d	*i2d;
	Xgl_circle_f2d	*f2d;
	Xgl_circle_d2d	*d2d;
	Xgl_circle_f3d	*f3d;
	Xgl_circle_af3d	*af3d;
	Xgl_circle_d3d	*d3d;
	Xgl_circle_ad3d	*ad3d;
    } circles;
} Xgl_circle_list;


/* Types of multielliptical arcs */
typedef enum {
    XGL_MULTIELLARC_F3D,
    XGL_MULTIELLARC_AF3D,
    XGL_MULTIELLARC_D3D,
    XGL_MULTIELLARC_AD3D
} Xgl_multiell_type;

/* Elliptical arc structures: flag determines whether edges are drawn and also
 * provides storage for an identification number to label individual ells
 * when picking multiells
 */

typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point = ref point in MC */
    float 		major_axis,	/* Major & Minor axis in VDC*/
			minor_axis;
    float		rot_angle;	/* Ellipse rotation angle */
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_ell_af3d;				/* Annotation 3D elliptical arc */

typedef struct {
    Xgl_pt_flag_f3d	center;		/* Center point */
    Xgl_pt_f3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    float 		major_axis,	/* Major & Minor axis */
			minor_axis;
    float		rot_angle;	/* Ellipse rotation angle */
    float		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_ell_f3d;

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point = ref point in MC */
    double 		major_axis,	/* Major & Minor axis in VDC*/
			minor_axis;
    double		rot_angle;	/* Ellipse rotation angle */
    double		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_ell_ad3d;				/* Annotation 3D elliptical arc */

typedef struct {
    Xgl_pt_flag_d3d	center;		/* Center point */
    Xgl_pt_d3d		dir[3];		/* dir. vectors and normal vector */
    Xgl_boolean		dir_normalized;	/* TRUE when dir[] are unit vectors */
    Xgl_boolean		dir_normal;	/* TRUE if dir[2] is a valid vector */
    double 		major_axis,	/* Major & Minor axis */
			minor_axis;
    double		rot_angle;	/* Ellipse rotation angle */
    double		start_angle, 	/* Start and stop angles */
			stop_angle;
} Xgl_ell_d3d;

/* Elliptical arc list */
typedef struct {
    Xgl_usgn32		num_ells;	/* Number of elliptical arcs */
    Xgl_multiell_type	type;		/* Data type of multiell */
    Xgl_bbox		*bbox;		/* Optional box containing all 
					 * elliptical arcs; NULL means no box.
					 */
    union {				/* Union of pointers to ells */
	Xgl_ell_f3d	*f3d;
	Xgl_ell_af3d	*af3d;
	Xgl_ell_d3d	*d3d;
	Xgl_ell_ad3d	*ad3d;
    } ells;
} Xgl_ell_list;


/* A plane defined by point in plane and normal vector of plane */
typedef struct {
    Xgl_pt_d3d	pt;		/* a point on the plane in MC */
    Xgl_pt_d3d	normal;		/* normal vector components */
} Xgl_plane;

/* A list of planes */
typedef struct {
    Xgl_usgn32	num_planes;	/* number of planes */
    Xgl_plane	*planes;	/* pointer to array of planes */
} Xgl_plane_list;


/* Nonuniform B-spline surface */
typedef struct {
    Xgl_usgn32		order_u;	/* Order of surface in u */
    Xgl_usgn32		order_v;	/* Order of surface in v */
    Xgl_usgn32		num_knots_u;	/* Number of knots in u */
    float		*knot_vector_u;	/* Knot vector in u */
    Xgl_usgn32		num_knots_v;	/* Number of knots in v */
    float		*knot_vector_v;	/* Knot vector in v */
    Xgl_pt_list		ctrl_pts;	/* List of control points (index changes
					 * faster in u direction than v).
					 */
} Xgl_nurbs_surf;


/* Trim curve approximation methods */
typedef enum {
   XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,  /* static tessellation */
   XGL_TRIM_CURVE_VIEW_DEPENDENT		     /* dynamic tessellation */
} Xgl_trim_curve_approx;

/* NURBS surface trim curve */
typedef struct {
    Xgl_usgn32		  order;		   /* Order of curve */
    Xgl_usgn32		  num_knots;		   /* Number of knots */
    float		  *knot_vector;		   /* Knot vector */
    Xgl_bounds_f1d	  range;		   /* Range of parameter */
    Xgl_pt_list		  ctrl_pts;		   /* List of control points */
    /*
     * Trim curve structure fields (applicable only to trim curves)
     */
    Xgl_boolean           trim_curve_vis;	   /* Highlight trim curve */
    Xgl_trim_curve_approx trim_curve_approx;       /* Approx type */
    float                 trim_curve_approx_value; /* Approx value */
} Xgl_trim_curve;

/* NURBS surface trim loop */
typedef struct {
    Xgl_usgn32		num_curves;
    Xgl_trim_curve	*curves;
} Xgl_trim_loop;

/* NURBS surface list of trim loops */
typedef struct {
    Xgl_usgn32		num_loops;
    Xgl_trim_loop	*trim_loops;
} Xgl_trim_loop_list;


/* Color spline for color-mapped NURBS surfaces */
typedef struct {
    Xgl_usgn32			order_u;
    Xgl_usgn32			order_v;
    Xgl_usgn32			num_knots_u;
    float			*knot_vector_u;
    Xgl_usgn32			num_knots_v;
    float			*knot_vector_v;
    Xgl_color_homogeneous	*colors;
} Xgl_surf_color_spline;


/* Spline data for NURBS surface data spline */
typedef struct {
    float		w;		/* homogeneous coordinate */
    float		data[1];	/* array of data values */
} Xgl_spline_data;

/* NURBS surface data spline */
typedef struct {
    Xgl_usgn32		order_u;
    Xgl_usgn32		order_v;
    Xgl_usgn32		num_knots_u;
    float		*knot_vector_u;
    Xgl_usgn32		num_knots_v;
    float		*knot_vector_v;
/*NI*/    Xgl_usgn32		num_data_values;
    Xgl_spline_data	*data;
} Xgl_surf_data_spline;

/* NURBS surface list of data splines */
typedef struct {
    Xgl_usgn32			num_data_splines;
    Xgl_surf_data_spline	*data_splines;
} Xgl_surf_data_spline_list;

/* NURBS surface types */
typedef enum {
        XGL_SURF_NURBS,
        XGL_SURF_PLANAR,
        XGL_SURF_CYLINDRICAL,
        XGL_SURF_CONICAL,
        XGL_SURF_SPHERICAL
} Xgl_nurbs_surf_type;

/* NURBS surface geometry description */
typedef union {
    Xgl_plane 		planar;
    struct {
        Xgl_pt_f3d      axial_pt;
        Xgl_pt_f3d      axis_dir;
        float           radius;
        Xgl_boolean     norm_flag;
    } cylindrical;
    struct {
        Xgl_pt_f3d      apex;
        Xgl_pt_f3d      axis_dir;
        float           cone_angle; /* 0 = zero width cone (line)*/
        Xgl_boolean     norm_flag;
    } conical;
    struct {
        Xgl_pt_f3d      center;
        float           radius;
        Xgl_boolean     norm_flag;
    } spherical;
} Xgl_nurbs_surf_geom_desc;

/* NURBS surface simple geometry description */
typedef struct {
        Xgl_nurbs_surf_type		surf_type;
        Xgl_nurbs_surf_geom_desc	geom_desc;
} Xgl_nurbs_surf_simple_geom;

/* NURBS surface style */
typedef	Xgl_usgn32	Xgl_nurbs_surf_param_style;
#define	XGL_SURF_PLAIN			0x00	/* no extra stuff on surface */
#define	XGL_SURF_ISO_CURVES		0x01	/* iso-parametric curves */
#define	XGL_SURF_MC_LEVEL_CURVES	0x02	/* (NI) level curves in MC */
#define	XGL_SURF_WC_LEVEL_CURVES	0x04	/* (NI) level curves in WC */
#define	XGL_SURF_SHOW_TESSELLATION	0x08	/* show tessellation edges of 
						 * polygons
						 */
#define XGL_SURF_INCR_SILHOUETTE_TESS	0x10	/* increases tessellation for
						 * silhouette edges.
						 */
#define	XGL_SURF_DEVICE_DEPENDENT	-1	/* best performance */


/* Isoparametric curve distribution */
typedef enum {
    XGL_ISO_CURVE_BETWEEN_KNOTS,	/* u & v iso-curves spaced between 
					 * knots.
					 */
    XGL_ISO_CURVE_BETWEEN_LIMITS	/* u & v iso-curves spaced between 
					 * limits.
					 */
} Xgl_iso_curve_placement;


/* Level curve planes for NURBS surfaces */
/*NI*/typedef struct {
/*NI*/    Xgl_pt_f3d	point;		/* Reference point */
/*NI*/    Xgl_pt_f3d	normal;		/* Normal vector to the planes */
/*NI*/    float	*plane_offsets;	/* List of offsets that define the planes 
				 * relative to the reference point in the
				 * direction of the normal vector.
				 */
/*NI*/} Xgl_level_planes;


/* Texture operation structures and unions*/
/*NI*/typedef struct {
/*NI*/    Xgl_usgn32		channel_num;
/*NI*/    Xgl_color_rgb	c1;
/*NI*/    Xgl_color_rgb	c2;
/*NI*/} Xgl_texture_blend_rgb;

/*NI*/typedef struct  {
/*NI*/    Xgl_usgn32		channel_num;
/*NI*/    Xgl_color_index	c1;
/*NI*/    Xgl_color_index	c2;
/*NI*/} Xgl_texture_blend_index;

/*NI*/typedef union {
/*NI*/    Xgl_texture_blend_rgb	rgb;
/*NI*/    Xgl_texture_blend_index	index;
/*NI*/} Xgl_texture_blend_op;

/*NI*/typedef struct {
/*NI*/    Xgl_color_rgb	c;
/*NI*/} Xgl_texture_decal_rgb;

/*NI*/typedef struct {
/*NI*/    Xgl_usgn32		decal_channel_num;
/*NI*/    Xgl_usgn32		alpha_channel_num;
/*NI*/    Xgl_color_index	c;
/*NI*/} Xgl_texture_decal_index;

/*NI*/typedef union {
/*NI*/    Xgl_texture_decal_rgb	rgb;
/*NI*/    Xgl_texture_decal_index	index;
/*NI*/} Xgl_texture_decal_op;

/*NI*/typedef struct {
/*NI*/    Xgl_usgn32		channel_num;
/*NI*/} Xgl_texture_replace_index;

/*NI*/typedef union {
/*NI*/    Xgl_texture_replace_index	index;
/*NI*/} Xgl_texture_replace_op;

/*NI*/typedef struct {
/*NI*/    Xgl_usgn32		channel_num;
/*NI*/} Xgl_texture_modulate_index;

/*NI*/typedef union {
/*NI*/    Xgl_texture_modulate_index	index;
/*NI*/} Xgl_texture_modulate_op;

/*NI*/typedef struct {
/*NI*/    Xgl_render_component	comp;
/*NI*/    Xgl_texture_op		texture_op;
/*NI*/    union Xgl_op_info {
/*NI*/	Xgl_texture_blend_op	blend;
/*NI*/	Xgl_texture_decal_op	decal;
/*NI*/	Xgl_texture_replace_op	replace;
/*NI*/	Xgl_texture_modulate_op	modulate;
/*NI*/	struct {
/*NI*/	    Xgl_usgn32		unused[12];
/*NI*/	} unused;
/*NI*/    } op;
/*NI*/} Xgl_render_component_desc;


/* Texture map interpolation information */
/*NI*/typedef struct {
/*NI*/    Xgl_texture_interp_method       filter1;
/*NI*/    Xgl_texture_interp_method       filter2;
/*NI*/} Xgl_texture_interp_info;

/*NI*/typedef struct {
/*NI*/    Xgl_usgn32			num_render_comp_desc; /* number of elements
							 in the following 
							 array that are used
						       */
/*NI*/    Xgl_render_component_desc	render_component_desc[4];
/*NI*/} Xgl_texture_color_comp_info;


/* Texture mipmap description */
/*NI*/typedef struct {
/*NI*/    Xgl_texture			texture_map;
/*NI*/    float			max_u_freq;	/* range 1.0 to 0; use 1.0 */
/*NI*/    float			max_v_freq;	/* as default */
/*NI*/    Xgl_texture_boundary	u_boundary; 	/*clamp, wrap, or*/
/*NI*/    Xgl_texture_boundary        v_boundary; 	/*  transparent  */
/*NI*/    Xgl_usgn8			boundary_values[4];   /* values/colors to use
						       * if (U,V) exceeds
						       * the texture.
						       */
/*NI*/    float                       depth_interp_factor;  /* adjustment */
/*NI*/} Xgl_texture_mipmap_desc;


/* Description for texture map types */
/*NI*/typedef struct {
/*NI*/    Xgl_texture_type		texture_type;	/* type of texture which is used
						 * to access the fields of the
						 * "info" union. 
                                                 */
/*NI*/    Xgl_texture_color_comp_info comp_info;
/*NI*/    Xgl_texture_interp_info     interp_info;     /* filter to use */
/*NI*/    union {
/*NI*/       Xgl_texture_mipmap_desc	mipmap;
/*NI*/       Xgl_usgn32		unused[64];
/*NI*/    } info;
/*NI*/} Xgl_texture_desc;


/*NI*//* Raster font metrics */
/*NI*/typedef struct {
/*NI*/    float		cap_height;	/* Height of capital letters */
/*NI*/    float		x_height;	/* Height of lower-case x */
/*NI*/    float		descent;	/* Descent of descenders */
/*NI*/    Xgl_bounds_f2d	*bbox;		/* Union of all bounding boxes
					 * of individual characters.
					 */
/*NI*/} Xgl_rfont_metrics;


/*NI*//* Raster font character metrics */
/*NI*/typedef struct {
/*NI*/    char		character;	/* Character */
/*NI*/    float		left_bearing;	/* Origin to left edge of b-box */
/*NI*/    float		up;		/* Origin to top of glyph */
/*NI*/    float		down;		/* Origin to bottom of glyph */
/*NI*/    Xgl_pt_f2d		width_vector;	/* Relative position of next char */
/*NI*/    Xgl_bounds_f2d	bbox;		/* Bounding box of character */
/*NI*/} Xgl_rfont_char_metrics;


/* Info returned by pick_get_identifiers */
typedef struct {
    Xgl_usgn32   id1;
    Xgl_usgn32   id2;
    Xgl_usgn32   vertex_flag;
} Xgl_pick_info;

/* How surfaces are treated during picking */
typedef enum {
      XGL_PICK_SURF_AS_SOLID,
      XGL_PICK_SURF_AS_FILL_STYLE
} Xgl_pick_surf_style;

/* Status returned by xgl_contex_display_{parcel,gcache} */

typedef enum {
    XGL_CACHE_NOT_CHECKED,		/* displayed but not check */
    XGL_CACHE_DISPLAY_OK,		/* display OK on this ctx */
    XGL_CACHE_ATTR_STATE_DIFFERENT,	/* something in this cache's
					 * saved attribute state is 
					 * different from the state in ctx
					 */
/*NI*/    XGL_CACHE_PARCEL_DISPLAY_NOT_SUPPORTED, /* Parcel can't be 
					     * displayed on ctx 
					     */
/*NI*/    XGL_CACHE_PARCEL_NOT_CLOSED		/* Parcel state not closed */
} Xgl_cache_display;

/* state of a parcel */
/*NI*/typedef enum {
/*NI*/    XGL_PARCEL_STATE_OPEN,
/*NI*/    XGL_PARCEL_STATE_CLOSED
/*NI*/} Xgl_parcel_state;

/* enumeratation of primitives */
typedef enum {
    XGL_PRIM_NONE, 
    XGL_PRIM_MULTIMARKER,
    XGL_PRIM_MULTIPOLYLINE,
    XGL_PRIM_NURBS_CURVE,
    XGL_PRIM_MULTIRECTANGLE,
    XGL_PRIM_MULTIARC,
    XGL_PRIM_MULTICIRCLE, 
    XGL_PRIM_ELLIPTICAL_ARC,
    XGL_PRIM_MULTI_SIMPLE_POLYGON, 
    XGL_PRIM_POLYGON, 
    XGL_PRIM_TRIANGLE_LIST,
    XGL_PRIM_TRIANGLE_STRIP, 
    XGL_PRIM_QUADRILATERAL_MESH, 
    XGL_PRIM_NURBS_SURFACE,
    XGL_PRIM_STROKE_TEXT, 
    XGL_PRIM_ANNOTATION_TEXT, 
    XGL_PRIM_IMAGE
} Xgl_primitive_type;

/* Stereo setting */
typedef enum {
    XGL_STEREO_NONE,
    XGL_STEREO_LEFT,
    XGL_STEREO_RIGHT
} Xgl_stereo_mode;

/* macros & defines for setting vertex flags */
#define XGL_VERTEX_PICK_BITS    0xffff0000 /* bits used to encode vertex pick info */

#define XGL_DRAW_EDGE		0x1	/* edge from v(n) to v(n-1) */
#define XGL_DRAW_PREV_EDGE	0x2	/* other edge for strips/stars/quads */
#define XGL_DRAW_BOTH_EDGES	0x3

#define XGL_TRIANGLE_STRIP	0x4	/* per-vertex triangle star */
#define XGL_TRIANGLE_STAR	0x8	/* per-vertex triangle strip */
#define XGL_TRIANGLE_RESTART	0x0	/* per-vertex independent triangles */
/* For restartable triangles see XGL_RESTART_TRIANGLE(PT) below */
#define XGL_STAR_AND_BOTH_EDGES	(XGL_TRIANGLE_STAR | XGL_DRAW_BOTH_EDGES)
#define XGL_STRIP_AND_BOTH_EDGES (XGL_TRIANGLE_STRIP | XGL_DRAW_BOTH_EDGES)

#define XGL_FACE_IS_CCW		0x10	/* face orientation */
#define XGL_EDGE_IS_INTERNAL	0x20	/* edge from v(n) to v(n-1) is internal */
#define XGL_PREV_EDGE_IS_INTERNAL 0x40	/* other edge is internal */
 
/* modify the following to set bits that copy convert should keep */
#define XGL_PRESERVED_FLAG_BITS (XGL_STAR_AND_BOTH_EDGES | XGL_VERTEX_PICK_BITS)

/* use the following macros to set and get pick vertex values from vertex flags */

#define XGL_SET_VERTEX_PICK(PICK_VAL) \
    (PICK_VAL << 16)  /* shift PICK_VAL to proper bits for FLAG */

#define XGL_GET_VERTEX_PICK(FLAG) \
    ((FLAG >> 16) & 0xffff) /* get pick value bits from FLAG */

#define XGL_SET_EDGE_FLAG(PT)		\
    (PT)->flag |= XGL_DRAW_EDGE;

#define XGL_SET_PREV_EDGE_FLAG(PT)	\
    (PT)->flag |= XGL_DRAW_PREV_EDGE;

#define XGL_SET_BOTH_EDGE_FLAGS(PT)	\
    (PT)->flag |= XGL_DRAW_BOTH_EDGES;

#define XGL_SET_TRI_STAR_FLAG(PT)	\
    (PT)->flag |= XGL_TRIANGLE_STAR;

#define XGL_SET_TRI_STRIP_FLAG(PT)	\
    (PT)->flag |= XGL_TRIANGLE_STRIP;

#define XGL_CLR_EDGE_FLAG(PT)		\
    (PT)->flag &= ~XGL_DRAW_EDGE;

#define XGL_CLR_PREV_EDGE_FLAG(PT)	\
    (PT)->flag &= ~XGL_DRAW_PREV_EDGE;

#define XGL_CLR_BOTH_EDGE_FLAGS(PT)	\
    (PT)->flag &= ~XGL_DRAW_BOTH_EDGES;

#define XGL_CLR_TRI_STAR_FLAG(PT)	\
    (PT)->flag &= ~XGL_TRIANGLE_STAR;

#define XGL_CLR_TRI_STRIP_FLAG(PT)	\
    (PT)->flag &= ~XGL_TRIANGLE_STRIP;
 
#define XGL_RESTART_TRIANGLE(PT)	\
    (PT)->flag &= ~(XGL_TRIANGLE_STRIP | XGL_TRIANGLE_STAR);


/* Graphics library error categories */
typedef enum {
    XGL_ERROR_SYSTEM,
    XGL_ERROR_CONFIGURATION,
    XGL_ERROR_RESOURCE,
    XGL_ERROR_ARITHMETIC,
    XGL_ERROR_USER
} Xgl_error_category;

/*
 * Error structure containing error attributes
 */
typedef struct {
    Xgl_error_type      type;
    Xgl_error_category  category;
    char*               id;
    char*               msg;
    char*               cur_op;
    char*               cur_obj;
    char*               operand1;
    char*               operand2;
} Xgl_error_info;



/*
 * All API functions
 */
#include "xgl_ops.h"

/*
 * Predefined objects.  These cannot be destroyed!
 */

extern	Xgl_lpat	xgl_lpat_dashed,	  /* (----   ----  ) */
			xgl_lpat_dotted,	  /* (. . . . . . .) */
			xgl_lpat_dashed_dotted,	  /* (---- . ---- .) */
                        xgl_lpat_dash_dot_dotted, /* (-- . . .     ) */
                        xgl_lpat_long_dashed,     /* (-------      ) */
                        xgl_lpat_cgm_dotted,      /* (. . . . . . .) */
                        xgl_lpat_cgm_dashed,      /* (----    ---- ) */
                        xgl_lpat_dash_dot,        /* (---- . ---- .) */
                        xgl_lpat_center,          /* (----- - -----) */
                        xgl_lpat_phantom;         /* (--- -- --- --) */


extern	Xgl_marker	xgl_marker_dot,		/* (.) */
			xgl_marker_plus,	/* (+) */
			xgl_marker_asterisk,	/* (*) */
			xgl_marker_circle,	/* (o) */
			xgl_marker_cross,	/* (x) */
			xgl_marker_square,	/*  */
			xgl_marker_bowtie_ne,	/*  */
			xgl_marker_bowtie_nw;	/*  */

extern Xgl_ras          xgl_fpat_hatch_horiz,         /*  */
                        xgl_fpat_hatch_vert,          /*  */
                        xgl_fpat_hatch_diag_45,       /*  */
                        xgl_fpat_hatch_diag_135,      /*  */
                        xgl_fpat_hatch_grid_r,        /*  */
                        xgl_fpat_hatch_grid_d,        /*  */
                        xgl_fpat_hatch_horiz_dbl,     /*  */
                        xgl_fpat_hatch_vert_dbl,      /*  */
                        xgl_fpat_hatch_diag_45_dbl,   /*  */
                        xgl_fpat_hatch_diag_135_dbl,  /*  */
                        xgl_fpat_hatch_grid_r_dbl,    /*  */
                        xgl_fpat_hatch_grid_d_dbl;    /*  */
			
#ifdef __cplusplus
}
#endif

#endif /* _XGL_XGL_H */

