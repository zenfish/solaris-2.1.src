#ident "@(#)init.c	23.39 92/10/09 LIBSHAPES/DD SMI"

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


/****
 *
 *	 @@@   @   @   @@@   @@@@@
 *	  @    @@  @    @      @
 *	  @    @ @ @    @      @
 *	  @    @  @@    @      @
 *	 @@@   @   @   @@@     @
 *
 *	Initialization and Device Dependencies
 *
 *	All device-dependencies begin in this file.
 *	The only references to device-dependent code are
 *	in sh_Scr_Dev. All references to Sun-specific device
 *	open code are also restricted to this module.
 *
 *	The class types represented by sh_class_type entries
 *	correspond to constants defined in sh_scr_dev.h.
 *	There is an implementation of the class for each device
 *	in the system.
 *
 * TABLES:
 *	sh_class_type	Class type table. Contains implementations
 *			of all Shapes classes for each device.
 *
 *	sh_Scr_Dev	Screen device table. Contains name and
 *			open routine for each device.
 * FUNCTIONS:
 *	sh_init_shapes	Shapes initialization routine.
 *			Defines classes and creates internal objects.
 *	sh_Print_Point	Prints POINT descriptor
 *	sh_Print_Color	Prints COLOR descriptor
 *	sh_fb_mmap	Sun framebuffer memory mapping assist.
 *	sh_strindex	String index (used by Sun FB open code).
 *
 ****/
#include "shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "di/fb_render.h"
#include "di/sh_WID.h"
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>
#ifdef SYSV
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif
#include <sys/mman.h>

#ifndef _MAP_NEW
#define _MAP_NEW        0x80000000
#endif	/* _MAP_NEW */

#ifndef	SH_NO_CG3
extern	SCREEN	sh_cg4_open();
#endif	/* SH_NO_CG3 */

#ifndef	SH_NO_CG4
extern	SCREEN	sh_cg4_open();
#endif	/* SH_NO_CG4 */

#ifdef	SH_GP
extern	SCREEN	sh_gp_open();
#endif	/* SH_GP */

#ifdef DEBUG
#define SH_CG9
#endif

#ifdef NEWSPLATE
extern SCREEN sh_rec_open();
#endif /*NEWSPLATE */

extern	SCREEN	sunfb_open();

#ifdef USE_DYNAMIC_LOADING
typedef SCREEN (*PFS)();
#endif /* USE_DYNAMIC_LOADING */

/* 
 * The following definitions can be removed when this file is compiled
 * with an up to date release version of <sun/fbio.h>, but until then
 * they need defined somewhere.
 */

#ifndef FBTYPE_SUN5COLOR
#define FBTYPE_SUN5COLOR	5       /* Sun386i + accelerator */
#endif	/* FBTYPE_SUN5COLOR */

#ifndef FBTYPE_MEMCOLOR
#define FBTYPE_MEMCOLOR		7       /* memory 24-bit */
#endif	/* FBTYPE_MEMCOLOR */

#ifndef FBTYPE_SUN4COLOR
#define FBTYPE_SUN4COLOR	8       /* memory color with overlay */
#endif	/* FBTYPE_SUN4COLOR */

#ifndef FBTYPE_SUNFAST_COLOR
#define FBTYPE_SUNFAST_COLOR	12       /* accelerated 8 bit */
#endif	/* FBTYPE_SUNFAST_COLOR */

#ifndef FBTYPE_SUNROP_COLOR
#define FBTYPE_SUNROP_COLOR	13       /* MEMCOLOR with rop h/w */
#endif	/* FBTYPE_SUNROP_COLOR */

#ifndef FBTYPE_SUNFB_VIDEO
#define FBTYPE_SUNFB_VIDEO	14       /* Simple video mixing */
#endif	/* FBTYPE_SUNFB_VIDEO */


#ifndef FBTYPE_SUNGP3
#define FBTYPE_SUNGP3		17	/* cg12 running GPSI (gp3.mcode) */
#endif

#ifndef FBTYPE_SUNGT
#define FBTYPE_SUNGT		18	/* accelerated 24 and 8 bit */
#endif

#ifndef SH_NO_SMC
# ifndef FBTYPE_MDICOLOR
# define FBTYPE_MDICOLOR	20	/* SPAM accelerated 24 and 8 bit */
# endif /* FBTYPE_MDICOLOR */
#endif /* SH_NO_SMC */


/*
 * sh_Scr_Dev
 * Screen Device open table.
 * Normal Sun FBs can be opened by a generic routine 
 * (sunfb_open). Special FB's such as the CG4
 * or GP require different open and/or close routines. 
 * The table sh_Scr_Dev is used to define a special device 
 * name and open function used to initialize such special devices.
 */
	SCRDEV	sh_Scr_Dev[] = {
#ifndef	SH_NO_CG4
		{"/dev/cgfour",	sh_cg4_open },
#endif	/* SH_NO_CG4 */

#ifdef	SH_GP
		{"/dev/gpone0a_acc", sh_gp_open },
#endif	/* SH_GP */

#ifdef	NEWSPLATE
		{"recorder", sh_rec_open },
#endif	/* NEWSPLATE */

		{(char *) NULL,	sunfb_open },
	};
/*
 * CLASS Operator sets functions
 */
extern	CLASS_OPER	sh_Ops_Scr[];
extern	CLASS_OPER	sh_Ops_Raster[];
extern	CLASS_OPER	sh_Ops_Cmap[];
extern	CLASS_OPER	sh_Ops_Cursor[];
extern	CLASS_OPER	sh_Ops_Transform[];
extern	CLASS_OPER	sh_Ops_Ctx[];
extern	CLASS_OPER	sh_Ops_Path[];
extern	CLASS_OPER	sh_Ops_Pat[];
extern	CLASS_OPER	sh_Ops_Shape[];
extern	CLASS_OPER	sh_Ops_Et[];
extern	CLASS_OPER	sh_Ops_Halftone[];
extern	CLASS_OPER	sh_Ops_Ct[];
extern	CLASS_OPER	sh_Ops_Wid[];
/*
 * defops, destroy_fun
 * Default OPERS vector for all objects, provides a DESTROY
 * function (called by sh_Kill_Obj)
 */
static	OBJID	destroy_fun() { }
static	OBJID	init_fun() { }
static	CLASS_OPER	defops[] = { destroy_fun, init_fun };
/*
 * class_generic - Generic class descriptions
 */
static	struct class class_generic[CLASS_MAX] = {
Define_Class(NONE,NONE,0,0,defops,NONE),
Define_Class(SCREEN,NONE,SCR_OPERS,sizeof(struct class_SCR),sh_Ops_Scr,SCR),
Define_Class(RAS,NONE,RAS_OPERS,sizeof(struct class_RAS),sh_Ops_Raster,RAS),
Define_Class(CMAP,NONE,CMAP_OPERS,sizeof(struct class_CMAP),sh_Ops_Cmap,CMAP),
Define_Class(CURS,NONE,CURS_OPERS,sizeof(struct class_CURSER),sh_Ops_Cursor,CURS),
Define_Class(TRANS,NONE,TRANS_OPERS,sizeof(struct class_TRANS),sh_Ops_Transform,TRANS),
Define_Class(CTX,NONE,CTX_OPERS,sizeof(struct class_CTX),sh_Ops_Ctx,CTX),
Define_Class(PATH,NONE,PATH_OPERS,sizeof(struct class_PATH),sh_Ops_Path,PATH),
Define_Class(RAS_DATA,NONE,0,0,defops,RAS_DATA),
Define_Class(CMAP_DATA,NONE,0,0,defops,CMAP_DATA),
Define_Class(PATH_DATA,NONE,0,0,defops,PATH_DATA),
{ { 0, 0 }, 0, 0, 0, 0 }, /*placeholder*/
Define_Class(PAT,NONE,PAT_OPERS,sizeof(struct class_PAT),sh_Ops_Pat,PAT),
Define_Class(SHAPE,NONE,SHAPE_OPERS,sizeof(struct class_SHAPE),sh_Ops_Shape,SHAPE),
Define_Class(SHAPE_DATA,NONE,0,0,defops,SHAPE_DATA),
Define_Class(ET,NONE,ET_OPERS,sizeof(struct class_ET),sh_Ops_Et,ET),
Define_Class(ET_DATA,NONE,0,0,defops,ET_DATA),
/*	FPATH	*/
/*	PPATH	*/
/*	CT	*/
/*	HALFTN	*/
/*	WID	*/
/*	SRAS	*/
};

	struct class *sh_class_type[SCR_DEV_MAX + 1] = { class_generic };
/*
 * sh_is_initialized
 * This flag is CLEAR if Shapes has not been initialized.
 * Otherwise, it is SET
 */
	Unsgn8	sh_is_initialized;
/*
 * sh_dbg
 * Debugging flag. 0 = no messages, 1 = few messages, 2 = lots of messages
 */
	Unsgn8	sh_dbg;
/*
 * sh_err_no, sh_err_str
 * Global internal error number and string. When an error occurs, the
 * error code and message are saved in these variables.
 */
	Unsgn8	sh_err_no;
	char	*sh_err_str;
/*
 * sh_key
 * Global Shapes key. It is incremented every time
 * the GET_KEY() macro is called.
 */
	OBJ_KEY	sh_key;
/*
 * sh_xxx_tempN
 * Temporary objects which are created once and used repeatedly.
 * Some, like paths and shapes, may grow dynamically. They never
 * shrink and are never garbage collected.
 */
	TRANSFORM sh_trans_temp;	/* temporary transform */
	TRANSFORM sh_identity_trans;	/* float identity transform */
	PATH	sh_path_temp;		/* temporary paths */
	PATH	sh_path_temp1;
	SHAPE	sh_shape_temp;		/* temporary shapes */
	SHAPE	sh_shape_temp1;
	SHAPE	sh_shape_temp2;
	SHAPE	sh_shape_display_temp;
	SHAPE	sh_shape_curs_temp;
	SHAPE	sh_shape_curs_temp1;

/*
 * sh_fb_gc
 * Global path rendering context. Contains all global
 * information used when rendering a path.
 *
 * sh_fb_attrs
 * Global framebuffer rendering attributes.
 */
	FBREND	sh_fb_gc;
	FBATTR	sh_fb_attrs;
/*
 * sh_pxl_masks
 * Multiple pixel masks for 8 bit memory rendering
 */
   	Unsgn32 sh_pxl_masks[16] = {
	0x00000000,
	0x000000FF,
	0x0000FF00,
	0x0000FFFF,
	0x00FF0000,
	0x00FF00FF,
	0x00FFFF00,
	0x00FFFFFF,
	0xFF000000,
	0xFF0000FF,
	0xFF00FF00,
	0xFF00FFFF,
	0xFFFF0000,
	0xFFFF00FF,
	0xFFFFFF00,
	0xFFFFFFFF };
/*
 * sh_scratch_mem1_ras
 * Scratch 1 bit deep memory raster used for intermediate rendering
 */
	RASTER	sh_scratch_mem1_ras;
/*
 * sh_cursor
 * currently active screen cursor
 */
	CURSER	sh_cursor;
	Unsgn8	sh_cursor_is_visible;
	Unsgn8	sh_cursor_lock;
/*
 * sh_curs_ctx context associated with cursor rendering
 */
	CONTEXT	sh_curs_ctx;
/*
 * Immediate mode stuff
 */
	Sgn32	sh_imm_status = 0;
	Sgn32	*sh_imm_tec = NULL;
	Sgn32	*sh_imm_mem = NULL;
	CONTEXT	sh_imm_ctx;
	RASTER	sh_imm_ras;
	POINT	sh_imm_p0, sh_imm_p1;

/*
 * Raster caching stuff
 * (currently supports up to 2 screen objects with raster caches)
 */
	SCREEN	sh_rache_scr0 = NULL;
	SCREEN	sh_rache_scr1 = NULL;

/*
 * Shared retained raster stuff
 */
	Unsgn8	*sh_shared_retained_path = NULL; 
	Unsgn32	sh_shared_retained_port = 0;

/*
 * Server or client land operation flag for loadable libraries
 */
	Unsgn8  sh_user = 0;


#ifdef	SH_MONITOR

/*
 * sh_monitor Shapes memory usage monitor
 */
	Unsgn8	sh_monitor = 0;
	FILE	*sh_monitor_file;

#endif	/* SH_MONITOR */


#ifdef	SH_MONITOR

/****
 *
 * sh_Monitor_Enable(level)
 * Enables memory usage monitoring
 *
 *	Level 0 opens file but doesn't enable object use recording, can
 *		also be used to temporarily idle recording.
 *	Level 1 enables RenderXxxxx call recording
 *	Level 2 also enables Set/Get_Context and Set/Get_Raster recording
 *	Level 3 also enables all other Set/Get_Xxxxx recording
 *
 ****/
sh_Monitor_Enable(level)
int	level;
  {

	if (!sh_monitor)
	  {
	    if ((sh_monitor_file =
		fopen("shapes_monitor.out", "w")) == (FILE *)0)
		  {
		    printf("Can't open Shapes monitor file\n");
		    return(0);
		  }
	  }
	sh_monitor = level;
  }

/****
 *
 * sh_Monitor_Disable()
 * Disables memory usage monitoring
 *
 ****/
sh_Monitor_Disable()
  {
	if (sh_monitor)
	  {
	    fclose(sh_monitor_file);
	    sh_monitor = 0;
	  }
  }

/****
 *
 * sh_Monitor_Get_Raster(ras)
 * Records Get_Raster ras
 *
 ****/
RASTER
sh_Monitor_Get_Raster(ras)
FAST	RASTER	ras;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nGet_Raster r=%X ",ras);
    return(ras);
  }


/****
 *
 * sh_Monitor_Set_Raster(ras)
 * Records Set_Raster ras
 *
 ****/
RASTER
sh_Monitor_Set_Raster(ras)
FAST	RASTER	ras;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nSet_Raster r=%X ",ras);
    return(ras);
  }


/****
 *
 * sh_Monitor_Get_Ct(ct)
 * Records Get_Ct ct
 *
 ****/
CT
sh_Monitor_Get_Ct(ct)
FAST	CT	ct;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nGet_Ct c=%X ",ct);
    return(ct);
  }

/****
 *
 * sh_Monitor_Set_Ct(ct)
 * Records Set_Ct ct
 *
 ****/
CT
sh_Monitor_Set_Ct(ct)
FAST	CT	ct;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nSet_Ct c=%X ",ct);
    return(ct);
  }

/****
 *
 * sh_Monitor_Get_Context(ctx)
 * Records Get_Context ctx
 *
 ****/
CONTEXT
sh_Monitor_Get_Context(ctx)
FAST	CONTEXT	ctx;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nGet_Context c=%X ",ctx);
    return(ctx);
  }

/****
 *
 * sh_Monitor_Set_Context(ctx)
 * Records Set_Context ctx
 *
 ****/
CONTEXT
sh_Monitor_Set_Context(ctx)
FAST	CONTEXT	ctx;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nSet_Context c=%X ",ctx);
    return(ctx);
  }

/****
 *
 * sh_Monitor_Set_Context_I(ctx)
 * Records Set_Context_I ctx
 *
 ****/
CONTEXT
sh_Monitor_Set_Context_I(ctx)
FAST	CONTEXT	ctx;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nSet_Context_I c=%X ",ctx);
    return(ctx);
  }

/****
 *
 * sh_Monitor_Set_Context_F(ctx)
 * Records Set_Context_F ctx
 *
 ****/
CONTEXT
sh_Monitor_Set_Context_F(ctx)
FAST	CONTEXT	ctx;
  {
    if (sh_monitor > 1)	fprintf(sh_monitor_file,"\nSet_Context_F c=%X ",ctx);
    return(ctx);
  }


/****
 *
 * sh_Monitor_Get_Cursor(curs)
 * Records Get_Cursor curs
 *
 ****/
CURSER
sh_Monitor_Get_Cursor(curs)
FAST	CURSER	curs;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nGet_Cursor c=%X ",curs);
    return(curs);
  }

/****
 *
 * sh_Monitor_Set_Cursor(curs)
 * Records Set_Cursor curs
 *
 ****/
CURSER
sh_Monitor_Set_Cursor(curs)
FAST	CURSER	curs;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nSet_Cursor c=%X ",curs);
    return(curs);
  }


/****
 *
 * sh_Monitor_Get_Path(path)
 * Records Get_Path path
 *
 ****/
PATH
sh_Monitor_Get_Path(path)
FAST	PATH	path;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nGet_Path p=%X ",path);
    return(path);
  }

/****
 *
 * sh_Monitor_Set_Path(path)
 * Records Set_Path path
 *
 ****/
PATH
sh_Monitor_Set_Path(path)
FAST	PATH	path;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nSet_Path p=%X ",path);
    return(path);
  }


/****
 *
 * sh_Monitor_Get_Cmap(cmap)
 * Records Get_Cmap cmap
 *
 ****/
CMAP
sh_Monitor_Get_Cmap(cmap)
FAST	CMAP	cmap;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nGet_Cmap c=%X ",cmap);
    return(cmap);
  }

/****
 *
 * sh_Monitor_Set_Cmap(cmap)
 * Records Set_Cmap cmap
 *
 ****/
CMAP
sh_Monitor_Set_Cmap(cmap)
FAST	CMAP	cmap;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nSet_Cmap c=%X ",cmap);
    return(cmap);
  }


/****
 *
 * sh_Monitor_Get_Transform(trans)
 * Records Get_Transform trans
 *
 ****/
TRANSFORM
sh_Monitor_Get_Transform(trans)
FAST	TRANSFORM	trans;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nGet_Transform t=%X ",trans);
    return(trans);
  }

/****
 *
 * sh_Monitor_Set_Transform(trans)
 * Records Set_Transform trans
 *
 ****/
TRANSFORM
sh_Monitor_Set_Transform(trans)
FAST	TRANSFORM	trans;
  {
    if (sh_monitor > 2)	fprintf(sh_monitor_file,"\nSet_Transform t=%X ",trans);
    return(trans);
  }




#endif	/* SH_MONITOR */


/****
 *
 * sh_init_shapes()
 * First time initialization.
 * Create temporary data structures.
 *
 ****/
sh_init_shapes()
{
extern	CLASS_OPER	sh_Ops_Sras[];
extern	CLASS_OPER	sh_Ops_Fpath[];
extern	CLASS_OPER	sh_Ops_Ppath[];

extern  SCREEN  sh_Scr_Virt[];
extern  SCREEN  sh_scr_open_mem1();
#ifndef	SH_NO_DEPTH8
extern  SCREEN  sh_scr_open_mem8();
#endif	/* SH_NO_DEPTH8 */
#ifndef	SH_NO_DEPTH32
extern  SCREEN  sh_scr_open_mem32();
#endif	/* SH_NO_DEPTH32 */

	CLASS	super;
/*
 * Create internal classes
 */
	if (sh_is_initialized) return;
	sh_is_initialized = 1;
	sh_init_class_accounting();
	super.type = 0;
	super.id = CLASS_PATH;
	if (!Create_Class(CLASS_FPATH, super, PATH_OPERS,
		sizeof(struct class_PATH), sh_Ops_Fpath))
	   goto bad; /* OOM OK */
	super.type = 0;
	super.id = CLASS_PATH;
	if (!Create_Class(CLASS_PPATH, super, PATH_OPERS,
		sizeof(struct class_PATH), sh_Ops_Ppath))
	   goto bad; /* OOM OK */
	super.type = 0;
	super.id = 0;
	if (!Create_Class(CLASS_CT, super, CT_OPERS,
		sizeof(struct class_CT), sh_Ops_Ct))
	   goto bad; /* OOM OK */
	if (!Create_Class(CLASS_HALFTN, super, HALFTN_OPERS,
		sizeof(struct class_HALFTN), sh_Ops_Halftone))
	   goto bad; /* OOM OK */
	if (!Create_Class(CLASS_WID, super, WID_OPERS,
		sizeof(struct class_WID), sh_Ops_Wid))
	   goto bad; /* OOM OK */
/*
 * Warning: Variable class types MUST come at the end of the list.
 */
	super.id = CLASS_RAS;
	super.type = CLASS_VARIABLE;
	if (!Create_Class(CLASS_SRAS, super, RAS_OPERS,
		sizeof(struct class_RAS), sh_Ops_Sras)) 
	   goto bad; /* OOM OK */
/*
 * Allocate temporaries
 */
	if (!(sh_Scr_Virt[SCR_DEV_MEM1] =
                        Create_Screen("mem1", sh_scr_open_mem1))
#ifndef	SH_NO_DEPTH8
             || !(sh_Scr_Virt[SCR_DEV_MEM8] =
                        Create_Screen("mem8", sh_scr_open_mem8))
#endif	/* SH_NO_DEPTH8 */
#ifndef	SH_NO_DEPTH32
             || !(sh_Scr_Virt[SCR_DEV_MEM32] =
                        Create_Screen("mem32", sh_scr_open_mem32))
#endif	/* SH_NO_DEPTH32 */
		)
	   goto bad; /* OOM OK */

	if (!(sh_trans_temp = 
			sh_Create_Transform(TRANS_GENERIC, NULL)) ||
	    !(sh_identity_trans =
			sh_Create_Transform(TRANS_GENERIC, NULL)) ||
	    !(sh_path_temp = Temp_Path(0, 0)) ||
	    !(sh_path_temp1 = Temp_Path(0, 0)) ||
	    !(sh_shape_temp = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) ||
	    !(sh_shape_temp1 = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) ||
	    !(sh_shape_temp2 = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) ||
	    !(sh_shape_display_temp = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) ||
	    !(sh_shape_curs_temp = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)) ||
	    !(sh_shape_curs_temp1 = Temp_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE)))
	  {
bad:	   Error_Internal(SH_CTX_TEMP,
		"Create_Context: Cannot create temporaries.");
	   return; /* OOM OK */
	  }
	Static_Et(FB_et);
	Set_Obj(sh_path_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_path_temp1, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_shape_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_shape_temp1, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_shape_temp2, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_shape_display_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_shape_curs_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_shape_curs_temp1, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILLHDR);
	Set_Obj(sh_identity_trans, OBJ_FLAGS, OBJ_NOKILL);
	Set_Obj(FB_et, OBJ_FLAGS, OBJ_NOKILL);
/*
 * The cursor context has to be associated with some raster at creation
 * time and since the rasters don't yet exist that it will finally
 * be associated with, use the only one that does exist.
 */
#ifndef	ADD_OOM_CHECKS
	sh_scratch_mem1_ras = Create_Raster(RAS_MEMORY, NULL);
#else
	if (!(sh_scratch_mem1_ras = Create_Raster(RAS_MEMORY, NULL)))
	  goto bad;
#endif	ADD_OOM_CHECKS
	Set_Raster(sh_scratch_mem1_ras, RAS_DEPTH, 1);
	sh_cursor = NULL;
	sh_cursor_is_visible = 0;
	sh_cursor_lock = 0;
#ifndef	ADD_OOM_CHECKS
	sh_curs_ctx = Create_Context(CTX_GENERIC, sh_scratch_mem1_ras);
#else
	if (!(sh_curs_ctx = Create_Context(CTX_GENERIC, sh_scratch_mem1_ras)))
	  goto bad;
#endif	ADD_OOM_CHECKS
	wg_init();
#ifdef	ADD_OOM_CHECKS
	return(1);
#endif	ADD_OOM_CHECKS
}

#define	DEFAULT_PLANES	0	/* default planes */
#define	OVL_PLANE	1	/* overlay plane */
#define	OVE_PLANE	2	/* overlay enable plane */
#define	CLR_PLANES	3	/* color planes */

/****
 *
 * sh_sunfb_open(name, scr)
 * Initialize frame buffer descriptor, open Sun FB
 *
 * returns:
 *   file descriptor of successfully opened FB
 *   0 = could not open
 *
 ****/
static SCREEN
sunfb_open(name, scr)
/*    --needs--			 */
	char	*name;
FAST	SCREEN	scr;
{
/*    --calls--			 */
extern	SCREEN	sh_init_bw2();	/* initialize BW2 SCREEN object */

#ifndef	SH_NO_DEPTH32

#ifndef	SH_NO_CG8
extern	SCREEN	sh_init_cg8();	/* initialize CG8 SCREEN object */
#endif	/* SH_CG8 */

#ifndef SH_NO_GT
extern  SCREEN  sh_init_gt();
#endif  /* SH_NO_GT */

#ifndef	SH_NO_SMC
extern	SCREEN	sh_init_smc();
#endif	/* SH_NO_SMC */

#endif	/* SH_NO_DEPTH32 */

#ifndef	SH_NO_DEPTH8

#ifndef	SH_NO_CG4
extern	SCREEN	sh_init_cg4();	/* initialize CG4 SCREEN object */
#endif	/* SH_NO_CG4 */
#ifndef	SH_NO_CG2
extern	SCREEN	sh_init_cg2();	/* initialize CG2 SCREEN object */
#endif	/* SH_NO_CG2 */
#ifndef	SH_NO_CG5
extern	SCREEN	sh_init_cg5();	/* initialize CG5 SCREEN object */
#endif	/* SH_NO_CG5 */
#ifndef	SH_NO_CG6
extern	SCREEN	sh_init_cg6();	/* initialize CG6 SCREEN object */
#endif	/* SH_NO_CG6 */
#ifndef	SH_NO_GP
extern	SCREEN	sh_init_gp();	/* initialize GP SCREEN object */
#endif	/* SH_NO_GP */

#ifndef SH_NO_CG12
extern SCREEN sh_init_cg12();
#endif /* sh_NO_CG12*/

#endif	/* SH_NO_DEPTH8 */

/*    --uses--			 */
	int	fd;
	struct	fbgattr	fbd_gattr;
	struct  fbtype  fbd_type;
	Unsgn8	pln_grp, pln_grp_index;
	int     fb_realtype;
	int	emu_types[FB_ATTR_NEMUTYPES];
	int	num_etypes=0;

	pln_grp = DEFAULT_PLANES;
	if ((pln_grp_index = sh_strindex(name, "_ovl")) > 0)
	   pln_grp = OVL_PLANE;
	else if ((pln_grp_index = sh_strindex(name, "_ove")) > 0)
	   pln_grp = OVE_PLANE;
	else if ((pln_grp_index = sh_strindex(name, "_clr")) > 0)
	   pln_grp = CLR_PLANES;
/*
 * isolate just the physical device name,
 */
	if (pln_grp > DEFAULT_PLANES) name[pln_grp_index] = '\0';
	if ((fd = open(name, O_RDWR, 0)) < 0)
	  {
	   Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			"\nsunfb_open: Unable to open device.");
	   Destroy_Obj(scr);
	   return (NULL);
	  }
	if ((pln_grp > DEFAULT_PLANES)
	    && (pln_grp_index)) name[pln_grp_index] = '_';

/*
 * Turn on close-on-exec flag for the framebuffer fd.
 */
	ioctl(fd, FIOCLEX, 0);

/*
 * If ioctl responds to a get attributes request, record 'real' attributes.
 * If frame buffer is not supported, try black & white emulation.
 */
	fbd_gattr.real_type = -1;
	fbd_gattr.fbtype.fb_type = -1;
	if (ioctl(fd, FBIOGATTR, &fbd_gattr) != -1) {
	    fb_realtype = fbd_gattr.real_type;
	    fbd_type = fbd_gattr.fbtype;
	    {
		/* Get the list of emmulated types */
		int i;
		for(i=0; i<FB_ATTR_NEMUTYPES; i++) 
		  if (fbd_gattr.emu_types[i] != -1) 
		    emu_types[num_etypes++] = fbd_gattr.emu_types[i];
	    }
	    
	} else {
	    if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1) {
		Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			    "\nsunfb_open: Problem determining FBIOGTYPE.");
	bad:	close(fd);
		Destroy_Obj(scr);
		return (NULL);
	    }
	}

/*
 * Initialize SCREEN object
 */
	scr->SCR_DEV_FD = fd;
	scr->SCR_HEIGHT = fbd_type.fb_height;
	scr->SCR_WIDTH = fbd_type.fb_width;
	scr->SCR_DEPTH = fbd_type.fb_depth;
	switch (scr->SCR_DEPTH)
	  {
	   case 1: 
	   scr->scr_depth_index = RAS_DEPTH_1;
	   scr->SCR_MAX_PLANE_MASK = 1;
	   break;

	   case 8:
	   scr->scr_depth_index = RAS_DEPTH_8;
	   scr->SCR_MAX_PLANE_MASK = 255;
	   break;

	   case 32:
	   scr->scr_depth_index = RAS_DEPTH_32;
	   scr->SCR_MAX_PLANE_MASK = 16777215;
	   break;
	  }
	scr->SCR_CMAP_SIZE = fbd_type.fb_cmsize;

/*
 * Initialize remaining fields according to framebuffer type
 */
 tryagain:
       switch (fbd_type.fb_type)
          {
	   case FBTYPE_SUN2BW:			/* BW2 */
 	    {
 		SCREEN ret;
 		ret = (sh_init_bw2(scr, 0));
 		if (fb_realtype == FBTYPE_SUNROP_COLOR ||
 		    fb_realtype == FBTYPE_MEMCOLOR)
#ifndef	ADD_OOM_CHECKS
 		    sh_init_enable(scr, 0);
#else
 		    if (!(sh_init_enable(scr, 0))) return(NULL);
#endif	ADD_OOM_CHECKS
 		return ret; /* OOM OK - returns ret */
 	    }

#ifndef	SH_NO_DEPTH8
#ifndef	SH_NO_CG2
	   case FBTYPE_SUNFB_VIDEO:		/* Sun Video */
	   (void) ioctl(fd, FBIOGTYPE, &fbd_type);
	   goto tryagain;
	   break;

	   case FBTYPE_SUN2COLOR:		/* CG2 */
	   return (sh_init_cg2(scr, 0));	/* OOM OK */
#endif	/* SH_NO_CG2 */
#ifndef	SH_NO_CG3
	   case FBTYPE_SUN3COLOR:		/* CG3 */
#ifndef SH_NO_SMC
	    if (fb_realtype == FBTYPE_MDICOLOR) {
		scr = sh_init_smc(scr);
		return(scr);
	    }
#endif /*SH_NO_SMC*/
#ifdef USE_DYNAMIC_LOADING
/*
 * Lookup the fb_type to determine the name of the dynamic
 * library to dlopen, and invoke the init routine for that
 * device. If the device isn't dynamically loaded for some reason,
 * Give an appropriate error message 
*/

	  if (fb_realtype != fbd_type.fb_type) {

	     PFS init_scr;
	     extern int osi_opendyndev();
	     if (osi_opendyndev(fb_realtype, &init_scr)) {
	       return (init_scr(scr, 0));
	     }
	   }
#endif /* USE_DYNAMIC_LOADING */
	   if (fbd_gattr.sattr.emu_type == FBTYPE_SUN4COLOR)
	     {
	       if (scr = sh_init_cg4(scr, 2))	/* Emulates CG4 */
		  scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	       return(scr);	/* OOM OK - returns scr */
	     }
	   else	return (sh_init_cg4(scr, 0));	/* really a CG3 *//* OOM OK */
#endif	/* SH_NO_CG3 */
#ifndef	SH_NO_CG4
#endif	/* SH_NO_CG3 */
#ifndef	SH_NO_CG4
	   case FBTYPE_SUN4COLOR:		/* CG4 */
	    switch (pln_grp)
	     {
	      case DEFAULT_PLANES:
	      if ((scr = sh_init_cg4(scr, 2))  /* OOM OK - Returns scr */
		  && (fbd_gattr.real_type == FBTYPE_SUN3COLOR)) 
		      scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	      break;

	      case OVL_PLANE:
	      scr->SCR_DEPTH = 1;
	      scr->scr_depth_index = RAS_DEPTH_1;
	      scr->SCR_MAX_PLANE_MASK = 1;
	      if (scr = sh_init_bw2(scr, 0)) /* OOM OK - Returns scr */
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;
	
	      case OVE_PLANE:
	      scr->SCR_DEPTH = 1;
	      scr->scr_depth_index = RAS_DEPTH_1;
	      scr->SCR_MAX_PLANE_MASK = 1;
	      if (scr = sh_init_bw2(scr, 1)) /* OOM OK - Returns scr */
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;

	      case CLR_PLANES:
	      if (scr = sh_init_cg4(scr, 2)) /* OOM OK - Returns scr */
		  scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	     }
	   return(scr);
#endif	/* SH_NO_CG4 */
#ifndef	SH_NO_CG5
	   case FBTYPE_SUN5COLOR:		/* CG5 */
	   return sh_init_cg5( scr, 0 ) ;	/* OOM OK */
#endif	/* SH_NO_CG5 */
#ifndef	SH_NO_CG6
	   case FBTYPE_SUNFAST_COLOR:		/* CG6 */
	   return (sh_init_cg6(scr, 0));	/* OOM OK */
#endif	/* SH_NO_CG6 */

	    case FBTYPE_SUN2GP:
		/*
		 * the gp device can be attached to a vme: cg{2,3,5,9} or
		 * sbus: cg12
		 */
#ifndef  SH_NO_GP
		if (scr->SCR_DEPTH == 8)	/* its a cg[235] */
		    return (sh_init_gp(scr));	/* OOM OK */
#endif	/* SH_NO_GP */
		/* else */
		switch (fbd_gattr.emu_types[0])
		{
#ifndef SH_NO_CG8
#ifdef SH_CG9
		    case FBTYPE_SUNROP_COLOR:	/* cg9 */
			/*
			 * close the gp and re-open as cg9 so that we can
			 * share cg8 code.  to have gotten here, we know that
			 * the device exists and all of scr has been filled
			 * properly.  just need to reopen for mmap purposes.
			 */
			close(fd);
			if ((fd = open("/dev/cgnine0", O_RDWR, 0)) < 0)
			{
			    char                error_msg[256];

			    sprintf(error_msg, "\nsh_sunfb_open: %s mapped to a cgnine but could not open /dev/cgnine0", name);
			    Fatal_Internal(SH_RAS_FB_OPEN_TYPE, error_msg);
			    goto bad;
			}
			ioctl(fd, FIOCLEX, 0);
			return (sh_init_cg8(scr, 2));	/* OOM OK */
#endif /* SH_CG9 */
#endif	/* SH_NO_CG8 */

#ifndef SH_NO_CG12
		    case FBTYPE_SUNGP3:			/* cg12 */
			return (sh_init_cg12(scr));	/* OOM OK */
#endif	/* SH_NO_CG12 */

		    default:
			Fatal_Internal(SH_RAS_FB_OPEN_TYPE,
			    "\nsh_sunfb_open: Unrecognized frame buffer type.");
			goto bad;
		}

#endif	/* SH_NO_DEPTH8 */

#ifndef	SH_NO_DEPTH32

#ifndef	SH_NO_CG8
	   case FBTYPE_MEMCOLOR:		/* CG8 */
#ifdef SH_CG9
	   case FBTYPE_SUNROP_COLOR:		/* CG9 */
#endif /* SH_CG9 */
	   return (sh_init_cg8(scr,2)); /* <SBE> *//* OOM OK */
#endif  /* SH_NO_CG8 */

#ifndef SH_NO_GT
	   case FBTYPE_SUNGT:			/* GT */
           return (sh_init_gt(scr));		/* OOM OK */
#endif /* SH_NO_GT */

#endif	/* SH_NO_DEPTH32 */

	   default:
#ifdef USE_DYNAMIC_LOADING
/*
 * Lookup the fb_type to determine the name of the dynamic
 * library to dlopen, and invoke the init routine for that
 * device. If the device isn't dynamically loaded for some reason,
 * Give an appropriate error message 
*/

		{

		 PFS init_scr;
		 extern int osi_opendyndev();
		 if (osi_opendyndev(fbd_type.fb_type, &init_scr)) {
		   return (init_scr(scr, 0));
		 }
		}
#endif /* USE_DYNAMIC_LOADING */
	    if (num_etypes) {
		/* Give it another try with an emulated type */
		fbd_gattr.sattr.flags |= FB_ATTR_AUTOINIT;
		fbd_gattr.sattr.emu_type = emu_types[--num_etypes];
		(void) ioctl(fd, FBIOSATTR, &fbd_gattr.sattr);
		if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1) {
		    Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			    "\nsunfb_open: Problem determining FBIOGTYPE.");
		    goto bad;
		}
		fbd_type = fbd_gattr.fbtype; 
		goto tryagain;
	    }
	   Fatal_Internal(SH_RAS_FB_OPEN_TYPE,
			"\nsh_sunfb_open: Unrecognized frame buffer type.");
	   goto bad;
	  }
}

#ifdef USE_DYNAMIC_LOADING

typedef struct _OutputDev {
  int fb_type;
  char libname[32];
  char init_func[32];
} OutputDevRec;

/*
#include <npsiSun/dlutil.h>
*/
#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>
#include <dlfcn.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>

#define DEVICETABLE_NAME "framebuffers"
#define LINE_LENGTH 256
#define MAXDEV	20
static char    *tbldir = "/usr/openwin/lib/server/";
static char    *libdir = "/usr/openwin/lib/server/";
static char    *serverdir = "/lib/server/";
extern char *openwinhome;
OutputDevRec outputDevices[MAXDEV];
int nOutputDevices = 0;


/*
 * _osi_opentbl() - search for tbl file and pass back open file descriptor
 *		files will be searched for in the following order:
 *			/usr/openwin/lib/server
 *			$OPENWINHOME/lib/server
 */
FILE *
_osi_opentbl(tblfile)
  char *tblfile;
{
  char tbl[256];        /* PFA */
  struct stat  statbuf;
 
    sprintf (tbl, "%s%s", tbldir, tblfile);
    if (stat(tbl, &statbuf) < 0) {
	sprintf (tbl, "%s%s%s", openwinhome, serverdir, tblfile);
        if (stat(tbl, &statbuf) < 0)
            return (NULL);
    }
    return (fopen (tbl, "r"));
}

/*
 * osi_opendyndev should be moved to libnpsiSun/libSunOSI
 * This function searches for an entry for this fbtype
 * in a database, which contains the name of the shared library
 * that needs to be dynamically loaded for this device, as well
 * as the name of the init_func. The init_func symbol is bound
 * to init_scr.
 * returns 1 for success, 0 for failure.
*/
int
osi_opendyndev(fbtype, init_scr)
  int fbtype; /* This should be keyed off from sun/fbio.h */
  PFS *init_scr;
{
#ifdef SYSV
# define LOAD_MODE RTLD_NOW
#else /* !SYSV */
# define LOAD_MODE RTLD_LAZY
#endif /* SYSV */
   void *handle, *_osi_dlopen();
   OutputDevRec *pDev;
   int i;
   static int firsttime = 1;
   char sym[32];
   /*
    * Get the device file, and read it into memory
   */
   if (firsttime) { /* read file */
     FILE *fp;
     char line[LINE_LENGTH];
     firsttime = 0;
     if ((fp = _osi_opentbl(DEVICETABLE_NAME)) == NULL) {
       osi_server_message(MESSAGE_ERROR, "osi_opendyndev: %s: %s", 
			  DEVICETABLE_NAME, "open error");
       return 0;
     }
     while((fgets(line, LINE_LENGTH, fp) != NULL)) {
	 if (*line == '#' || *line == '\n') continue;
	 if (nOutputDevices >= MAXDEV) {
	     osi_server_message(MESSAGE_WARNING, 
	     "Limit for number of lines in file %s is %d\n",
	     DEVICETABLE_NAME, MAXDEV);
	     break;
	 }
	 if (sscanf(line, "%d %s %s",
		    &outputDevices[nOutputDevices].fb_type,
		    outputDevices[nOutputDevices].libname,
		    outputDevices[nOutputDevices].init_func) < 3) {
	     osi_server_message(MESSAGE_WARNING, 
	     "Problem reading %d entry from %s", nOutputDevices, DEVICETABLE_NAME);
	     continue;
	 }
	 nOutputDevices++;
     }
     fclose(fp);
   }
   /* 
    * Get this device's entry in the table. (If file hasn't been read, read
    * file & create table the first time around.
   */

   for (i = 0, pDev = outputDevices; i < nOutputDevices; i++, pDev++) {
       if (pDev->fb_type == fbtype)
	 break;
   }
   if (i == nOutputDevices) { /* not found */
#ifdef DEBUG
       osi_server_message(MESSAGE_WARNING, "osi_opendyndev: %s: %s", 
			  DEVICETABLE_NAME, "entry not found");
#endif /* DEBUG */
	return 0;
   }
   if ((handle = _osi_dlopen(pDev->libname, LOAD_MODE)) == NULL)
       return 0;
#ifdef SYSV
   sprintf(sym, "%s", pDev->init_func);
#else /* !SYSV */
   sprintf(sym, "%s%s", "_", pDev->init_func);
#endif /* SYSV */
   if ((*init_scr = (PFS)dlsym(handle, sym)) == NULL) {
       dlclose(handle);
       return 0;
   }
   return 1;
}

/*
 * _osi_dlopen() - search for shared library and pass back dlopen handle
 *		libraries will be searched for in the following order:
 *			/usr/openwin/lib/server
 *			$OPENWINHOME/lib/server
 */
void *
_osi_dlopen(libname, mode)
  char *libname;
  int  mode;
{
  void *handle;
  struct stat  statbuf;
  char lib[256];        /* PFA */

    sprintf (lib, "%s%s", libdir, libname);
    if (stat(lib, &statbuf) < 0) {
	sprintf (lib, "%s%s%s", openwinhome, serverdir, libname);
        if (stat(lib, &statbuf) < 0)
            return (NULL);
    }
    handle = dlopen (lib, mode);
    if (!handle)
	osi_server_message(MESSAGE_ERROR, "osi_dlopen: %s: %s", lib, dlerror());
    return handle;
}
#endif /* USE_DYNAMIC_LOADING */

/****
 *
 * sh_fb_mmap(length, fd, offset)
 * Memory maps the frame buffer into this processes address space.
 *
 ****/
char *
sh_fb_mmap(length, fd, offset)
/*    --needs--			 */
	int	fd;
	Unsgn32	length, offset;
{
/*    --calls--			 */
extern	char	*mmap();

	char *mmap_addr;
/*
 * For 4.0, calling mmap directly should always work
 */
	if ((mmap_addr = mmap((char *) 0, length, PROT_READ | PROT_WRITE,
		MAP_SHARED | _MAP_NEW, fd, offset)) == (char *) -1)
	  {
/*
 * For 3.X release, must valloc first
 */
	   if ((mmap_addr = (char *) valloc(length)) == NULL)
	     {
	      Fatal_Internal(SH_RAS_INIT_MMAP,
			"\nmmap_fb: Frame buffer valloc failed.");
	      return(NULL);	/* OOM OK */
	     }
/*
 * mmap returns non-zero for error.
 * Should not test for < 0 as error condition.
 */
	   if (mmap(mmap_addr, length,
		PROT_READ | PROT_WRITE, MAP_SHARED, fd, offset))
	          {
		     mmap_addr = NULL;
	      	     Fatal_Internal(SH_RAS_INIT_MMAP,
			"\nmmap_fb: Frame buffer mmap failed.");
		  } /* OOM OK - mmap_addr returned */
	  }
	return (mmap_addr);
}

/****
 *
 * strindex(s, t)
 * Returns index of where character string t begins in character string s
 *
 ****/
sh_strindex(s,t)
/*    --needs--			 */
	char	*s, *t;
{
	int i, j, k;

	for (i = 0; s[i] != '\0'; i++)
	  {
	   for (j=i, k=0; t[k] != '\0' && s[j] == t[k]; j++, k++);
	   if (t[k] == '\0') return(i);
	  }
	return(NULL);
}

/****
 *
 * sh_Print_Point(p)
 * Prints a point (for debugging purposes)
 *
 ****/
sh_Print_Point(p)
/*    --needs--			 */
FAST	POINT	*p;
{
	if (p == NULL) error("NULL POINT\n", 0, 0);
	switch (Point_Type(p))
       {
	case PT_BIN2D:
	printf("B2D %f, %f\n", floatfr(p->b.x), floatfr(p->b.y));
	break;

	case PT_FLT2D:
	printf("F2D %f, %f\n", p->f.x, p->f.y);
	break;
       }
}

/****
 *
 * sh_Print_Color(c)
 * Prints a color (for debugging purposes)
 *
 ****/
sh_Print_Color(c)
/*    --needs--			 */
FAST	COLOR	*c;
{
	if (c == NULL) error("NULL COLOR\n", 0, 0);
	switch (c->c_rgb.t)
       {
	case COL_INDEX:
	printf("INDEX %d\n", c->c_index.i);
	break;

	case COL_RGB:
	printf("RGB (%d, %d, %d) = (%f, %f, %f)\n",
		c->c_rgb.r, c->c_rgb.g, c->c_rgb.b,
		(float)c->c_rgb.r / 255.,
		(float)c->c_rgb.g / 255.,
		(float)c->c_rgb.b / 255.);
	break;

	case COL_HSV:
	printf("HSV (%d, %d, %d) = (%f, %f, %f)\n",
		c->c_hsv.h, c->c_hsv.s, c->c_hsv.v,
		(float)c->c_hsv.h / 255.,
		(float)c->c_hsv.s / 255.,
		(float) c->c_hsv.v / 255.);
	break;

	default:
	printf("Illegal color 0X%X\n", c->c_index);
       }
}

