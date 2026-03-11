#ident "@(#)cg8Ras.c	23.51 92/04/22 LIBSHAPES/DD SMI"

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
 *      @@@@    @@@    @@@   @@@  @@@@@   @@@
 *      @   @  @   @  @     @     @      @   @
 *      @@@@   @@@@@   @@@  @     @  @@   @@@
 *      @  @   @   @      @ @     @   @  @   @
 *      @   @  @   @   @@@   @@@  @@@@@   @@@
 *
 *	Cg8 memory framebuffer raster operations.
 *
 ****/
#ifndef SH_NO_CG8

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/mpg.h"
#include "sh_CT.h"
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>

#ifdef SYSV
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#include <sys/file.h>

#ifdef SYSV
#include <pixrect/pixrect.h>
#include <pixrect/pr_planegroups.h>
#include <sys/memreg.h>
#include <sys/unistd.h>
#else
#include <pixrect/pixrect_hs.h>
#include <pixrect/memreg.h>
#endif

#ifndef NO_SUNVIEW
/*
 * The only files Shapes needs below are cms.h and win_ioctl.h.  All the
 * others are needed for those two files to have all their needs defined.
 */
#include <sys/time.h>
#ifdef SYSV
#include <sys/rect.h>
#include <sys/rectlist.h>
#include <pixrect/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#else /* SYSV */
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#endif /* SYSV */
#endif				/* NO_SUNVIEW */

#ifndef FBTYPE_MEMCOLOR
#define FBTYPE_MEMCOLOR         7	/* memory 24-bit */
#endif				/* FBTYPE_MEMCOLOR */

#include "sh_win_grab.h"
/* Round value up to specified granularity -- gran must be a power of two */
#define	roundup(val, gran)	((val) + (gran) - 1 & ~((gran) - 1))

static char *cmapname[] = {
    NULL, "shapes1", "shapes2", "shapes3", "shapes4",
"shapes5", "shapes6", "shapes7", "shapes8"};

enum {
    VIS_1_BIT=0,
    VIS_24_BIT};

#ifdef NEWSHAPE
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x)  ((int)(x))
#endif

#ifndef	SH_NO_CURSOR
static RASTER cg8_ovl_ras = NULL;
static RASTER cg8_ove_ras = NULL;
static RASTER cg8_ove_backing_ras = NULL;
static CONTEXT cg8_curs_ove_ctx = NULL;
static RASTER cg8_image_raster = NULL;	/* Already clipped to mask */

#endif				/* SH_NO_CURSOR */

#define NUM_VISUALS	2	/* Number of visual types exported */

#define NUM_PGS 3	/* number of plane groups */

#define DEFAULT_PG COLOR_PG	

enum {
    OVERLAY_ENABLE_PG,		/* enable plane but also contribues to
				   color */
    OVERLAY_PG,			/* overlay, 2 bit strangeness */
    COLOR_PG,			/* 24 bit color */
};

static struct mpg_info overlay_info, color_info;

extern unsigned char *sh_fb_mmap();	/* memory map framebuffer */

static
init_mono_scr(scr, mapofs)
    SCREEN      scr;
    Unsgn32     mapofs;		/* INP memory map offset */
{
    Unsgn32     bytes,
                pagesize;

#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif
    scr->SCR_DEPTH = 1;
    scr->SCR_VINDEX = VIS_1_BIT;
    scr->SCR_MAX_PLANE_MASK = 1;
    scr->scr_depth_index = RAS_DEPTH_1;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_STROKE_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_DASH_FUN;
    scr->SCR_FILL_FUN =  sh_Scr_Virt[SCR_DEV_MEM1]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_COPY_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_GLYPH_FUN;
    scr->SCR_CMAP_SIZE = 2;

    bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
    if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes,
					  scr->SCR_DEV_FD, mapofs ))) {
	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
    }
}

static
init_color_scr(scr, mapofs)
    FAST SCREEN scr;		/* INP SCREEN object to initialize */
    Unsgn32     mapofs;		/* INP memory map offset */
{

    Unsgn32     bytes,
                pagesize,
                ofs;

#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif
    scr->SCR_DEPTH = 32;
    scr->SCR_VINDEX = VIS_24_BIT;
    scr->SCR_MAX_PLANE_MASK = 0xffffff;
    scr->scr_depth_index = RAS_DEPTH_32;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_STROKE_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_DASH_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_COPY_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_GLYPH_FUN;
    scr->SCR_CMAP_SIZE = 256;

    bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
    if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes, scr->SCR_DEV_FD, mapofs))) {
	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
    }
}

#include <pixrect/cg8var.h>

init_cg8_screen(screen, type)
    SCREEN      screen;
    int         type;
{
int fb_index = -1, ofs, answer;

#ifndef CG8_EIGHT_BIT_PRESENT
    /*
     * This ifndef to distinguish between pre & post 4.1.1GFXRev2Beta2.2
     * header file pixrect/cg8var.h
    */
    /*
     * XXX REMINDKM major kludge alert!!! rasterops added this ioctl to see
     * which kind of rasterops board is on the system - here we issue it
     * without the benefit of their header files - don't do this anywhere
     * kids!!!
     */
    typedef struct Fb_Description {
	short       group;
	short       width;
	short       height;
	short       depth;
	u_int       linebytes;
	u_int       mmap_size;
	u_int       mmap_offset;
    }           Fb_Description;

#define PIP_NFBS 10

    typedef struct Pipio_Fb_Info {
	int         frame_buffer_count;
	u_int       total_mmap_size;
	Fb_Description fb_descriptions[PIP_NFBS];
    }           Pipio_Fb_Info;
#endif
    Pipio_Fb_Info bigtimekludge;

#ifndef CG8_EIGHT_BIT_PRESENT
    answer = ioctl(screen->SCR_DEV_FD, 0x40D05801, &bigtimekludge);
#else
    answer = ioctl(screen->SCR_DEV_FD, PIPIO_G_FB_INFO, &bigtimekludge);
#endif /* CG8_EIGHT_BIT_PRESENT */
    if (answer != -1) {
	int         i;

	for (i = 0; i < bigtimekludge.frame_buffer_count; i++) {
	    if ((type == COLOR_PG) &&
		    (bigtimekludge.fb_descriptions[i].group == PIXPG_24BIT_COLOR)) {
		fb_index = i;
	    } else if ((type  == OVERLAY_PG) && 
	    	(bigtimekludge.fb_descriptions[i].group == PIXPG_OVERLAY)) {
		fb_index = i;
	    } else if ((type == OVERLAY_ENABLE_PG) &&
	    	(bigtimekludge.fb_descriptions[i].group == PIXPG_OVERLAY_ENABLE))
		{
		fb_index = i;
	    }
	}
    }

    if (fb_index != -1) {
	ofs =
	    bigtimekludge.fb_descriptions[fb_index].mmap_offset;
	screen->SCR_LINEBYTES =
	    bigtimekludge.fb_descriptions[fb_index].linebytes;
	screen->SCR_HEIGHT =
	    bigtimekludge.fb_descriptions[fb_index].height;
	screen->SCR_WIDTH =
	    bigtimekludge.fb_descriptions[fb_index].width;
    } else {

	screen->SCR_HEIGHT = 900;
	screen->SCR_WIDTH = 1152;
	switch (type) {
	case COLOR_PG:
	    ofs = 0x40000;
	    screen->SCR_LINEBYTES = screen->SCR_WIDTH * 4;
	    break;
	case OVERLAY_ENABLE_PG:
	    ofs = 0;
	    screen->SCR_LINEBYTES = (((int)screen->SCR_WIDTH + 15) >> 3) & ~1;
	    break;
	case OVERLAY_PG:
	    ofs = 0x20000;
	    screen->SCR_LINEBYTES = (((int)screen->SCR_WIDTH + 15) >> 3) & ~1;
	    break;
	}
    }

    switch (type) {
    case OVERLAY_ENABLE_PG:
	init_mono_scr(screen, ofs);
	break;
    case OVERLAY_PG:
	init_mono_scr(screen, ofs);
	break;
    case COLOR_PG:
	init_color_scr(screen, ofs);
	break;
    default:
	/* An illegal planegroup value */
	return;
    }

    /*
    ** once we create a screen for a plane group, we want it 
    ** to stay around.  Otherwise, transient screens would come
    ** and go during cscript-level MPG operations, which would
    ** be wasteful.
    */
    Set_Obj(screen, OBJ_FLAGS, OBJ_NOKILL);
}

cg8_init_planegroup_lists()
{
    /* Monochrome windows */

    mpg_insert_planegroup(&overlay_info, OVERLAY_ENABLE_PG, MPG_ENABLE, 0,
                      MPG_FILL, 1);
    mpg_insert_planegroup(&overlay_info, OVERLAY_PG, MPG_DRAWABLE, 0,
                      MPG_NOP, 0);

    /* color windows */
    mpg_insert_planegroup(&color_info, COLOR_PG, MPG_DRAWABLE, 0,
                          MPG_NOP, 0);
    mpg_insert_planegroup(&color_info, OVERLAY_ENABLE_PG, MPG_ENABLE, 0,
                          MPG_FILL, 0);
    mpg_insert_planegroup(&color_info, OVERLAY_PG, MPG_ENABLE, 0,
                          MPG_FILL, 0);
}

/****
 *
 * sh_init_cg8(scr)
 * Initialize CG8 device information
 * 1. Create CG8 Raster class (if necessary)
 * 2. Create CG8 Cmap class
 * 3. Assign dispatch vectors for rendering pipelines
 * 4. Map in framebuffer memory memory
 *
 * notes:
 * It is assumed that the following fields of the SCREEN
 * object are already initialized:
 *	SCR_DEV_FD	file descriptor of open FB
 *
 ****/
SCREEN
sh_init_cg8(scr, ofs)
    FAST SCREEN scr;		/* INP SCREEN object to initialize */
{
/*    --calls--				 */
    extern unsigned char *sh_fb_mmap();	/* memory map framebuffer */
    void sh_init_cg8_mpg();

/*    --uses--			 */
    local CLASS_OPER ops_cmap_cg8[];
    local CLASS_OPER ops_cursor_cg8[];
    local CLASS_OPER ops_raster_cg8_mpg[];
    local CLASS_OPER ops_screen_cg8_mpg[];


    static CLASS_DEF class_cg8[CLASS_LAST] = {
	{0, NULL},
	{0, ops_screen_cg8_mpg}, /* SCREEN */
	{CLASS_SRAS, ops_raster_cg8_mpg},	/* RASTER */
	{0, ops_cmap_cg8},	/* CMAP */
	{0, ops_cursor_cg8},	/* CURSOR */
    };

    static struct visual_info cg8_vi = {
	{1152, 900},		/* scrsize_pix */
	{352 , 275},		/* scrsize_mm  */
	{0, 0},			/* cursor_best_size */
	{0, 0},			/* stipple_best_size */
	{0, 0},			/* tile_best_size */
	NULL,			/* colorname_path */
	VIS_1_BIT,		/* preferred visual */
	SUNVIEW_INPUT_ONLY,	/* sv_support_level */
	2			/* nvinfo */
    };
    static struct per_visual_info static_vi[NUM_VISUALS] = {
	{
	    1,			/* number_hwcmaps */
	    1,			/* visual_depth */
	    1,			/* bits_per_pixel */
	    0,			/* dynamic */
	    0,			/* direct */
	    0, 0, 0,		/* Masks */
	    0, 0, 0,		/* Offsets */
	    1,			/* bits per rgb */
	    2,			/* colormap entries */
	    2,			/* nplanes */
	    0,			/* number of buffers */
	    1,			/* Allowable default */
	    1,			/* Exported */
	    1,			/* All-Planes Member */
	},
	{
	    1,			/* number_hwcmaps */
	    24,			/* visual_depth */
	    32,			/* bits_per_pixel */
	    1,			/* dynamic */
	    1,			/* direct */
	    0x0000ff, 0x00ff00, 0xff0000,	/* Masks */
	    0, 8, 16,		/* Offsets */
	    8,			/* bits per rgb */
	    256,		/* colormap entries */
	    8,			/* nplanes */
	    0,			/* number of buffers */
	    1,			/* Allowable default */
	    1,			/* Exported */
	    1,			/* All-Planes Member */
	},
    };			
    VISUAL_INFO vi;

    struct fbcmap bw;
    unsigned char bwred[4], bwgreen[4], bwblue[4];

    Unsgn32     bytes,
                pagesize;
		
    if (!sh_class_type[SCR_DEV_CG8] &&
	    !NewType_Class(SCR_DEV_CG8, SCR_DEV_MEM32, class_cg8, 5)) {
bad:	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
	return (NULL);	/* OOM OK */
    }

#ifdef SYSV
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif

    vi = (VISUAL_INFO) malloc(sizeof(struct visual_info));
    *vi = cg8_vi;
    
    vi->vinfo = (PER_VISUAL_INFO)
      malloc(sizeof(struct per_visual_info) * NUM_VISUALS);
    memset(vi->vinfo,sizeof(struct per_visual_info) * NUM_VISUALS, 0);
    xnewscopy( vi->vinfo, static_vi, sizeof(struct per_visual_info) * NUM_VISUALS);

    /* fix overlay color map so it just like a bwtwo */

    bw.index = PIX_GROUP(PIXPG_OVERLAY) | 0;
    bw.count = 3;
    bw.red =  bwred;
    bw.green = bwgreen;
    bw.blue = bwblue;
    ioctl(scr->SCR_DEV_FD, FBIOGETCMAP, &bw);
    bw.red[0] = 0x00;
    bw.green[0] = 0x00;
    bw.blue[0] = 0x00;
    bw.red[1] = 0xff;
    bw.green[1] = 0xff;
    bw.blue[1] = 0xff;
    bw.red[2] = 0xff;
    bw.green[2] = 0xff;
    bw.blue[2] = 0xff;
    ioctl(scr->SCR_DEV_FD, FBIOPUTCMAP, &bw);

    scr->SCR_VISUAL_INFO = vi;
    scr->SCR_PSCREENS = (SCREEN *) malloc(NUM_PGS * sizeof(SCREEN));
    scr->SCR_PSCREENS[OVERLAY_ENABLE_PG] = NULL;
    scr->SCR_PSCREENS[OVERLAY_PG] = NULL;
    scr->SCR_PSCREENS[COLOR_PG] = NULL;
    scr->SCR_PSCREENS[DEFAULT_PG] = scr;
    scr->SCR_PHYS_DEV = SCR_DEV_CG8;
    scr->SCR_VIRT_DEV = SCR_DEV_CG8;
    init_cg8_screen(scr, DEFAULT_PG);
    cg8_init_planegroup_lists();
    return (scr);
}

static void
install_cmap(cmap)
/*    --needs--			 */
CMAP	cmap;    
{
/*    --uses--			 */
    struct fbcmap sh_fbcmap;
    struct cmschange cmschange;
    SCREEN	scr = cmap->cmap_screen;
    int         rtrnval;


    if (cmap->cmap_vindex != VIS_24_BIT) 
	return;

    sh_fbcmap.index = PIX_GROUP(PIXPG_24BIT_COLOR) | PR_FORCE_UPDATE | 0;
    sh_fbcmap.count = cmap->CMAP_SIZE;
    sh_fbcmap.red = ((Unsgn8 *)cmap->cmap_data);
    sh_fbcmap.green = ((Unsgn8 *)cmap->cmap_data) + cmap->CMAP_SIZE;
    sh_fbcmap.blue = ((Unsgn8 *)cmap->cmap_data) + 2 * cmap->CMAP_SIZE;
    ioctl(Get_Screen(scr, SCR_DEV_FD),FBIOPUTCMAP, &sh_fbcmap);
}

#ifndef	SH_NO_CURSOR
/****
 *
 * Install_Cursor(curs)
 * This function determines the device dependent method that will
 * be used for cursor rendering based on certain criteria like
 * screen raster type, cursor image and mask size, etc.  It sets
 * the CURS_NEEDS_CUES attribute based on what method will be used.
 * It also creates and initializes a backing raster if the method
 * will require one.
 */
static
install_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
    /* --uses--			 */
    extern CONTEXT sh_curs_ctx;
    FAST Sgn32  x,
                y;
    Unsgn8      cg8_pln_grp,
                pln_grp_index;
    Unsgn8      ovl_name[FB_NAME_SIZE + 4],
                ove_name[FB_NAME_SIZE + 4];

    /*
     * wait until cursor is associated with a screen raster
     */
    if (!curs->CURS_RASTER)
	return (NULL);
    else {
	if (curs->CURS_RASTER->RAS_DEPTH != 1)
	    Set_Raster(curs->CURS_RASTER, RAS_PLNGRP,
		       OVERLAY_PG);
    }
    /*
     * if unable to determine backing store size requirements then error
     */
    if ((!curs->CURS_IMAGE_RASTER) || (!curs->CURS_MASK_RASTER)) {
	Error_Internal(SH_CURS_INIT_RAS,
	       "Set_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	curs->CURS_RASTER = NULL;
	return (NULL);
    }
    curs->curs_method = CURS_MPG;
    curs->curs_planegroups = MPG_BIT_ENCODED(OVERLAY_PG)
	| MPG_BIT_ENCODED(OVERLAY_ENABLE_PG);
    curs->CURS_NEEDS_CUES = 1;
    /*
     * create working rasters if necessary. Make the cursor raster be
     * associated with a COPY of the original screen raster because the screen
     * will have it's planegroup switched from time to time.
     */
    if (!cg8_ovl_ras) {
	cg8_ovl_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(cg8_ovl_ras);
	cg8_ove_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(cg8_ove_ras);
	Set_Raster(cg8_ovl_ras, RAS_PLNGRP, OVERLAY_PG);
	Set_Raster(cg8_ove_ras, RAS_PLNGRP, OVERLAY_ENABLE_PG);
	Shape_Raster(cg8_ovl_ras);
	Shape_Raster(cg8_ove_ras);

	if (!(cg8_ove_backing_ras = Create_Raster(RAS_MEMORY, NULL))) {
	    goto bad;	/* OOM OK */
	}
	Set_Raster(cg8_ove_backing_ras, RAS_DEPTH, 1);

	if (!(cg8_curs_ove_ctx =
	      Create_Context(CTX_GENERIC, cg8_ove_ras))) {
	    goto bad;	/* OOM OK */
	}

	/* Clear cursor and cursor enable planes */

	Clear_Raster(cg8_ovl_ras, cg8_curs_ove_ctx);
	Clear_Raster(cg8_ove_ras, cg8_curs_ove_ctx);

	/*
	 * create working image raster if necessary
	 */
	if (!cg8_image_raster) {
	    if (!(cg8_image_raster = Create_Raster(RAS_MEMORY, NULL))) {
	bad:
		Error_Internal(SH_CURS_INIT_BACK_RAS,
			       "Set_Cursor: Can't create backing raster.");
		curs->CURS_RASTER = NULL;
		return (NULL);
	    }
	    Set_Raster(cg8_image_raster, RAS_DEPTH, 1);
	}
    }
    cg8_ovl_ras->RAS_CURSOR_OVERLAP = 0;

    if (!curs->curs_backing_raster) {
	if (!(curs->curs_backing_raster =
	      Create_Raster(RAS_MEMORY, NULL))) {
	    goto bad;	/* OOM OK */
	}
	Set_Raster(curs->curs_backing_raster, RAS_DEPTH, 1);
    } else
	/* multi-headed may mean we get a cursor from another head */
	if (curs->CURS_RASTER->ras_depth_index !=
		curs->curs_backing_raster->ras_depth_index) {
	Destroy_Raster(curs->curs_backing_raster);
	if (!(curs->curs_backing_raster =
	      Create_Raster(RAS_MEMORY, NULL))) {
	    Error_Internal(SH_CURS_INIT_BACK_RAS,
			   "Set_Cursor: Can't create backing raster.");
	    curs->CURS_RASTER = NULL;
	    return (NULL);	/* OOM OK */
	}
	Set_Raster(curs->curs_backing_raster, RAS_DEPTH,
		   Get_Raster(curs->CURS_RASTER, RAS_DEPTH));
    }
    /*
     * determine new dimensions
     */
    x = (curs->CURS_IMAGE_RASTER->RAS_DIM.x >
	 curs->CURS_MASK_RASTER->RAS_DIM.x) ?
	curs->CURS_IMAGE_RASTER->RAS_DIM.x :
	curs->CURS_MASK_RASTER->RAS_DIM.x;

    y = (curs->CURS_IMAGE_RASTER->RAS_DIM.y >
	 curs->CURS_MASK_RASTER->RAS_DIM.y) ?
	curs->CURS_IMAGE_RASTER->RAS_DIM.y :
	curs->CURS_MASK_RASTER->RAS_DIM.y;
    /*
     * redimension backing and working rasters if necessary
     */
    Coord_2D(&curs->curs_dim, x, y);
    if ((curs->curs_backing_raster->RAS_DIM.x != x) ||
	    (curs->curs_backing_raster->RAS_DIM.y != y))
	Set_Raster(curs->curs_backing_raster, RAS_DIM, &curs->curs_dim);
    Shape_Raster(curs->curs_backing_raster);

    if ((cg8_ove_backing_ras->RAS_DIM.x != x) ||
	    (cg8_ove_backing_ras->RAS_DIM.y != y))
	Set_Raster(cg8_ove_backing_ras, RAS_DIM, &curs->curs_dim);
    Shape_Raster(cg8_ove_backing_ras);

    if ((cg8_image_raster->RAS_DIM.x != x) ||
	    (cg8_image_raster->RAS_DIM.y != y))
	Set_Raster(cg8_image_raster, RAS_DIM, &curs->curs_dim);
    Shape_Raster(cg8_image_raster);

    Set_Context(sh_curs_ctx, CTX_RASTER, cg8_ovl_ras);

    /*
     * logically AND Cursor image bits with enable bits and store in our
     * working image raster.
     */
    /* Temproraily use the overlay enable context to create */
    /* The working raster */
    Set_Context(cg8_curs_ove_ctx, CTX_RASTER, cg8_image_raster);
    Set_Context(cg8_curs_ove_ctx, CTX_ROP, CTX_ROP_SRC);
    Display_Raster(curs->CURS_MASK_RASTER, cg8_curs_ove_ctx,
		   (SHAPE) NULL);
    Set_Context(cg8_curs_ove_ctx, CTX_ROP, CTX_ROP_AND);
    Display_Raster(curs->CURS_IMAGE_RASTER, cg8_curs_ove_ctx,
		   (SHAPE) NULL);

    Set_Context(cg8_curs_ove_ctx, CTX_RASTER, cg8_ove_ras);
    Set_Context(cg8_curs_ove_ctx, CTX_ROP, CTX_ROP_SRC);
    curs->curs_backing_is_valid = 0;	/* invalidate backing */
    return (~0);
}

/****
 *
 * Remove_Cursor(curs)
 * This function restores the screen image where the cursor was
 * previously positioned thus removing the cursor.
 *
 ****/
static
remove_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
    /* --uses--			 */
    extern Unsgn8 sh_cursor_is_visible;
    extern CONTEXT sh_curs_ctx;
    extern SHAPE sh_shape_curs_temp;
    FAST RASTER dst_raster;
    FAST Unsgn8 ras_cursor_overlap;
    FAST Unsgn8 ove_ras_cursor_overlap;
    SHAPE       shape;
    FAST Sgn32  x,
                y;
    POINT_2D    p;
    FBATTR      save_attrs;
    CONTEXT     save_ctx;

    if (!sh_cursor_is_visible ||
	    !curs->curs_backing_raster ||
	    !curs->curs_backing_is_valid ||
	    Get_Shape(&(curs->curs_clip_shape), SHAPE_EMPTY))
	return (NULL);

    save_attrs = *FB_attrs;	/* save rendering attrs */
    save_ctx = FB_ctx;
    Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		Point_I2D(&p, curs->curs_prev_org.x, curs->curs_prev_org.y));
    dst_raster = sh_curs_ctx->CTX_RASTER;
    /*
     * save raster overlap status and disable possible recursive infinite loop
     */
    ras_cursor_overlap = dst_raster->RAS_CURSOR_OVERLAP;
    dst_raster->RAS_CURSOR_OVERLAP = 0;
    ove_ras_cursor_overlap = cg8_curs_ove_ctx->CTX_RASTER->RAS_CURSOR_OVERLAP;
    cg8_curs_ove_ctx->CTX_RASTER->RAS_CURSOR_OVERLAP = 0;

    if (!(Get_Shape(&(dst_raster->RAS_CLIP_AREA), SHAPE_EMPTY))) {
	FB_disp = sh_curs_ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FB_rop = sh_curs_ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) sh_curs_ctx->CTX_PLANE_ENABLE;
	switch (dst_raster->ras_depth_index) {
	case RAS_DEPTH_1:
	    FB_col = APPLY_CMAP_1(dst_raster->RAS_CMAP,
				  &(sh_curs_ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_1(dst_raster->RAS_CMAP,
				   &(sh_curs_ctx->CTX_BACK_COLOR));
	    break;

	case RAS_DEPTH_8:
	    FB_col = APPLY_CMAP_8(dst_raster->RAS_CMAP,
				  &(sh_curs_ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(dst_raster->RAS_CMAP,
				   &(sh_curs_ctx->CTX_BACK_COLOR));
	    break;

	case RAS_DEPTH_32:
	    FB_col = APPLY_CMAP_32(dst_raster->RAS_CMAP,
				   &(sh_curs_ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_32(dst_raster->RAS_CMAP,
				    &(sh_curs_ctx->CTX_BACK_COLOR));
	    break;

	default:
	    FB_col = Apply_Cmap(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	    FB_bcol = Apply_Cmap(dst_raster->RAS_CMAP,
				 &(sh_curs_ctx->CTX_BACK_COLOR));
	}
	FB_ctx = sh_curs_ctx;
	FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.x +
	    fracti(dst_raster->RAS_ORG.x);
	FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.y +
	    fracti(dst_raster->RAS_ORG.y);
	x = floorfr(FB_pen.x);
	y = floorfr(FB_pen.y);
	/* subtract src */
	FB_pen.x -= fracti(curs->curs_backing_raster->RAS_ORG.x);
	FB_pen.y -= fracti(curs->curs_backing_raster->RAS_ORG.y);
	Bound_Shape(sh_shape_curs_temp, x, y,
		    (x + Get_Raster(curs->curs_backing_raster, RAS_WIDTH)),
		    (y + Get_Raster(curs->curs_backing_raster, RAS_HEIGHT)));
	shape = &(dst_raster->RAS_CLIP_AREA);
	if (sh_shape_curs_temp->SHAPE_XMIN < shape->SHAPE_XMIN)
	    sh_shape_curs_temp->SHAPE_XMIN = shape->SHAPE_XMIN;
	if (sh_shape_curs_temp->SHAPE_YMIN < shape->SHAPE_YMIN)
	    sh_shape_curs_temp->SHAPE_YMIN = shape->SHAPE_YMIN;
	if (sh_shape_curs_temp->SHAPE_XMAX > shape->SHAPE_XMAX)
	    sh_shape_curs_temp->SHAPE_XMAX = shape->SHAPE_XMAX;
	if (sh_shape_curs_temp->SHAPE_YMAX > shape->SHAPE_YMAX)
	    sh_shape_curs_temp->SHAPE_YMAX = shape->SHAPE_YMAX;
	if ((sh_shape_curs_temp->SHAPE_XMIN <
	     sh_shape_curs_temp->SHAPE_XMAX)
		&& (sh_shape_curs_temp->SHAPE_YMIN <
		    sh_shape_curs_temp->SHAPE_YMAX)) {
	    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;

	    FB_rnd_copy = *((RND_FUNC *)
			    Get_Screen(dst_raster->ras_screen, SCR_COPY_FUN))
		[FB_disp];
	    RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
		       curs->curs_backing_raster, &FB_pen);
	    RenderCopy(cg8_curs_ove_ctx->CTX_RASTER, FB_attrs,
		       sh_shape_curs_temp, cg8_ove_backing_ras, &FB_pen);

	} else
	    sh_shape_curs_temp->SHAPE_SIZE = 0;
    }
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attrs and clip */
    dst_raster->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    cg8_curs_ove_ctx->CTX_RASTER->RAS_CURSOR_OVERLAP = ove_ras_cursor_overlap;
    sh_cursor_is_visible = 0;	/* mark cursor as not visible */
}

/****
 *
 * Display_Cursor(curs)
 * This function prepares the cursor for rendering, if necessary,
 * and displays the cursor at CURS_ORG.
 *
 ****/
static
display_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
    /* --uses--			 */
    extern Unsgn8 sh_cursor_is_visible;
    extern SHAPE sh_shape_curs_temp;
    extern CONTEXT sh_curs_ctx;
    extern int  sh_FB_ROP_TRANS[];
    FAST Sgn32  x,
                y;
    FAST Unsgn8 ras_cursor_overlap;
    POINT_2D    p;
    FBATTR      save_attrs;
    CONTEXT     save_ctx;
    FAST SHAPE  shape,
                cshape;
    RASTER      srcras,
                dstras;


    save_attrs = *FB_attrs;	/* save rendering attrs */
    save_ctx = FB_ctx;
    Remove_Cursor(curs);
    /*
     * if cursor needs prepared, do it
     */
    if (!curs->curs_is_valid) {
	if (!curs->CURS_RASTER) {
	    Error_Internal(SH_CURS_RND_RASTER,
	       "Render_Cursor: Cursor not associated with a screen raster.");
	    return (NULL);
	}
	if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER) {
	    Error_Internal(SH_CURS_RND_IMAGE,
	     "Render_Cursor:Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	    return (NULL);
	}
	/*
	 * make sure image raster is visible
	 */
	if (!Shape_Raster(curs->CURS_IMAGE_RASTER))
	    return NULL;
	curs->curs_is_valid = ~0;	/* mark cursor valid */
    }
    x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
    y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
    Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
    shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
    cshape = &(curs->curs_clip_shape);
    Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
		shape->SHAPE_XMAX, shape->SHAPE_YMAX);
    shape = &(cg8_ovl_ras->RAS_CLIP_AREA);
    if (cshape->SHAPE_XMIN < shape->SHAPE_XMIN)
	cshape->SHAPE_XMIN = shape->SHAPE_XMIN;
    if (cshape->SHAPE_YMIN < shape->SHAPE_YMIN)
	cshape->SHAPE_YMIN = shape->SHAPE_YMIN;
    if (cshape->SHAPE_XMAX > shape->SHAPE_XMAX)
	cshape->SHAPE_XMAX = shape->SHAPE_XMAX;
    if (cshape->SHAPE_YMAX > shape->SHAPE_YMAX)
	cshape->SHAPE_YMAX = shape->SHAPE_YMAX;
    Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), -x, -y);
    if ((cshape->SHAPE_XMIN >= cshape->SHAPE_XMAX)
	    || (cshape->SHAPE_YMIN >= cshape->SHAPE_YMAX)) {
	cshape->SHAPE_SIZE = 0;
	return;
    } else
	cshape->SHAPE_SIZE = SHAPE_RECT_SIZE;

    /*
     * record raster overlap status and disable possible recursive infinite
     * loop
     */
    ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;

    Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		Point_I2D(&p, curs->CURS_ORG.x, curs->CURS_ORG.y));
    /*
     * save cursor raster in backing raster
     */
    srcras = Get_Context(sh_curs_ctx, CTX_RASTER);
    dstras = curs->curs_backing_raster;
    if (dstras->ras_clip_area_set &&
	    !Get_Shape(&(dstras->RAS_CLIP_AREA), SHAPE_EMPTY)) {
	FB_col = APPLY_CMAP_1(dstras->RAS_CMAP, &(sh_curs_ctx->CTX_COLOR));
	FB_bcol = APPLY_CMAP_1(dstras->RAS_CMAP,
			       &(sh_curs_ctx->CTX_BACK_COLOR));
	FB_rop = sh_curs_ctx->CTX_ROP;
	FB_plane_enable = 255;
	FB_disp = sh_curs_ctx->ctx_draw_disp & FB_ROP_FIELD;
	FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
	/*
	 * Get the clip shape of the destination raster (in screen space).
	 * This is just the bounding box of the raster (not the clip path).
	 */
	FB_pen.x = fracti(dstras->RAS_ORG.x) - FB_pen.x;
	FB_pen.y = fracti(dstras->RAS_ORG.y) - FB_pen.y;
	x = floorfr(FB_pen.x);
	y = floorfr(FB_pen.y);
	Translate_Shape(&(srcras->RAS_CLIP_AREA), x, y);
	Bound_Shape(sh_shape_curs_temp,
		    srcras->RAS_CLIP_AREA.SHAPE_XMIN,
		    srcras->RAS_CLIP_AREA.SHAPE_YMIN,
		    srcras->RAS_CLIP_AREA.SHAPE_XMAX,
		    srcras->RAS_CLIP_AREA.SHAPE_YMAX);
	shape = &(dstras->RAS_CLIP_AREA);
	if (sh_shape_curs_temp->SHAPE_XMIN < shape->SHAPE_XMIN)
	    sh_shape_curs_temp->SHAPE_XMIN = shape->SHAPE_XMIN;
	if (sh_shape_curs_temp->SHAPE_YMIN < shape->SHAPE_YMIN)
	    sh_shape_curs_temp->SHAPE_YMIN = shape->SHAPE_YMIN;
	if (sh_shape_curs_temp->SHAPE_XMAX > shape->SHAPE_XMAX)
	    sh_shape_curs_temp->SHAPE_XMAX = shape->SHAPE_XMAX;
	if (sh_shape_curs_temp->SHAPE_YMAX > shape->SHAPE_YMAX)
	    sh_shape_curs_temp->SHAPE_YMAX = shape->SHAPE_YMAX;
	Translate_Shape(&(srcras->RAS_CLIP_AREA), -x, -y);
	if ((sh_shape_curs_temp->SHAPE_XMIN <
	     sh_shape_curs_temp->SHAPE_XMAX)
		&& (sh_shape_curs_temp->SHAPE_YMIN <
		    sh_shape_curs_temp->SHAPE_YMAX)) {
	    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
	    FB_rnd_copy = *((RND_FUNC *) Get_Screen(dstras->ras_screen,
						    SCR_COPY_FUN))[FB_disp];
	    RenderCopy(dstras, FB_attrs,
		       sh_shape_curs_temp, srcras, &FB_pen);
/*
 * also save overlay enable raster in overlay enable backing raster
 */
	    RenderCopy(cg8_ove_backing_ras, FB_attrs,
		       sh_shape_curs_temp, cg8_curs_ove_ctx->CTX_RASTER,
		       &FB_pen);

	} else
	    sh_shape_curs_temp->SHAPE_SIZE = 0;
    }
    curs->curs_backing_is_valid = ~0;	/* mark backing raster valid */

    FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = ~0;

    /*
     * clear out masked area. Note I assume that the image is smaller than the
     * mask
     */
    FB_bcol = 0;
    FB_fill_raster = curs->CURS_MASK_RASTER;
    if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0) {
	FB_rop = CTX_ROP_PAINT;
    } else {
	FB_rop = CTX_ROP_ERASE;
    }
    FB_disp = sh_FB_ROP_TRANS[(int) FB_rop] << FB_ROP_SHIFT;
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(cg8_ovl_ras->ras_screen, SCR_FILL_FUN))
	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
    RenderShape(cg8_ovl_ras, FB_attrs, cshape);

    /* Draw actual cursor */
    FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = ~0;
    FB_bcol = 0;
    FB_fill_raster = cg8_image_raster;	/* Use pre-trimmed raster */
    if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0) {
	FB_rop = CTX_ROP_ERASE;
	FB_disp = sh_FB_ROP_TRANS[(int) FB_rop] << FB_ROP_SHIFT;
    } else {
	FB_rop = CTX_ROP_PAINT;
	FB_disp = sh_FB_ROP_TRANS[(int) FB_rop] << FB_ROP_SHIFT;
    }
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(cg8_ovl_ras->ras_screen, SCR_FILL_FUN))
	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
    RenderShape(cg8_ovl_ras, FB_attrs, cshape);

    
    /* Punch hole in enable plane */
    FB_fill_raster = curs->CURS_MASK_RASTER;
    FB_bcol = 0;
    FB_rop = CTX_ROP_PAINT;
    FB_disp = sh_FB_ROP_TRANS[(int)
			      FB_rop] << FB_ROP_SHIFT;

    FB_rnd_shape = ((RND_FUNC **) Get_Screen(cg8_ove_ras->ras_screen,
		 SCR_FILL_FUN))[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][((int)
		      CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
    RenderShape(cg8_ove_ras, FB_attrs, cshape);

    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attributes */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    sh_cursor_is_visible = ~0;	/* mark cursor as visible */
    curs->curs_prev_org = curs->CURS_ORG;	/* save cursor position */
}

#endif				/* SH_NO_CURSOR */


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
extern	CURSER	sh_cursor ;
	switch( attr )
	{
	  case RAS_DGA_AVAILABLE:
	    if (ras->RAS_DEPTH == 32)
		return RAS_DGA_AVAIL;
	    return RAS_DGA_NONE;
	  default:
	    return(0);
	}
}

static void
set_raster(ras, attr, value)
    RASTER      ras;
    RAS_attr    attr;
    int         value;
{
    void init_raster();
    void destroy_raster();

    switch (attr) {
    case RAS_PLNGRP:
	{
	    SCREEN      screen,
	                newscreen;
	    FAST MPG    mpg = Get_Raster(ras, RAS_MPG);
	    FAST struct mpg_info *mpgi = (struct mpg_info *) mpg->mpg_info;

	    screen = ras->ras_screen;
	    /* Don't do more harm than good */
	    if (mpg->plane_group == value)
		return;

	    /* Store physical planegroups. On CG8 it is simply planegroup bit */
	    /*
	     * encoded.  On devices with virtual and composite planes it is
	     * more complex
	     */
	    mpg->phys_planegroups = MPG_BIT_ENCODED(value);

	    newscreen = screen->SCR_PSCREENS[value];
	    /* switch screen object */
	    if (!newscreen) {
		newscreen = screen->SCR_PSCREENS[value] =
		    Copy_Screen(screen);
		init_cg8_screen(newscreen, value);
		newscreen->SCR_CMAPS = NULL;
		/* REMINDDDJ: currently not checking error status */
		(void)Create_Screen_Cmaps(newscreen);
	    }
	    ras->ras_screen = newscreen;	/* switched */
	    screen = newscreen;
	    mpg->plane_group = value;
	    ras->RAS_CMAP =
	      screen->SCR_CMAPS[mpg->ct ? mpg->ct->CT_HW_CMAP : 0];
	    ras->RAS_DEPTH = screen->SCR_DEPTH;
	    ras->RAS_LINEBYTES = screen->SCR_LINEBYTES;
	    ras->RAS_DATA = screen->SCR_RAS_START;
	    ras->ras_depth_index = screen->scr_depth_index;
	    Set_Obj(ras, OBJ_CLASS_TYPE, Get_Screen(screen, SCR_VIRT_DEV));
	}

	break;

    /* Set the raster's visual index, and update related structures. */

    case RAS_VISUAL_INDEX: /* prefered call, has symmetric "get_raster" */
    case RAS_VISUAL_INFO:  /* non-symmetric call, but still in use. */
	{
	    FAST MPG    mpg = Get_Raster(ras, RAS_MPG);
	    struct mpg_info *mpgi;
	    VISUAL_INFO vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);

	    if (!mpg) {
		init_raster(ras, Get_Raster(ras, RAS_TYPE), "");
		mpg = Get_Raster(ras, RAS_MPG);
	    }
	    if (value >= 0 && value < (int)vi->nvinfo) {
		mpg->visual_index = value;
		ras->RAS_DEPTH = vi->vinfo[value].bits_per_pixel;
		switch (value) {
		  case VIS_1_BIT:
		    mpg->mpg_info = (char *) &overlay_info;
		    break;

		  case VIS_24_BIT:
		    mpg->mpg_info = (char *) &color_info;
		    break;

		  default:
		    fprintf(stderr,
			    "cg8 set_raster, unkown visual (%d)\n", value);
		}
		mpgi = (struct mpg_info *) mpg->mpg_info;
		Set_Raster(ras, RAS_PLNGRP, mpgi->mpg_drawing_planegroup);
	    }
	    break;
	}

#ifdef WGAUXDEV
      case RAS_SERVER_ONLY:
        CheckAuxDevs(ras, value);
        break;
#endif  WGAUXDEV

    default:
	return;
    }
}


/****
 *
 * Init_Device_Raster(ras, startup)
 * Initialize/Cleanup the CG8 raster device.
 *
 ****/
static int
init_device_raster(scrras, startup)
    FAST RASTER scrras;
    int         startup;
{
    /*    --uses-- */
    extern CONTEXT		sh_curs_ctx;
    COLOR                       color;
    int                         orig_pg;
    struct fbcmap 		fbc;

    /* REMINDDDJ: For now, don't do anything on startup */
    if (startup)
        return (1);

    orig_pg = Get_Raster(scrras, RAS_PLNGRP);
    Set_Context(sh_curs_ctx, CTX_RASTER, scrras);

    Set_Raster(scrras, RAS_PLNGRP, OVERLAY_PG);

    /* fix overlay color map so it just like a bwtwo */
    { unsigned char bwred[4], bwgreen[4], bwblue[4];

      fbc.index = PIX_GROUP(PIXPG_OVERLAY) | 0;
      fbc.count = 3;
      fbc.red =  bwred;
      fbc.green = bwgreen;
      fbc.blue = bwblue;
      ioctl(scrras->ras_screen->SCR_DEV_FD, FBIOGETCMAP, &fbc);
      fbc.red[0] = 0x00;
      fbc.green[0] = 0x00;
      fbc.blue[0] = 0x00;
      fbc.red[1] = 0xff;
      fbc.green[1] = 0xff;
      fbc.blue[1] = 0xff;
      fbc.red[2] = 0x00;
      fbc.green[2] = 0x00;
      fbc.blue[2] = 0x00;
      ioctl(scrras->ras_screen->SCR_DEV_FD, FBIOPUTCMAP, &fbc);
    }

    /* Set the cursor plane to white in case it's the boot monitor */
    Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
    Clear_Context(sh_curs_ctx);

    /*
    ** Set the cursor enable plane, in case this is the boot
    ** monitor.  
    */
    Set_Raster(scrras, RAS_PLNGRP, OVERLAY_ENABLE_PG);
    Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 1));
    Clear_Context(sh_curs_ctx);

    /*
    ** It is also necessary to clear the 24-bit plane group to white,
    ** because the prom monitor paints text with a TRANSPARENT background.
    */
    { unsigned char ones[256];
      int  	    i;
    
      Set_Raster(scrras, RAS_PLNGRP, COLOR_PG);

      assert(scrras->ras_screen->SCR_CMAP_SIZE == 256);

      for (i = 0; i < 256; i++)
          ones[i] = 0xff;

      fbc.index = PIX_GROUP(PIXPG_24BIT_COLOR) | PR_FORCE_UPDATE | 0;
      fbc.count = 256;
      fbc.red = ones;
      fbc.green = ones;
      fbc.blue = ones;
      ioctl(Get_Screen(scrras->ras_screen, SCR_DEV_FD), FBIOPUTCMAP, &fbc);

      Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
      Clear_Context(sh_curs_ctx);
    }

    /* restore original planegroup */
    Set_Raster(scrras, RAS_PLNGRP, orig_pg);
    
    return (1);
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
void destroy_raster();
void init_raster();

CLASS_OPER ops_raster_cg8_mpg[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,		/* destroy */
    (CLASS_OPER) init_raster,			/* init */
    (CLASS_OPER) get_raster,			/* get */
    (CLASS_OPER) set_raster,			/* set */
    NULL,                       		/* print */
    NULL,          				/* read */
    NULL,         				/* write */
    NULL,       				/* display */
    NULL,                       		/* store */
    NULL,                       		/* attach */
    NULL,         				/* path */
    NULL,                       		/* color */
    NULL,          				/* clear */
    NULL,     					/* dispatch */
    NULL,     					/* glyph */
    NULL,     					/* image */
    NULL,			     		/* dc plot points */
    NULL,			     		/* clip */
    NULL,	     				/* shape */
    NULL,     					/* vectors */
    NULL,     					/* copy */
    (CLASS_OPER) grab_raster,			/* op_grab */
    (CLASS_OPER) init_device_raster,		/* init device */
};

static      void
init_raster(ras, type, name)
/*    --needs--			 */
    FAST RASTER ras;
    RAS_type    type;
    char       *name;
{
    FAST MPG    mpg;

    /* standard initialization is already called */
    /* Now do mpg initialization */
    mpg = ras->RAS_MPG = (MPG) malloc(sizeof(struct sh_mpg));
    memset(mpg, 0, sizeof(struct sh_mpg));
    mpg->plane_group = NO_PLANE_GROUP;	/* An initial known state */
}

static void
destroy_raster(ras)
    FAST    RASTER ras;
{
    FAST int i;
    FAST MPG mpg = Get_Raster(ras, RAS_MPG);
    /* Before doing the normal destroy operations. Let's destroy all the
       mpg stuff. */
    free(ras->RAS_MPG);
}


static void
destroy_screen(scr)
    FAST SCREEN scr;
{
    /* 
    ** We don't actually ever destroy a screen object we are using
    ** OBJ_NOKILL, but make this function a no-op just in case.
    */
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
/*    --needs--                  */
FAST    SCREEN  screen;
        RASTER  ras;
{
        VISUAL_INFO vi = (VISUAL_INFO)Get_Screen(screen, SCR_VISUAL_INFO);
        Assign_Obj(&(ras->ras_screen), screen);
        Coord_2D(&(ras->RAS_DIM), screen->SCR_WIDTH, screen->SCR_HEIGHT);
        Set_Obj(ras, OBJ_CLASS_TYPE, screen->SCR_VIRT_DEV);
        Set_Raster(ras, RAS_VISUAL_INDEX, vi->preferred_visual);
        return (ras);   /* OOM OK - Returns NULL from Set... */
}



extern int sh_mem1_updatecolors_cursor();

/****
 *
 * Dispatch functions for CG8 CMAP operations
 *
 ****/
CLASS_OPER  ops_cmap_cg8[] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,			/* get */
    NULL,			/* set */
    NULL,			/* print */
    (CLASS_OPER) install_cmap,
    NULL,			/* remove */
    NULL,			/* read */
    NULL,			/* write */
    NULL,			/* extras */
    NULL,
    NULL,
};

/****
 *
 * Dispatch functions for CG8 CURSOR operations
 *
 ****/
static CLASS_OPER ops_cursor_cg8[CURS_OPERS] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,			/* get */
    NULL,			/* set */

#ifndef	SH_NO_CURSOR
    (CLASS_OPER) install_cursor,
    (CLASS_OPER) remove_cursor,
    (CLASS_OPER) display_cursor,
    (CLASS_OPER) sh_mem1_updatecolors_cursor,
#endif				/* SH_NO_CURSOR */
};

CLASS_OPER  ops_screen_cg8_mpg[SCR_OPERS] = {
    (CLASS_OPER) destroy_screen,/* destroy */
    NULL,			/* init */
    NULL,			/* get  */
    NULL,			/* set */
    NULL,			/* print */
    (CLASS_OPER) attach_screen,		/* attach_screen */
};

#endif /* SH_NO_CG8 */
