#ifndef lint 
static char sccsid[] = "@(#)init.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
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
#include "di/sh_SHAPE.h"
#include "di/sh_SCR.h"
#include "di/sh_ET.h"
#include "di/fb_render.h"
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>
#include <sun/fbio.h>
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

extern	SCREEN	sunfb_open();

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
extern	CLASS_OPER	sh_Ops_Light[];
extern	CLASS_OPER	sh_Ops_Et[];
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
Define_Class(LIGHT,NONE,LIGHT_OPERS,sizeof(struct class_LIGHT),sh_Ops_Light,LIGHT),
Define_Class(PAT,NONE,PAT_OPERS,sizeof(struct class_PAT),sh_Ops_Pat,PAT),
Define_Class(SHAPE,NONE,SHAPE_OPERS,sizeof(struct class_SHAPE),sh_Ops_Shape,SHAPE),
/*	SRAS	*/
/*	FPATH	*/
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
 * sh_empty_shape
 * Represents an empty SHAPE object (no area). It is allocated once and
 * returned by Empty_Shape() whenever an empty SHAPE is required.
 * It never grows and is never freed.
 */
	SHAPE	sh_empty_shape;
/*
 * sh_xxx_tempN
 * Temporary objects which are created once and used repeatedly.
 * Some, like paths and shapes, may grow dynamically. They never
 * shrink and are never garbage collected.
 */
	TRANSFORM sh_trans_temp;	/* temporary transform */
	TRANSFORM sh_identity_trans_flt;/* floating identity transform */
	TRANSFORM sh_identity_trans_bin;/* fract identity transform */
	PATH	sh_path_temp;		/* temporary path */
	SHAPE	sh_shape_temp;		/* temporary shapes */
	SHAPE	sh_shape_temp1;
	SHAPE	sh_shape_temp2;
	SHAPE	sh_shape_temp3;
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
/*
 * sh_curs_ctx context associated with cursor rendering
 */
	CONTEXT	sh_curs_ctx;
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
	   goto bad; 
	super.id = CLASS_RAS;
	super.type = CLASS_VARIABLE;
	if (!Create_Class(CLASS_SRAS, super, RAS_OPERS,
		sizeof(struct class_RAS), sh_Ops_Sras)) 
	   goto bad; 
	super.type = 0;
	super.id = 0;
	if (!Create_Class(CLASS_ET, super, ET_OPERS,
		sizeof(struct class_ET), sh_Ops_Et))
	   goto bad; 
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
	   goto bad;
	if (!(sh_trans_temp = Temp_Transform(TRANS_BIN | TRANS_2D, NULL)) ||
	    !(sh_identity_trans_bin =
			Temp_Transform(TRANS_BIN | TRANS_2D, NULL)) ||
	    !(sh_identity_trans_flt =
			Temp_Transform(TRANS_FLT | TRANS_2D, NULL)) ||
	    !(sh_path_temp = Temp_Path(0, 0)) ||
	    !(sh_shape_temp = Box_Shape(0, 0, 1000, 1000, NULL)) ||
	    !(sh_shape_temp1 = Box_Shape(0, 0, 1000, 1000, NULL)) ||
	    !(sh_shape_temp2 = Box_Shape(0, 0, 1000, 1000, NULL)) ||
	    !(sh_shape_temp3 = Box_Shape(0, 0, 1000, 1000, NULL)) ||
	    !(sh_empty_shape = Temp_Shape(0)))
	  {
bad:	   Error_Internal(SH_CTX_TEMP,
		"Create_Context: Cannot create temporaries.");
	   return;
	  }
	Static_Et(FB_et);
	Set_Obj(sh_empty_shape, OBJ_FLAGS, OBJ_NOKILL);
	Set_Obj(sh_path_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_shape_temp, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_shape_temp1, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_shape_temp2, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_shape_temp3, OBJ_FLAGS, OBJ_NOSHRINK | OBJ_NOKILL);
	Set_Obj(sh_identity_trans_flt, OBJ_FLAGS, OBJ_NOKILL);
	Set_Obj(sh_identity_trans_bin, OBJ_FLAGS, OBJ_NOKILL);
	Set_Obj(FB_et, OBJ_FLAGS, OBJ_NOKILL);
/*
 * The cursor context has to be associated with some raster at creation
 * time and since the rasters don't yet exist that it will finally
 * be associated with, use the only one that does exist.
 */
	sh_scratch_mem1_ras = Create_Raster(RAS_MEMORY, NULL);
	Set_Raster(sh_scratch_mem1_ras, RAS_DEPTH, 1);
	sh_cursor = NULL;
	sh_cursor_is_visible = 0;
	sh_curs_ctx = Create_Context(CTX_GENERIC, sh_scratch_mem1_ras);
	wg_init();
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

#endif	/* SH_NO_DEPTH8 */

/*    --uses--			 */
	int	fd;
	struct	fbgattr	fbd_gattr;
	struct  fbtype  fbd_type;
	Unsgn8	pln_grp, pln_grp_index;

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
	if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1)
	  {
	   Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			"\nsunfb_open: Problem determining FBIOGTYPE.");
bad:	   close(fd);
	   Destroy_Obj(scr);
	   return (NULL);
	  }
	if ((pln_grp > DEFAULT_PLANES)
	    && (pln_grp_index)) name[pln_grp_index] = '_';

/*
 * Initialize SCREEN object
 */
	scr->SCR_DEV_FD = fd;
	scr->SCR_HEIGHT = fbd_type.fb_height;
	scr->SCR_WIDTH = fbd_type.fb_width;
	scr->SCR_DEPTH = fbd_type.fb_depth;
	scr->SCR_CMAP_SIZE = fbd_type.fb_cmsize;
/*
 * If ioctl responds to a get attributes request, record 'real' attributes
 *	since it must be a cg4.
 */
	if (ioctl(fd, FBIOGATTR, &fbd_gattr) != -1)
	  {
	   fbd_type.fb_type = fbd_gattr.fbtype.fb_type;
	   scr->SCR_HEIGHT = fbd_gattr.fbtype.fb_height;
	   scr->SCR_WIDTH = fbd_gattr.fbtype.fb_width;
	   scr->SCR_DEPTH = fbd_gattr.fbtype.fb_depth;
	   scr->SCR_CMAP_SIZE = fbd_gattr.fbtype.fb_cmsize;
	  }
/*
 * Initialize remaining fields according to framebuffer type
 */
        switch (fbd_type.fb_type)
          {
	   case FBTYPE_SUN2BW:			/* BW2 */
	   return (sh_init_bw2(scr, 0));

#ifndef	SH_NO_DEPTH8
#ifndef	SH_NO_CG2
	   case FBTYPE_SUN2COLOR:		/* CG2 */
	   return (sh_init_cg2(scr, 0));
#endif	/* SH_NO_CG2 */
#ifndef	SH_NO_CG3
	   case FBTYPE_SUN3COLOR:		/* CG3 */
	   if (fbd_gattr.sattr.emu_type == FBTYPE_SUN4COLOR)
	     {
	       if (scr = sh_init_cg4(scr, 2))	/* Emulates CG4 */
		  scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	       return(scr);
	     }
	   else	return (sh_init_cg4(scr, 0));	/* really a CG3 */
#endif	/* SH_NO_CG3 */
#ifndef	SH_NO_CG4
	   case FBTYPE_SUN4COLOR:		/* CG4 */
	   switch (pln_grp)
	     {
	      case DEFAULT_PLANES:
	      if ((scr = sh_init_cg4(scr, 2))
		  && (fbd_gattr.real_type == FBTYPE_SUN3COLOR)) 
		      scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	      break;

	      case OVL_PLANE:
	      scr->SCR_DEPTH = 1;
	      if (scr = sh_init_bw2(scr, 0))
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;
	
	      case OVE_PLANE:
	      scr->SCR_DEPTH = 1;
	      if (scr = sh_init_bw2(scr, 1))
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;

	      case CLR_PLANES:
	      if (scr = sh_init_cg4(scr, 2))
		  scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	     }
	   return(scr);
#endif	/* SH_NO_CG4 */
#ifndef	SH_NO_CG5
	   case FBTYPE_SUN5COLOR:		/* CG5 */
	   return sh_init_cg5( scr, 0 ) ;
#endif	/* SH_NO_CG5 */
#ifndef	SH_NO_CG6
	   case FBTYPE_SUNFAST_COLOR:		/* CG6 */
	   return (sh_init_cg6(scr, 0));
#endif	/* SH_NO_CG6 */
#ifndef	SH_NO_GP
	   case FBTYPE_SUN2GP:			/* GP (as framebuffer) */
	   return (sh_init_gp(scr));
#endif	/* SH_NO_GP */
#endif	/* SH_NO_DEPTH8 */

	   default:
	   Fatal_Internal(SH_RAS_FB_OPEN_TYPE,
			"\nsh_sunfb_open: Unrecognized frame buffer type.");
	   goto bad;
	  }
}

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
	      return(NULL);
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
		  }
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

	case PT_BIN3D:
	printf("B3D %f, %f, %f\n",
		floatfr(p->b.x), floatfr(p->b.y), floatfr(p->b.z));
	break;

	case PT_BIN3H:
	printf("B3H %f, %f, %f, %f\n", floatfr(p->b.x),
		floatfr(p->b.y), floatfr(p->b.z), floatfr(p->b.w));
	break;

	case PT_FLT2D:
	printf("F2D %f, %f\n", p->f.x, p->f.y);
	break;

	case PT_FLT3D:
	printf("F3D %f, %f, %f\n", p->f.x, p->f.y, p->f.z);
	break;

	case PT_FLT3H:
	printf("F3H %f, %f, %f, %f\n", p->f.x, p->f.y, p->f.z, p->f.w);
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
		c->c_rgb.r / 255., c->c_rgb.g / 255., c->c_rgb.b / 255.);
	break;

	case COL_HSV:
	printf("HSV (%d, %d, %d) = (%f, %f, %f)\n",
		c->c_hsv.h, c->c_hsv.s, c->c_hsv.v,
		c->c_hsv.h / 255., c->c_hsv.s / 255., c->c_hsv.v / 255.);
	break;

	default:
	printf("Illegal color 0X%X\n", c->c_index);
       }
}
