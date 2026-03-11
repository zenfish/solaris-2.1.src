#ifndef lint
static char sccsid[] = "@(#)cg5Cmap.c	1.2 10/24/89	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	CG5 Cmap routines
 *
 ****/
#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "di/cmap.h"
#include "sh_scr_dev.h"
/********/
#include "di/sh_SCR.h"
/*
#include "sh_CTX.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"
*/
/*
#include <sys/types.h>
#include <sys/ioctl.h>
*/
#include <sys/fcntl.h>
#include <sys/ioccom.h>
#include <sun/fbio.h>
#include <sys/file.h>
#include <pixrect/pixrect_hs.h>
#include <pixrect/memreg.h>
/*
 * The only files Shapes needs below are cms.h and win_ioctl.h.
 * All the others are needed for those two files to have all
 * their needs defined.
 */
#include <sys/time.h>
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>

static  char	*cmapname[] = {
	NULL, "shapes1", "shapes2", "shapes3", "shapes4",
	"shapes5", "shapes6", "shapes7", "shapes8" };

/****
 *
 * install_cmap(cmap)
 * Install CG5 color map. For COL_INDEX, the color map data is in
 * the cmap_data field. For COL_RGB, the color map is in static
 * array sh_red_map, sh_blue_map, sh_green_map
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
static
    install_cmap_cg5(cmap)
/*    --needs--			 */
FAST	CMAP	cmap;
{
    /*    --uses--			 */
    FAST	SCREEN	scr;
    Unsgn8	*r, *g, *b;
    char	*name;
    Unsgn16	n, real_size;
    struct	fbcmap		sh_fbcmap;
    struct	cmschange	cmschange;
    int	rtrnval;
    
    if (!Call_Class(SCR_DEV_MEM8, CLASS_CMAP, CMAP_OP_Install)(cmap))
	return(0);
    scr = cmap->CMAP_RASTER->ras_screen;
#ifndef	NO_COL_DIR
    if (cmap->CMAP_INPUT != COL_INDEX)
    {
	n = sh_size_map;
	real_size = 1 << cmap->cmap_depth;
	r = sh_red_map;
	g = sh_green_map;
	b = sh_blue_map;
	name = "direct";
    }
    else
#endif
    {
	n = cmap->CMAP_SIZE;
	real_size = 1 << cmap->cmap_depth;
	r = cmap->cmap_data;
	g = r + real_size;
	b = g + real_size;
	name = cmapname[cmap->cmap_depth];
    }
    /*
     * If Sunview is not also running on this frame buffer load
     * color map non-cooperatively assuming color map management
     * is being handled elsewhere and is reflected in the value
     * of CMAP_OFFSET.
     */
    if (Get_Screen(scr, SCR_WIN_FD) == -1)
    {
	sh_fbcmap.index = cmap->CMAP_OFFSET;
	sh_fbcmap.count = real_size;
	sh_fbcmap.red = r;
	sh_fbcmap.green = g;
	sh_fbcmap.blue = b;
	rtrnval = ioctl(Get_Screen(scr, SCR_DEV_FD),
			FBIOPUTCMAP, &sh_fbcmap);
    }
    /*
     * else assume color map must be loaded cooperatively with
     * an existing Sunview color map which we don't know about.
     * Sunview (through the ioctl call) will return a new
     * value of cms_addr thereby providing color map segment management
     * which this routine passes on by updating cm->cm_OFFSET.
     */
    else
    {
	cmschange.cc_map.cm_red = NULL;		/* get existing cmap */
	cmschange.cc_map.cm_green = NULL;
	cmschange.cc_map.cm_blue = NULL;
	ioctl(Get_Screen(scr, SCR_WIN_FD), WINGETCMS, &cmschange);
	cmschange.cc_cms.cms_addr = 0;
	if (cmschange.cc_cms.cms_name[0] == 0)	/* set cmap name */
	    strcpy(cmschange.cc_cms.cms_name, name);	/* if not one */
	cmschange.cc_cms.cms_size = real_size;
	cmschange.cc_map.cm_red = r;
	cmschange.cc_map.cm_green = g;
	cmschange.cc_map.cm_blue = b;
	rtrnval = ioctl(Get_Screen(scr, SCR_WIN_FD),
			WINSETCMS, &cmschange);
	if (!rtrnval) cmap->CMAP_OFFSET = cmschange.cc_cms.cms_addr;
    }
    return(rtrnval);
}	

CLASS_OPER sh_Ops_Cmap_cg5[CMAP_OPERS] = {
    NULL,					/* destroy */
    NULL,					/* init */
    NULL,					/* get */
    NULL,					/* set */
    NULL,					/* print */
    (CLASS_OPER)	install_cmap_cg5,	/* install */
    NULL,					/* read */
    NULL,					/* write */
};
