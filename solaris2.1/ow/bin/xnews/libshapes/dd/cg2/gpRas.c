#ident "@(#)gpRas.c	23.9 91/07/07 LIBSHAPES_DD_CG2 SMI"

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
 * GP memory framebuffer raster operations
 *
 */

#ifndef SH_NO_GP

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "di/fb_render.h"

#include <sys/types.h>
#include <fcntl.h>
#ifdef SYSV
#include <sys/gpio.h>
#include <sys/gp1reg.h>
#include <sys/memreg.h>
#include <sys/cg2reg.h>
#else
#include <sun/gpio.h>
#include <pixrect/gp1reg.h>
#include <pixrect/memreg.h>
#include <pixrect/cg2reg.h>
#endif
#include "ras.h"
#include <sys/ioctl.h>
#ifdef SYSV
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

/* Round value up to specified granularity -- gran must be a power of two */
#define roundup(val, gran) ((val) + (gran) - 1 & ~((gran) - 1))

typedef struct class_GPSCR
  {
#include "di/sh_SCR.ah"
   Sgn8		scr_mindev;	/* true minor device number */
   Unsgn16	scr_cmdofs;	/* command buffer memory block offset */
   Unsgn16	scr_fbindex;	/* index of CG2 frame buffer */
   Unsgn8	scr_flags;	/* GP flag info */
   Unsgn8	*scr_shmem;	/* GP shared memory */
  }  *GPSCR;

/****
 *
 * Close_Screen(scr)
 * Close GP screen
 *
 ****/
static void
close_screen(scr)
/*    --needs--			 */
FAST	GPSCR	scr;
{
	gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
	close(scr->SCR_DEV_FD);
}

/****
 *
 * GPSCR object dispatch vector
 *
 ****/
static	CLASS_OPER	ops_scr_gp[SCR_OPERS] = {
	     NULL,		/* destroy */
	     NULL,		/* init */
	     NULL,		/* get */
	     NULL,		/* set */
	     NULL,		/* print */
	     NULL,		/* attach */
(CLASS_OPER) close_screen,
};


/****
 *
 * Get_Raster(ras, attr)
 * Get device specific raster attribute.
 *
 * Set_Raster(ras, attr, val)
 * Set device specific raster attribute.
 *
 ****/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{
	return(0);
}


static void
set_raster(ras, attr, val)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
	return;
}


/****
 *
 * read_ras
 * Read data from GP raster
 *
 ****/
static void
read_ras(ras, type, data)
/*    --uses--			 */
FAST	RASTER	ras;
	int	type;
	char	*data;
{
/*    --uses--			 */
FAST	GPSCR	scr = (GPSCR) ras->ras_screen;

	gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
	Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Read)(ras, type, data);
}

/****
 *
 * write_ras
 * Write data to GP raster
 *
 ****/
static void
write_ras(ras, type, data)
/*    --uses--			 */
FAST	RASTER	ras;
	int	type;
	char	*data;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Write)(ras, type, data);
}

/****
 *
 * display_ras
 * Display raster on context
 *
 ****/
static void
display_ras(ras, ctx, path)
/*    --uses--			 */
	RASTER	ras;
	CONTEXT	ctx;
	PATH	path;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ctx->CTX_RASTER->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Display)(ras, ctx, path);
}

/****
 *
 * store_ras
 * Store raster
 *
 ****/
static void
store_ras(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
	CONTEXT	ctx;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Store)(ras, ctx);
}

/****
 *
 * clear_ras
 * Clear raster
 *
 ****/
static void
clear_ras(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
	CONTEXT	ctx;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Clear)(ras, ctx);
}

/****
 *
 * color_ras
 * Color raster
 *
 ****/
static void
color_ras(ras, col)
/*    --uses--			 */
FAST	RASTER	ras;
	COLOR	*col;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Color)(ras, col);
}

/****
 *
 * path_ras
 * Display path on raster
 *
 ****/
static void
path_ras(ras, ctx, path, how)
/*    --uses--			 */
FAST	RASTER	ras;
	CONTEXT	ctx;
	PATH	path;
	int	how;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Path)(ras, ctx, path, how);
}


/****
 *
 * glyph_ras(ras, ctx, gr, n, o, d, opt)
 * Draw glyphs on raster
 *
 ****/
static void
glyph_ras(ras, ctx, gr, n, o, d, opt)
/*    --uses--			 */
FAST	RASTER	ras;
	CONTEXT	ctx;
	char	*gr;
	int	n;
	char	*o, *d;
	int	opt;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Glyph)
		(ras, ctx, gr, n, o, d, opt);
}


/****
 *
 * image_ras(ri, ro, c, d, dt, st, sc, dc, i, t, fr)
 * Image raster onto raster.
 *
 ****/
static void
image_ras(ri, ro, c, d, dt, st, sc, dc, i, t, fr)
	RASTER	ri;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ri->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Image)(ri, ro, c, d, dt, st, sc, dc, i, t, fr);
}

/****
 *
 * points_ras(c, p, np)
 * Points onto raster.
 *
 ****/
static void
points_ras(c, p, np)
	CONTEXT	c;
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) (c->CTX_RASTER)->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Points)(c, p, np);
}

/****
 *
 * shape_ras(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on raster
 *
 ****/
static void
shape_ras(ras, shape, ctx, opt, count, xoffset, yoffset)
/*    --needs--		 */
	RASTER	ras;		/* raster */
	SHAPE	shape;		/* path to display */
	CONTEXT ctx;		/* context to display in */
	Unsgn32	opt;		/* options */
	Unsgn32	count;		/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Shape)(ras, shape, ctx, opt, count, xoffset, yoffset);
}

/****
 *
 * vector_ras(ras, ctx, pts, count, type, xoffset, yoffset)
 * Display untransformed vectors on raster.
 *
 ****/
static void
vectors_ras(ras, ctx, pts, count, type, xoffset, yoffset)
/*    --needs--		 */
	RASTER	ras;		/* raster */
	CONTEXT ctx;		/* context to display in */
	Sgn16	*pts;		/* options */
	Unsgn32	type;		/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
/*    --uses--                   */
FAST    GPSCR   scr = (GPSCR) ras->ras_screen;
 
        gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
        Call_Class(SCR_DEV_CG2, CLASS_RAS, RAS_OP_Vectors)(ras, ctx, pts, count, type, xoffset, yoffset);
}

static	OBJID	null_func() { };

/*
 * Dispatch functions for non-accelerated GP RASTER
 */
static	CLASS_OPER  ops_ras[RAS_OPERS] = {
(CLASS_OPER)	null_func,	/* destroy */
		NULL,		/* init */
(CLASS_OPER)	get_raster,
(CLASS_OPER)	set_raster,
		NULL,		/* print */
		NULL,		/* read */
(CLASS_OPER)	write_ras,
(CLASS_OPER)	display_ras,
(CLASS_OPER)	store_ras,

		NULL,		/* attach */
(CLASS_OPER)	path_ras,
(CLASS_OPER)	color_ras,
(CLASS_OPER)	clear_ras,
		NULL,		/* dispatch */
(CLASS_OPER)	glyph_ras,
(CLASS_OPER)	image_ras,
(CLASS_OPER)	points_ras,
		NULL,		/* clip */
(CLASS_OPER)	shape_ras,
(CLASS_OPER)	vectors_ras,
};


/****
 *
 * install_cmap(cmap)
 * Install Pixwin color map
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
static void
install_cmap(cmap)
/*    --needs--			 */
	CMAP	cmap;
{
/*    --uses--			 */
FAST    GPSCR	scr = (GPSCR) cmap->cmap_screen;

	gp1_sync(scr->scr_shmem, scr->SCR_DEV_FD);
	Call_Class(SCR_DEV_CG2, CLASS_CMAP, CMAP_OP_Install)(cmap);
}



/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
static	CLASS_OPER ops_cmap[CMAP_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* print */
(CLASS_OPER) 	install_cmap,
};

/****
 *
 * sh_init_gp(scr)
 * Initialize GP SCREEN as framebuffer
 *
 * returns:
 *   GP screen object, NULL on error
 *
 ****/
GPSCR
sh_init_gp(scr)
/*    --needs--			 */
FAST	GPSCR	scr;
{
/*    --calls--			 */
extern	Unsgn8	*sh_fb_mmap();

/*    --uses--			 */
local   CLASS_OPER ops_scr_gp[];
local   CLASS_OPER ops_ras_gp[];
local   CLASS_OPER ops_cmap_gp[];
extern	CLASS_DEF  sh_class_cg2[];
extern	RND_FUNC sh_cg2_stroke_fun[];
extern	RND_FUNC sh_cg2_dash_fun[];
extern	RND_FUNC sh_cg2_fill_fun[];
extern	RND_FUNC sh_cg2_copy_fun[];
extern	RND_FUNC sh_cg2_glyph_fun[];
	struct fbinfo fbinfo;
        int     bytes, pagesize;

static	CLASS_DEF class_gp[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, ops_scr_gp },	/* SCREEN */
	{ 0, ops_ras },		/* RASTER */
	{ 0, ops_cmap },	/* CMAP */
};

	if (!sh_class_type[SCR_DEV_CG2] &&
            !NewType_Class(SCR_DEV_CG2, SCR_DEV_MEM8, sh_class_cg2, 4))
	   goto bad; /* OOM OK */
	if (!sh_class_type[SCR_DEV_GPFB] &&
	    !NewType_Class(SCR_DEV_GPFB, SCR_DEV_CG2, class_gp, 4))
          {
bad:	   Destroy_Obj(scr);
bad1:	   close(scr->SCR_DEV_FD);
	   return (NULL); /* OOM OK */
	  }
/*
 * Make sure screen object is large enough
 */
	if ((Get_Obj(scr, OBJ_SIZE) < sizeof(struct class_GPSCR)) &&
	    !(scr = (GPSCR) Size_Obj(scr, sizeof(struct class_GPSCR))))
	   goto bad1;
	Set_Obj(scr, OBJ_CLASS_TYPE, SCR_DEV_GPFB);
/*
 * Initialize dispatch info
 */
	scr->SCR_DEPTH = 8;
	scr->SCR_MAX_PLANE_MASK = 255;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_PHYS_DEV = SCR_DEV_GPFB;
	scr->SCR_VIRT_DEV = SCR_DEV_GPFB;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_cg2_stroke_fun;
	scr->SCR_DASH_FUN = sh_cg2_dash_fun;
	scr->SCR_FILL_FUN = sh_cg2_fill_fun;
	scr->SCR_COPY_FUN = sh_cg2_copy_fun;
	scr->SCR_GLYPH_FUN = sh_cg2_glyph_fun;
	scr->SCR_LINEBYTES = scr->SCR_WIDTH;

/*
 * Map in the GP shared memory and get GP minor device.
 * fbinfo gives offset of CG2 and which CG2 it is.
 */
	if (!(scr->scr_shmem = sh_fb_mmap(GP1_SHMEM_SIZE,
			scr->SCR_DEV_FD, GP1_SHMEM_OFFSET)))
	   goto bad; /* OOM OK */
        if (ioctl(scr->SCR_DEV_FD, GP1IO_GET_TRUMINORDEV,
		 &(scr->scr_mindev)) < 0)
	   goto bad;
	if (ioctl(scr->SCR_DEV_FD, FBIOGINFO, &fbinfo) < 0)
	   goto bad; /* OOM OK */
	scr->scr_fbindex = fbinfo.fb_unit;
	scr->scr_flags = 0;
/*
 * Map in the CG2.
 * The start of the CG2 board is past the GP control registers.
 * The cg2 address space is 4 megs total: 1 meg pixel addressable, 1 meg
 * bitplane addressable, 1 meg ropio pixel addressable with 1 meg of
 * control registers immediately following. We need the ropio and 
 * ctrl regs mapped in. Together these have a size of "struct cg2fb". 
 * Use the mmap() offset to skip by the GP & the first 2 megs of the CG2.
 */
	pagesize = getpagesize();
	bytes = roundup(sizeof(struct cg2fb) + sizeof(union byteplane),
                pagesize);
	if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes, scr->SCR_DEV_FD,
		fbinfo.fb_addrdelta + 8 * sizeof(union bitplane))))
	   goto bad; /* OOM OK */
	CG2_Ctrl_Reg(scr->SCR_RAS_START)->status.reg.video_enab = 1;
	return (scr);
}
#endif /* SH_NO_GP */
