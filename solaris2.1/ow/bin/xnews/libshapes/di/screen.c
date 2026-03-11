#ident "@(#)screen.c	23.24 92/10/09 LIBSHAPES SMI"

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
 *	 @@@   @@@@  @@@@   @@@@@  @@@@@  @   @
 *	@     @      @   @  @      @      @@  @
 *	 @@@  @      @@@@   @@@@   @@@@   @ @ @
 *	    @ @      @   @  @      @      @  @@
 *	@@@@   @@@@  @   @  @@@@@  @@@@@  @   @
 *
 *	SCREEN Object Operators (framebuffer)
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CMAP.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#ifdef	SH_USER
#include "sh_palloc.h"
#include "sh_memaccount.h"
#else	/* SH_USER */
#include <palloc/palloc.h>
#include <palloc/memaccount.h>
#endif	/* SH_USER */

/****
 *
 * Scr_Phys
 * Physical screen table. There is one entry in this table for
 * each SCR_DEV_xxx code. The entry indicates the number of times
 * the physical device has been used. When this use count goes to
 * zero, the device is closed.
 *
 * Scr_Virt
 * Virtual device table. There is an entry in this table for each
 * virtual screen that has been used. It is possible for one physical
 * device to map to several virtual devices (CG4 has color, overlay and
 * enable planes). The entries in this table are SCREEN object handles.
 *
 * SVnext
 * Pointer to the next open Scr_Virt entry
 *
 ****/
extern  SCRDEV	sh_Scr_Spec[];
static  char    Scr_Phys[SCR_DEV_MAX + 1];
        SCREEN  sh_Scr_Virt[SCR_VIRT_MAX];
	SCREEN  *sh_SVnext = &sh_Scr_Virt[1];
/***
 *
 * Create_Screen_Cmaps(scr)
 *
 * Creates all the cmap objects associated with a screen. Assumes that
 * SCR_NUM_HWCMAPS has been set.
 *
 *****/
#ifndef	ADD_OOM_CHECKS
void
#else
int
#endif	ADD_OOM_CHECKS
Create_Screen_Cmaps(scr)
    SCREEN scr;
{
    int 		i;
    if (!scr->SCR_CMAPS) {
	scr->SCR_CMAPS = (CMAP *) palloc(NULL,
					 sizeof(CMAP)*scr->SCR_NUM_HWCMAPS);
#ifdef	ADD_OOM_CHECKS
        if (!scr->SCR_CMAPS) return(NULL);
#endif	ADD_OOM_CHECKS
	for (i=0; i < (int)scr->SCR_NUM_HWCMAPS; i++) {
	    CMAP cm = Create_Cmap(scr, COL_INDEX, scr->SCR_CMAP_SIZE);
	    scr->SCR_CMAPS[i] = cm;
	    cm->cmap_hwindex = i;
	    cm->cmap_hwcount = 0;
	}
    }
#ifdef	ADD_OOM_CHECKS
    return(1);
#endif	ADD_OOM_CHECKS
}

/****
 *
 * Create_Screen(name, open)
 * Create a SCREEN object. This is a macro call to Create_Obj.
 * There is no Temp_Screen call. SCREEN is an internal object
 * and Temp_Screen is not needed anywhere.
 *
 * Init_Obj(screen, name, open)
 * Initialize screen device.
 *
 * 1) Try to open the device (and create a screen object)
 *    if open fails, return error
 * 2) Reference count physical device open
 * 3) Add to virtual device table
 *
 * notes:
 * Init_Obj for a SCREEN object always calls the generic
 * SCREEN initialization routine in this module - init_screen.
 *
 ****/
static SCREEN
init_screen(scr, name, open)
/*    --needs--			 */
FAST	SCREEN	scr;
	char	*name;		/* name of device */
	SCREEN  (*open)();	/* screen device open function */
{
extern	SCREEN	sh_Scr_Virt[];	/* virtual screen table */
local	SCREEN	*sh_SVnext;	/* -> next virtual screen */

	memset(scr, 0, Get_Class(Get_Obj(scr, OBJ_CLASS), CLASS_SIZE));
        scr->SCR_VISUAL_INFO = NULL;
        scr->SCR_PRIVATE = NULL;
	scr->SCR_CMAPS = NULL;
	scr->SCR_VINDEX = 0;
	scr->SCR_NUM_HWCMAPS = 1;
	scr->SCR_NUMBER_OF_CLIENTS = 0;
	strcpy(scr->SCR_NAME, name);

	if (!(scr = (*open)(name, scr)))
	   return (NULL);
	if (sh_class_type[scr->SCR_PHYS_DEV])
	   Set_Obj(scr, OBJ_CLASS_TYPE, scr->SCR_PHYS_DEV);

	/* 
	** At this point, the SCREEN has been specialized to a
	** particular class type. The device open code is responsible for
	** setting SCR_NUM_HWCMAPS to a number other than 1.
	*/
	Create_Screen_Cmaps(scr);

	scr->SCR_WIN_FD = -1;
	++(Scr_Phys[scr->SCR_PHYS_DEV]);
	*sh_SVnext++ = scr;
	return (scr);
}


/****
 *
 * destroy_screen(rasobj)
 * Destroy screen and all storage associated with it.
 *
 * notes:
 * 1) Remove screen from virtual device table
 *    if this was the last table entry, reclaim it
 * 2) dereference physical screen device
 *    if zero, close device
 *
 ****/
static void
destroy_screen(screen)
/*    --needs--			 */
FAST	SCREEN	screen;		/* raster to destroy */
{
/*    --uses--			 */
FAST	SCREEN	*scrptr;	/* -> screen table entry */

	if (screen->SCR_CMAPS) {
	    Unsgn8 i;
	    for (i=0; i < screen->SCR_NUM_HWCMAPS; i++)
	      Destroy_Cmap(screen->SCR_CMAPS[i]);
	    pfree(screen->SCR_CMAPS);
	}
	if (screen->SCR_VISUAL_INFO) {
	    pfree(screen->SCR_VISUAL_INFO->vinfo);
	    pfree(screen->SCR_VISUAL_INFO);
	}

	scrptr = &sh_Scr_Virt[1];		/* skip memory raster entry */
	while (scrptr < sh_SVnext)		/* search thru table */
	  {
	   if (screen == *scrptr)		/* for this screen */
	     {
	      *scrptr = NULL;			/* remove it */
	      if (scrptr == sh_SVnext) --sh_SVnext;
	     }
	   ++scrptr;
	  }
	if (--(Scr_Phys[screen->SCR_PHYS_DEV]) <= 0)
	   Close_Screen(screen);
}


#ifdef	NO_RACHE
#define	sh_cg6_rache_depopulate(screen)
#endif	/* NO_RACHE */

/****
 *
 * close_screen(screen)
 * Close normal Sun framebuffer screen
 * Depopulate screen raster cache if it exists.
 *
 ****/
static void
close_screen(screen)
/*    --needs--			 */
FAST	SCREEN	screen;
{
extern	SCREEN sh_rache_scr0;
extern	SCREEN sh_rache_scr1;

	if (screen == sh_rache_scr0)
	  {
	    sh_cg6_rache_depopulate(screen);
	    sh_rache_scr0 = NULL;
	  }
	else if (screen == sh_rache_scr1)
	  {
	    sh_cg6_rache_depopulate(screen);
	    sh_rache_scr1 = NULL;
	  }
	if (screen->SCR_DEV_FD != -1)
	   close(screen->SCR_DEV_FD);
}

/****
 *
 * Attach_Screen(screen, ras)
 * Attach a raster to a screen object
 *
 * returns:
 *   RASTER object, NULL if attach failed
 *
 ****/
static RASTER
attach_screen(screen, ras)
/*    --needs--			 */
FAST	SCREEN	screen;
	RASTER	ras;
{
	VISUAL_INFO vi = (VISUAL_INFO)Get_Screen(screen, SCR_VISUAL_INFO);
	Assign_Obj(&(ras->ras_screen), screen);
	ras->RAS_DEPTH = screen->SCR_DEPTH;
	Coord_2D(&(ras->RAS_DIM), screen->SCR_WIDTH, screen->SCR_HEIGHT);
	ras->RAS_LINEBYTES = screen->SCR_LINEBYTES;
	Set_Obj(ras, OBJ_CLASS_TYPE, screen->SCR_VIRT_DEV);
	ras->RAS_CMAP = ras->ras_screen->SCR_CMAPS[0];
	ras->RAS_DATA = screen->SCR_RAS_START;
	ras->ras_depth_index = screen->scr_depth_index;
	return (ras);	/* OOM OK - Returns NULL from Set... */
}


static int
  get_screen(scr, attr)
/*    --needs--			 */
FAST SCREEN scr;
SCR_attr attr;
{

  VISUAL_INFO vi;

  /* 
  ** REMINDDDJ: the mm widths and heights given in this file are wrong for anything 
  ** but the 'standard' size 1152x900.  This eventually must be replaced with
  ** a device database that accounts for monitor characteristics.
  */

  switch(attr) {
  case SCR_VISUAL_INFO:
    if (!scr->SCR_VISUAL_INFO) {
      /* Unless overriden we just give the standard visual info stuff that was
	 previously implicit for all sun workstations. This IS the device
	 database
	 */
      switch(scr->scr_depth_index) {
      case RAS_DEPTH_1:
#ifndef	ADD_OOM_CHECKS
	vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info));
#else
	if (!(vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	vi->scrsize_pix.width = scr->SCR_WIDTH;
	vi->scrsize_pix.height = scr->SCR_HEIGHT;
        vi->scrsize_mm.width = ((int)scr->SCR_WIDTH * 254) / 830;
        vi->scrsize_mm.height = ((int)scr->SCR_HEIGHT * 254) / 830;
	vi->cursor_best_size.width = 32;
	vi->cursor_best_size.height = 32;
	vi->stipple_best_size.width = 16;
	vi->stipple_best_size.height = 16;
	vi->tile_best_size.width = 16;
	vi->tile_best_size.height = 16;
	vi->preferred_visual = 0;
        vi->sv_support_level = SUNVIEW_INPUT_AND_APPS;
	vi->nvinfo = 1;
#ifndef	ADD_OOM_CHECKS
	vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info));
#else
	if (!(vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	memset(vi->vinfo,0,sizeof(struct per_visual_info));
	vi->vinfo->number_hwcmaps = 1;
	vi->vinfo->visual_depth = 1;
	vi->vinfo->bits_per_pixel = 1;
	vi->vinfo->colormap_entries = 2;
	vi->vinfo->bits_per_rgb = 1;
	vi->vinfo->number_buffers = 0;
	vi->vinfo->dynamic = 0;
	vi->vinfo->direct = 0;
        vi->vinfo->allowable_default = 1;
        vi->vinfo->exported = 1;
        vi->vinfo->allplanes_member = 1;
	break;
      case RAS_DEPTH_8:
#ifndef	ADD_OOM_CHECKS
	vi = (VISUAL_INFO) palloc(NULL, sizeof(struct visual_info));
#else
	if (!(vi = (VISUAL_INFO) palloc(NULL, sizeof(struct visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	vi->scrsize_pix.width = scr->SCR_WIDTH;
	vi->scrsize_pix.height = scr->SCR_HEIGHT;
        vi->scrsize_mm.width = ((int)scr->SCR_WIDTH * 254) / 830;
        vi->scrsize_mm.height = ((int)scr->SCR_HEIGHT * 254) / 830;
	vi->cursor_best_size.width = 32;
	vi->cursor_best_size.height = 32;
	vi->stipple_best_size.width = 16;
	vi->stipple_best_size.height = 16;
	vi->tile_best_size.width = 16;
	vi->tile_best_size.height = 16;
	vi->preferred_visual = 0;
        vi->sv_support_level = SUNVIEW_INPUT_AND_APPS;
	vi->nvinfo = 1;
#ifndef	ADD_OOM_CHECKS
	vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info));
#else
	if (!(vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	memset(vi->vinfo,0,sizeof(struct per_visual_info));
	vi->vinfo->number_hwcmaps = 1;
	vi->vinfo->visual_depth = 8;
	vi->vinfo->bits_per_pixel = 8;
	vi->vinfo->colormap_entries = 256;
	vi->vinfo->nplanes = 8;
	vi->vinfo->bits_per_rgb = 8;
	vi->vinfo->number_buffers = 0;
	vi->vinfo->dynamic = 1;
	vi->vinfo->direct = 0;
        vi->vinfo->allowable_default = 1;
        vi->vinfo->exported = 1;
        vi->vinfo->allplanes_member = 1;
	break;

      case RAS_DEPTH_32:
#ifndef	ADD_OOM_CHECKS
	vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info));
#else
	if (!(vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	vi->scrsize_pix.width = scr->SCR_WIDTH;
	vi->scrsize_pix.height = scr->SCR_HEIGHT;
        vi->scrsize_mm.width = ((int)scr->SCR_WIDTH * 254) / 830;
        vi->scrsize_mm.height = ((int)scr->SCR_HEIGHT * 254) / 830;
	vi->cursor_best_size.width = 32;
	vi->cursor_best_size.height = 32;
	vi->stipple_best_size.width = 16;
	vi->stipple_best_size.height = 16;
	vi->tile_best_size.width = 16;
	vi->tile_best_size.height = 16;
	vi->preferred_visual = 0;
        vi->sv_support_level = SUNVIEW_NOT_SUPPORTED;
	vi->nvinfo = 1;
#ifndef	ADD_OOM_CHECKS
	vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info));
#else
	if (!(vi->vinfo = (PER_VISUAL_INFO)palloc(NULL,
					    sizeof(struct per_visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	memset(vi->vinfo,0,sizeof(struct per_visual_info));
	vi->vinfo->number_hwcmaps = 1;
	vi->vinfo->visual_depth = 24;
	vi->vinfo->bits_per_pixel = 32;
	vi->vinfo->dynamic = 1;
	vi->vinfo->direct = 1;
	vi->vinfo->red_mask = 0x0000ff;
	vi->vinfo->green_mask = 0x00ff00;
	vi->vinfo->blue_mask = 0xff0000;
	vi->vinfo->red_offset = 0;
	vi->vinfo->green_offset = 8;
	vi->vinfo->blue_offset = 16;
	vi->vinfo->bits_per_rgb = 8;
	vi->vinfo->colormap_entries = 256;
	vi->vinfo->nplanes = 8;
	vi->vinfo->number_buffers = 0;
        vi->vinfo->allowable_default = 1;
        vi->vinfo->exported = 1;
        vi->vinfo->allplanes_member = 1;
	break;
      }    
      scr->SCR_VISUAL_INFO = vi;
    }
    return (int) scr->SCR_VISUAL_INFO;
  }
  return 0;
}

/*ARGSUSED*/
static void
  set_screen(scr, attr, val)
/*    --needs--			 */
FAST	SCREEN	scr;
	int	 attr;
FAST	SCR_attr val;
{
}
/*******
 *
 *  The Copy_Screen operator is specifically to allow MPG devices
 *  to have different SCR_PRIVATE data on each screen copy for a planegroup.
 *
 *******/
static SCREEN
  copy_screen(scr)
FAST	SCREEN scr;
{
  FAST SCREEN ret;

  if (!scr) return scr;

  ret = (SCREEN)Copy_Obj(scr,0);
  return ret;
}
  
/****
 *
 * SCREEN object dispatch vector
 *
 ****/
static	OBJID nullfunc() { }

CLASS_OPER	sh_Ops_Scr[] = {
	(CLASS_OPER) destroy_screen,
	(CLASS_OPER) init_screen,
	(CLASS_OPER) get_screen,	/* get screen */	
	(CLASS_OPER) set_screen,	/* set screen */
	nullfunc,			/* print screen */
	(CLASS_OPER) attach_screen,
	(CLASS_OPER) close_screen,
	(CLASS_OPER) copy_screen,	/* copy screen */
};
