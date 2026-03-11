#ident "@(#)bw2Ras.c	23.16 91/11/15 LIBSHAPES/DD SMI"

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
 *	@@@@   @   @   @@@
 *	@   @  @   @      @
 *	@@@@   @ @ @   @@@
 *	@   @  @ @ @  @
 *	@@@@    @ @   @@@@
 *
 *	BW2 Screen raster routines
 *
 ****/
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "di/sh_SCR.h"
#include "sh_CTX.h"
#ifdef SYSV
#include <sys/unistd.h>
#endif

#include "sh_win_grab.h"
/* Round value up to specified granularity -- gran must be a power of two */
#define roundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))

/****
 *
 * sh_init_bw2(scr, mapofs)
 * Initialize BW2 device information
 * 1. Create BW2 Raster class (if necessary)
 * 2. Assign dispatch vectors for rendering pipelines
 * 3. Map in framebuffer memory memory
 *
 * notes:
 * It is assumed that the following fields of the SCREEN
 * object are already initialized:
 *	SCR_DEV_FD	file descriptor of open FB
 *	SCR_WIDTH	pixel width of FB
 *	SCR_HEIGHT	pixel height of FB
 *	SCR_DEPTH	depth
 *	SCR_CMAP_SIZE	color map size
 *
 ****/
SCREEN
sh_init_bw2(scr, mapofs)
FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
	Unsgn32	mapofs;		/* INP memory map offset */
{
/*    --calls--                  */
extern  unsigned char *sh_fb_mmap();  /* memory map framebuffer */ 

local	CLASS_OPER ops_cursor_bw2[];
local	CLASS_OPER ops_ras_bw2[];
/*    --uses--			 */
static	CLASS_DEF class_bw2[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },			/* SCREEN */
	{ CLASS_SRAS, ops_ras_bw2 },	/* RASTER */
	{ 0, NULL },			/* CMAP */
	{ 0, ops_cursor_bw2 },		/* CURSOR */
};
	Unsgn32	bytes, pagesize;

	if (!sh_class_type[SCR_DEV_BW2] &&
	    !NewType_Class(SCR_DEV_BW2, SCR_DEV_MEM1, class_bw2, 5))
          {
bad:	   close(scr->SCR_DEV_FD);
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif
	if (scr->SCR_DEPTH != 1) goto bad;
	scr->SCR_MAX_PLANE_MASK = 1;
	scr->scr_depth_index = RAS_DEPTH_1;
	scr->SCR_PHYS_DEV = SCR_DEV_BW2;
	scr->SCR_VIRT_DEV = SCR_DEV_BW2;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_STROKE_FUN;
	scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_DASH_FUN;
	scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_FILL_FUN;
	scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_COPY_FUN;
	scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_GLYPH_FUN;
	scr->SCR_LINEBYTES = (((int)scr->SCR_WIDTH + 15) >> 3) & ~1;
	bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
	if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes,
					      scr->SCR_DEV_FD, mapofs * bytes)))
	   goto bad;	/* OOM OK */
	return (scr);
}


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
	switch( attr )
       {
	  case RAS_DGA_AVAILABLE:
	  return (RAS_DGA_CURS) ;

	  default:
	  return(0);
       }
}


static void
set_raster(ras, attr, val)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
#ifdef WGAUXDEV
    if (attr == RAS_SERVER_ONLY)
      CheckAuxDevs(ras, val);
#endif WGAUXDEV
	return;
}

/****
 * Init_Device_Raster(ras, startup)
 * initialize the raster, in this case,
 * only when we're exiting, and then just
 * clear to white
 */

static int
init_device_raster(ras, startup)
    RASTER ras;
    int	startup;
{
    extern CONTEXT		sh_curs_ctx;
    COLOR color;
    if (! startup) {
	Set_Context(sh_curs_ctx, CTX_RASTER, ras);
	Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
	Clear_Context(sh_curs_ctx);
    }
    return 1;
}


/****
 *
 * Grab_Raster(ras, flag)
 * Grab or ungrab a raster.
 *
 * returns:
 *	enable:
 *		file suffix ("cookie") on success
 *		0 on failure
 *	disable:
 *		0 on success
 *		-1 on failure
 *
 ****/
static int
grab_raster(ras, flag)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	int	flag;
{
	return( wg_set_grab(ras, flag, 1) );
}

static	OBJID	null_func() { }

/****
 *
 * Dispatch functions for RASTER operations
 *
 ****/

static	CLASS_OPER  ops_ras_bw2[RAS_OPERS] = {
(CLASS_OPER)	null_func,		/* destroy */
		NULL,			/* init */
(CLASS_OPER)	get_raster,
(CLASS_OPER)	set_raster,
		NULL,			/* print */
		NULL,			/* read */
		NULL,			/* write */
		NULL,			/* display */
		NULL,			/* store */
		NULL,			/* attach */
		NULL,			/* path */
		NULL,			/* color */
		NULL,			/* clear */
		NULL,			/* dispatch */
		NULL,			/* glyph */
		NULL,			/* image */
		NULL,			/* points */
		NULL,			/* clip */
		NULL,			/* shape */
		NULL,			/* vectors */
		NULL,			/* copy */
   (CLASS_OPER) grab_raster,		/* op_grab */
(CLASS_OPER)	init_device_raster,	/* init device raster */
};


extern int sh_mem1_updatecolors_cursor();

/****
 *
 * Dispatch functions for BW2 CURSOR operations
 *
 ****/
static	CLASS_OPER ops_cursor_bw2[CURS_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* install */
		NULL,		/* remove */
		NULL,		/* display */
#ifndef	SH_NO_CURSOR
(CLASS_OPER) 	sh_mem1_updatecolors_cursor,
#endif	/* SH_NO_CURSOR */
};

