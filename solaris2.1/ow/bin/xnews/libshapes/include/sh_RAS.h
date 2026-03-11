#ident "@(#)sh_RAS.h	23.33 92/07/06 LIBSHAPES/INCLUDE SMI"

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
 * RASTER.H - Raster information for user level code (needed by shapes.h).
 */

#ifndef	_SH_CLASS_RAS
/*
 * Raster types (legal values for the RAS_TYPE attribute)
 * There are several different types of RASTER objects, differing
 * in where their pixel data comes from.
 *   RAS_MEMORY = the pixel data is in memory.
 *   RAS_SCREEN = the raster is actually part of a frame buffer
 *     (which may or may not be visible on the screen.) It may not
 *      be the whole framebuffer, but just a region.
 *   RAS_CHILD = the pixel data comes from that of the parent raster.
 *   RAS_RECORD = a dummy raster allocation for use when the server is
 *                being used as a recorder for high resolution.
 */
typedef RASTER (*RAS_type)();

#define	RAS_MEMORY	sh_RAS_MEMORY
#define	RAS_SCREEN	sh_RAS_SCREEN
#define	RAS_CHILD	sh_RAS_CHILD
#ifdef NEWSPLATE
#define RAS_RECORD      sh_RAS_RECORD
#endif /* NEWSPLATE */

/*
 * These will go away soon - obsolete
 */
#define	RAS_TYPE_MEMORY	sh_RAS_MEMORY
#define	RAS_TYPE_SCREEN	sh_RAS_SCREEN
#define	RAS_TYPE_CHILD	sh_RAS_CHILD

/*
 * Internal Raster types
 */
#define	RAS_MEM		0	/* memory raster */
#define	RAS_SCR		1	/* screen raster */
#define	RAS_CHLD_MEM	2	/* child memory raster */
#define	RAS_CHLD_SCR	3	/* child screen raster */
#ifdef NEWSPLATE
#define RAS_REC         4
#endif /* NEWSPLATE */

extern	RASTER	sh_RAS_MEMORY();
extern	RASTER	sh_RAS_SCREEN();
extern	RASTER	sh_RAS_CHILD();
extern	SHAPE	sh_Shape_Raster();
extern	SHAPE	sh_Clip_Raster();
#ifdef NEWSPLATE 
extern RASTER sh_RAS_RECORD();
#endif /*NEWSPLATE */

#define	Create_Raster(t,n)	t(t,n,1)
#define	Temp_Raster(t,n)	t(t,n,0)

/*
 * Raster attributes
 */
typedef enum
  {
   RAS_TYPE,		/* type of raster object */
   RAS_ORG,		/* origin of raster in physical device space */
   RAS_DIM,		/* dimensions of raster in pixels */
   RAS_DEPTH,		/* depth of raster */
   RAS_AREA_STYLE,	/* clip path area style */
   RAS_CLIP_AREA,	/* current clip area */
   RAS_ANTI_ALIAS,	/* antialias switch */
   RAS_ANTI_ALIAS_SCALE,/* antialias scale */
   RAS_PLANE_ENABLE,	/* raster plane enable mask */
   RAS_CMAP,		/* color map */
   RAS_LINEBYTES,	/* number of bytes in a scanline */
   RAS_DATA,		/* the first row of the raster image */
   RAS_CURSOR_OVERLAP,	/* flag set by client when cursor overlaps raster */
   RAS_SMOOTH_SCROLL,	/* smooth scroll switch */
   RAS_CACHE_REQUESTED,	/* raster caching request flag */
   RAS_CACHE_CONTROL,	/* raster caching control flag */
   RAS_DOUBLE_BUFFERED,	/* raster is hardware double buffered */
   RAS_BUFFER,		/* hardware buffer where raster lives */
   RAS_SHARED_RETAINED, /* retained raster shared with client */
   RAS_SHARED_RETAINED_SCR_RAS, /* screen raster of shared retained raster */
   RAS_SHARED_PIXMAP, 	/* pixmap raster shared with client */
   RAS_SHARED, 		/* raster shared with client flag */
   RAS_WIN_GRAB,	/* window grabber status */
   RAS_WIN_FD,          /* Sunview compatibility frame buffer file descrptr */
   RAS_VSYNC,		/* wait for vertical sync */
   RAS_MPG,		/* non-zero if this is an mpg raster */
   RAS_PLNGRP,		/* Plane group used by raster */
   RAS_MPG_INFO,	/* MPG info table */
   RAS_VISUAL_INFO,	/* Visual info table passed in from the screen */
   RAS_Z_BUFFER,	/* = 1 when the raster has a z buffer assoc. */
   RAS_HARDWARE_CLIP,	/* = 1 when raster has hardware clip turned on */
   RAS_ALLOC_WIDS,	/* Number of allocated wids set for the raster */
   RAS_ALLOC_FCS,	/* Number of allocated raster fast clear plane sets */
   RAS_BUFFER_INFO,	/* returns the number of hardware dbl buffers */
   RAS_BUFFER_COUNT,	/* Sets the number of buffers to use */
   RAS_BUFFER_DISPLAY,	/* The display buffer */
   RAS_BUFFER_WRITE,	/* The buffer to render into */
   RAS_BUFFER_READ,	/* The buffer to read data from */
   RAS_CT,		/* The colormap translation object */
   RAS_WIDTABLE,	/* Accesses the Widtable which is actually on the
			   screen's visual_info */   
   RAS_SERVER_ONLY,	/* allow/dissallow sharing of SCREEN framebuffer */
   RAS_EXTERN_CURSOR,	/* access SCREEN hw cursor tracking control */
   RAS_EXTERN_DB,	/* special external double buffering mode */
   RAS_SCR_TYPE,	/* raster screen virtual type */
   RAS_SCR_HAS_HDB,	/* raster screen has hardware double buffer support */
   RAS_SCR_DB_RAS_COUNT,/* raster screen double buffered raster count */
   RAS_SCR_VISIBLE_BUFFER, /* currently visible video buffer */
   RAS_DB_SIBLING, 	/* hardware double buffered sibling raster */
   RAS_VISUAL_INDEX,	/* index of visual info used for this raster */
   RAS_STEREO,		/* = 1 when raster has stereo mode enabled */
   RAS_EXTCUR_IMAGE_LOCK,
			/* EXTernal CURsor IMAGE interLOCK mode */
   RAS_EXTCUR_IMAGE_LOCK_FUN,
			/* EXTernal CURsor IMAGE interLOCK FUNction */
   RAS_EXTCUR_IMAGE_LOCK_HANDLE,
			/* EXTernal CURsor IMAGE interLOCK HANDLE */
#ifdef NEWSPLATE
   RAS_RECORD_FILE,     /* recording file attribute - used with RECRASTER*/
   RAS_SCR_WIDTH,       /* raster screen width */
   RAS_SCR_HEIGHT,      /* raster screen height */
   RAS_SCR_DEPTH,       /* raster screen depth */
   RAS_SCR_LINEBYTES,   /* raster screen bytes per line */
#endif /*NEWSPLATE*/
   RAS_DGA_AVAILABLE,	/* type of DGA available, if any */
   RAS_CACHE_SCR_RAS,	/* screen raster on prefered caching screen */
   RAS_CACHED		/* raster cached in offscreen memory */
  } RAS_attr;

#define RAS_ATTRS   ((int) RAS_WIN_FD)


#define	RAS_ANTI_ALIAS_ON	1
#define	RAS_ANTI_ALIAS_OFF	0

#define	RAS_SMOOTH_SCROLL_ON	1
#define	RAS_SMOOTH_SCROLL_OFF	0

#define	RAS_CACHED_ON		1
#define	RAS_CACHED_OFF		0

#define	RAS_CACHE_REQUESTED_ON	1
#define	RAS_CACHE_REQUESTED_OFF	0

#define	RAS_DOUBLE_BUFFERED_ON	1
#define	RAS_DOUBLE_BUFFERED_OFF	0

#define	RAS_EXTCUR_IMAGE_LOCKED		1
#define	RAS_EXTCUR_IMAGE_UNLOCKED	0

#define	RAS_DGA_NONE	0	/* dga not available for this raster */
#define	RAS_DGA_AVAIL	1	/* dga available on this raster */
#define	RAS_DGA_CURS	2	/* dga available, cursor-grabber reqd. */

/*
 * Raster data type formats.
 * Read_Raster, Write_Raster and Create_Glyph use the RAS_data_type
 * to determine depth and alignment of incoming user data.
 */
#define	RAS_DEPTH_1		0
#define	RAS_DEPTH_8		0x01
#define	RAS_DEPTH_32		0x02
#define RAS_DEPTH_FLD_WDTH	0x02
#define RAS_DEPTH_MASK  	0x03
#define	RAS_ALIGN_8		0x10
#define	RAS_ALIGN_16		0x20
#define	RAS_ALIGN_32		0x40
#define	RAS_OPT_SPEED		0x80
#define	RAS_OPT_SPACE		0

typedef	Unsgn8	RAS_data_type;

/*
 * Antialiasing scale 
 */
#define RAS_AA_SCALE	4
#define RAS_AA_SHIFT	2

/*
 * RASTER operators.
 *
 * RASTER Create_Raster(t, r)		create raster
 * RASTER Temp_Raster(t, r)		create temporary raster
 * Read_Raster(ras, data, opt)		read raster into user data area
 * Write_Raster(ras, data, opt)		write raster into user data area
 * Display_Raster(ras, ctx, m)		display raster in context
 * Store_Raster(ras, ctx)		store raster from context
 * Destroy_Raster(ras)			destroy raster object
 * Get_Raster(ras, attr)		get raster attribute
 * Set_Raster(ras, attr, val)		set raster attribute
 *
 * Print_Raster(ras)			print raster object info
 * Attach_Raster(ras, ctx)		attach raster to context
 * Path_Raster(ras,path,ctx,o)		display path on raster
 * Color_Raster(ras,col)		set foreground color
 * Clear_Raster(ras,ctx)		clear raster
 * Dispatch_Raster(ras,a,f)		set up function dispatch
 * Glyph_Raster(ras,ctx,..)		render glyphs on raster (X11/NeWS)
 * Image_Raster(raso, rasi, ctx,...)	raster image transformations (X11/NeWS)
 * Points_Raster(ctx, points, npts,...)	render points on raster (X11/NeWS)
 * Clip_Raster(ras, ctx)		compute raster/context clip
 * Shape_Raster(ras, shape, ctx)	display shape on raster (X11/NeWS)
 * Vectors_Raster(ras, ctx, vects, ...) display vectors on raster (X11)
 * Grab_Raster(ras, flag)		grab or ungrab a raster.
 * Init_Device_Raster(ras, flag)	init the device; flag to uninstall CT
 */

#define	RAS_OP_Destroy	0
#define	RAS_OP_Init	1
#define	RAS_OP_Get	2
#define	RAS_OP_Set	3
#define	RAS_OP_Print	4
#define	RAS_OP_Read	5
#define	RAS_OP_Write	6
#define	RAS_OP_Display	7
#define	RAS_OP_Store	8

#define	RAS_OP_Attach	9
#define	RAS_OP_Path	10
#define	RAS_OP_Color	11
#define	RAS_OP_Clear	12
#define	RAS_OP_Dispatch	13
#define	RAS_OP_Glyph	14
#define	RAS_OP_Image	15
#define	RAS_OP_Points	16
#define	RAS_OP_Clip	17
#define	RAS_OP_Shape	18
#define	RAS_OP_Vectors	19
#define RAS_OP_Copy	20
#define	RAS_OP_Grab	21
#define RAS_OP_InitDev	22
#define	RAS_OPERS	23

/* Flags for the ras_flags field */
#define RAS_PRIVATEDATA 1	/* set iff the ras_data of a raster is in
				   memory allocated by the client */
/*
 * Raster Clip Validation
 * Shape_Raster(ras)
 * Returns the SHAPE describing the raster clip area. If RAS_CLIP_AREA
 * has been set, it already has the clip shape. If not, it
 * is calculated as a rectangle based on RAS_ORG and RAS_DIM.
 *
 * Clip_Raster(ras, ctx)
 * Returns the SHAPE describing the intersection of the raster and
 * context clip areas. If ras_clip_key and ctx_clip_key are the same,
 * neither the raster clip shape or the context clip shape have changed
 * since last calculation. If they don't match, one of them has changed
 * and the raster/context clip shape is recomputed. In both cases,
 * ras_clip_shape represents the raster/context clip SHAPE object.
 * Other flags which may be set are:
 *   ras_shape_clip	0 if clip shape is rectangular, else 1
 *   ras_complex_clip	0 if clip shape is too complex for hardware, else 1
 *			(this is a device-specific determination)
 */
#define Shape_Raster(r) ((r)->ras_clip_area_set ?	\
			(&((r)->RAS_CLIP_AREA)) : sh_Shape_Raster(r))

#define Clip_Raster(r,c) ((r)->ras_clip_key == (c)->ctx_clip_key	\
	? (r)->ras_clip_shape.SHAPE_SIZE == 0				\
		? (SHAPE) 0						\
		: &(r)->ras_clip_shape					\
	: (SHAPE) GetOper_Obj(r,RAS_OP_Clip)(r,c))


#define	Destroy_Raster(r)	Destroy_Obj(r)

#ifndef	SH_MONITOR

#define	Set_Raster(r,a,v) \
    ((void) GetOper_Obj(r,RAS_OP_Set)((RASTER)(r), a, v))

#else	/* SH_MONITOR */

#define	Set_Raster(r,a,v) \
    ((void) GetOper_Obj(r,RAS_OP_Set)((RASTER)sh_Monitor_Set_Raster(r), a, v))

#endif	/* SH_MONITOR */

#define Store_Raster(r,c)	((void) GetOper_Obj(r,RAS_OP_Store)(r,c))
#define Read_Raster(r,d,o)	((RASTER) GetOper_Obj(r,RAS_OP_Read)(r,d,o))
#define Write_Raster(r,d,o)	((RASTER) GetOper_Obj(r,RAS_OP_Write)(r,d,o))
#define Display_Raster(r,c,m) \
	((void) GetOper_Obj(c->CTX_RASTER,RAS_OP_Display)(r,c,m))

#define	Print_Raster(r)		((void) GetOper_Obj(r,RAS_OP_Print)(r))
#define	Attach_Raster(r,c)	((RASTER) GetOper_Obj(r,RAS_OP_Attach)(r,c))
#define Path_Raster(r,p,c,h)	((void) GetOper_Obj(r,RAS_OP_Path)(r,p,c,h))
#define	Color_Raster(r,c)	((void) GetOper_Obj(r,RAS_OP_Color)(r,c))
#define	Image_Raster(rso,rsi,c,d,dt,st,sc,dc,i,t,fr,ri,gi,bi,gri)\
 	((RASTER) GetOper_Obj(rso,RAS_OP_Image)(rso,rsi,c,d,dt,st,sc,dc,i,t,fr\
				,ri,gi,bi,gri))
#define	Points_Raster(c,p,np,xo,yo) \
	((void) GetOper_Obj(c->CTX_RASTER,RAS_OP_Points)(c,p,np,xo,yo))
#define	Clear_Raster(r,c)	((void) GetOper_Obj(r,RAS_OP_Clear)(r,c))
#define	Dispatch_Raster(r,a,f)	((void) GetOper_Obj(r,RAS_OP_Dispatch)(r,a,f))
#define	Glyph_Raster(r,c,gr,n,o,d,opt) \
	((void) GetOper_Obj(r,RAS_OP_Glyph)(r,c,gr,n,o,d,opt))
#define Display_Vectors(c,v,n,t,xo,yo) \
((void) GetOper_Obj(c->CTX_RASTER,RAS_OP_Vectors)(c->CTX_RASTER,c,v,n,t,xo,yo))
#define Copy_Raster(r) 		((RASTER) GetOper_Obj(r,RAS_OP_Copy)(r))
#define Grab_Raster(r,f)	((int) GetOper_Obj(r,RAS_OP_Grab)(r,f))
#define Init_Device_Raster(r,u)	((int) GetOper_Obj(r,RAS_OP_InitDev)(r,u))
				 
/*
 * Only necessary for Sunview style context switching control
 */
#ifdef	SH_USER

#define	Lock_Raster(r)		((void) sh_pw_lock(r))
#define	Unlock_Raster(r)	((void) sh_pw_unlock(r))

#else	/* SH_USER */

#define	Lock_Raster(r)
#define	Unlock_Raster(r)

#endif	/* SH_USER */


/*
 * Internal RASTER object structure
 */
struct class_RAS
  {
#include "sh_RAS.ah"
  };

#define Static_Raster(ras, type, root) {	\
	Class_Obj(ras, CLASS_RAS);		\
	Set_Obj(ras, OBJ_FLAGS, OBJ_NOKILL);	\
        Init_Obj(ras, type, root); }

/*
 * Get_Raster(ras, attr)
 * Fast way to access raster attributes.
 * This macro depends on the "attr" argument being a compile time constant.
 */

#ifndef	SH_MONITOR

#define	Get_Raster(r,a) 	CAT(a,get)((RASTER)(r))
#define	R_Get_Raster(r,a) 	CAT(a,get)((RASTER)(r))

#else	/* SH_MONITOR */

#define	Get_Raster(r,a) 	CAT(a,get)((RASTER)(sh_Monitor_Get_Raster(r)))
#define	R_Get_Raster(r,a) 	CAT(a,get)((RASTER)(sh_Monitor_Get_Raster(r)))

#endif	/* SH_MONITOR */

#define RAS_TYPEget(r)		((r)->RAS_TYPE)
#define	RAS_ORGget(r)		(&((r)->RAS_ORG))
#define	RAS_DIMget(r)		(&((r)->RAS_DIM))
#define	RAS_XORGget(r)		((r)->RAS_ORG.x)
#define	RAS_YORGget(r)		((r)->RAS_ORG.y)
#define	RAS_WIDTHget(r)		((r)->RAS_DIM.x)
#define	RAS_HEIGHTget(r)	((r)->RAS_DIM.y)

#define RAS_DEPTHget(r)		((r)->RAS_DEPTH)
#define RAS_PLANE_ENABLEget(r)	((r)->RAS_PLANE_ENABLE)
#define RAS_TRANSFORMget(r)	((r)->RAS_TRANSFORM)
#define RAS_CMAPget(r)		((r)->RAS_CMAP)
#define RAS_CLIP_AREAget(r)	((SHAPE)(&((r)->RAS_CLIP_AREA)))
#define RAS_AREA_STYLEget(r)	((r)->RAS_AREA_STYLE)
#define RAS_CURSOR_OVERLAPget(r) ((r)->RAS_CURSOR_OVERLAP)
#define RAS_SMOOTH_SCROLLget(r) ((r)->RAS_SMOOTH_SCROLL)
#define RAS_ANTI_ALIASget(r)	((r)->RAS_ANTI_ALIAS)
#define RAS_CACHE_REQUESTEDget(r) ((r)->RAS_CACHE_REQUESTED)
#define RAS_CACHEDget(r) 	((r)->RAS_CACHED)
#define RAS_DOUBLE_BUFFEREDget(r) ((r)->RAS_DOUBLE_BUFFERED)
#define RAS_BUFFERget(r) 	((r)->RAS_BUFFER)
#define RAS_SHARED_RETAINEDget(r) ((r)->RAS_SHARED_RETAINED)
#define RAS_SHARED_PIXMAPget(r) ((r)->RAS_SHARED_PIXMAP)
#define RAS_SHAREDget(r) 	((r)->RAS_SHARED)
#define RAS_DB_SIBLINGget(r) 	((r)->RAS_DB_SIBLING)
#define RAS_DATAget(r)		((r)->RAS_DATA)
#define RAS_LINEBYTESget(r)	((r)->RAS_LINEBYTES)
#define RAS_SCR_TYPEget(r)	((r)->ras_screen->SCR_VIRT_DEV)
#define RAS_ANTI_ALIAS_SCALEget(r)((int) GetOper_Obj(r, RAS_OP_Get)(r,RAS_ANTI_ALIAS_SCALE))

#define	RAS_VSYNCget(r)   ((int) GetOper_Obj(r, RAS_OP_Get)(r,RAS_VSYNC))
#define	RAS_WIN_FDget(r)   ((int) GetOper_Obj(r, RAS_OP_Get)(r,RAS_WIN_FD))
#define RAS_WIN_GRABget(r) ((int) GetOper_Obj(r,RAS_OP_Get)(r,RAS_WIN_GRAB))
#define RAS_SCR_HAS_HDBget(r) ((int) GetOper_Obj(r,RAS_OP_Get)(r,RAS_SCR_HAS_HDB))
#define RAS_SCR_DB_RAS_COUNTget(r) ((int) GetOper_Obj(r,RAS_OP_Get)(r,RAS_SCR_DB_RAS_COUNT))
#define RAS_SCR_VISIBLE_BUFFERget(r) ((int) GetOper_Obj(r,RAS_OP_Get)(r,RAS_SCR_VISIBLE_BUFFER))
#define RAS_DGA_AVAILABLEget(r)((int) \
		GetOper_Obj(r, RAS_OP_Get)(r,RAS_DGA_AVAILABLE))

#define	ras_clip_shapeget(r)	(&((r)->ras_clip_shape))

#define RAS_MPGget(r)    	(((r)->RAS_MPG))
#define RAS_PLNGRPget(r)    	(((r)->RAS_MPG)?(r)->RAS_MPG->plane_group : 0)
#define RAS_MPG_INFOget(r)  	(((r)->RAS_MPG)?(r)->RAS_MPG->mpg_info : 0)
#define RAS_VISUAL_INFOget(r)  ((VISUAL_INFO) \
				GetOper_Obj(r, RAS_OP_Get)(r, RAS_VISUAL_INFO))
#define RAS_Z_BUFFERget(r)  	((int) GetOper_Obj(r, RAS_OP_Get)(r, RAS_Z_BUFFER))
#define RAS_HARDWARE_CLIPget(r) ((int) GetOper_Obj(r, RAS_OP_Get)(r, RAS_HARDWARE_CLIP))
#define RAS_STEREOget(r) ((int) GetOper_Obj(r, RAS_OP_Get)(r, RAS_STEREO))
#define	RAS_SERVER_ONLYget(r) ((int) GetOper_Obj(r, RAS_OP_Get)(r,RAS_SERVER_ONLY))
#define	RAS_ALLOC_FCSget(r) ((int) GetOper_Obj(r, RAS_OP_Get)(r,RAS_ALLOC_FCS))
#define RAS_ALLOC_WIDSget(r) 	(((r)->RAS_MPG)?(r)->RAS_MPG->number_wid : 0)
#define RAS_BUFFER_COUNTget(r) 	(((r)->RAS_MPG)?(r)->RAS_MPG->buffer_count : 0)
#define RAS_BUFFER_INFOget(r)	(GetOper_Obj(r, RAS_OP_Get)(r, RAS_BUFFER_INFO))
#define RAS_BUFFER_DISPLAYget(r) (((r)->RAS_MPG)? \
				  (r)->RAS_MPG->display_buffer : 0)
#define RAS_BUFFER_WRITEget(r)  (((r)->RAS_MPG)?(r)->RAS_MPG->write_buffer : 0)
#define RAS_BUFFER_READget(r)   (((r)->RAS_MPG)?(r)->RAS_MPG->read_buffer : 0)
#define RAS_CTget(r)	  	(((r)->RAS_MPG)?(r)->RAS_MPG->ct : 0)
#define RAS_WIDTABLEget(r)  	(((r)->RAS_MPG)? ((R_Get_Raster(r, RAS_VISUAL_INFO))->vinfo[(((RASTER)r)->RAS_MPG)->visual_index].wtable) : 0)
#define RAS_VISUAL_INDEXget(r) (((r)->RAS_MPG)?(r)->RAS_MPG->visual_index : 0)

#define	_SH_CLASS_RAS
#endif	/* _SH_CLASS_RAS */
