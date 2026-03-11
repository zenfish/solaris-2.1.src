#ident "@(#)cg12Ras.c	1.91 92/02/11 SHAPES/CG12 SMI"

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
 * CG12 multi plane group (1, 4, 8, and 32 bit) raster frame buffer.
 *
 ****/

#ifndef SH_NO_CG12

/*
 * USE_IOCTL_WID is defined for kernels that have support for the
 * latest FBIO_WID_ALLOC ioctl()
 *
 * XXX -- Remove all references to USE_IOCTL_WID when new kernel is standard
 */

#define USE_IOCTL_WID
#define CT_OVERLOAD_DISABLE

#include <sys/ioctl.h>
#include <sys/fcntl.h>
#ifdef SYSV
#include <sys/fbio.h>
#include <pixrect/cg12reg.h>
#else
#include <sun/fbio.h>
#include <sbusdev/cg12reg.h>
#endif /* SYSV */
#include <pixrect/pr_planegroups.h>
#include <errno.h>

#ifdef	SH_USER
#include "sh_palloc.h"
#include "sh_memaccount.h"
#endif	/* SH_USER */
#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "sh_PAT.h"
#include "sh_CURSOR.h"
#include "sh_glyph.h"
#include "di/fb_render.h"
#include "di/mpg_wid.h"
#include "di/sh_WID.h"
#include "di/mpg.h"
#include "cg12_disp.h"
#include "cg12_plngrps.h"

#define	TRUE	1
#define	FALSE	0

#include <memory.h>

#define Init_Planegroups(ras) (cg12_setpln(ras->RAS_MPG->plane_group))

static struct fb_wid_item wid_item[16];
static struct fb_wid_list wid_list;
int                 cg12_hr;

#define DEFAULT_PG COLOR8_PG
#define CG12_4 0x8

enum {
    VIS_OVERLAY=0,
    VIS_8_BIT, 	
    VIS_24_BIT,
};
#define NUM_VISUALS	3	   /* number of visual types exported */

extern unsigned char *cg12mmap(); 
extern char *getenv();


/* following used by cursor tracking code */ 
static RASTER  curs_image_ras = NULL;
static CONTEXT curs_e_ctx = NULL;  
static RASTER  curs_e_backing_ras = NULL;

typedef struct cg12_private_struct {
    /* The following fields cache the screen raster with a planegroup set
       for cursor rendering */
    RASTER  curs_ras;
    RASTER  curs_e_ras;

    /* Pre-allocated wids for different visuals */
    WID wid_4, wid_24;

#ifdef CT_OVERLOAD_DISABLE
    WID wid_8;
#endif CT_OVERLOAD_DISABLE

    Unsgn8 use_1bit;	/* =1 if we are using the 1-bit visual as overlay */
} *cg12_private;

#define priv(scr) ((cg12_private)scr->SCR_PRIVATE)

/* Another private structure */
 
struct cg12_mpg_info{
        unsigned int    z_buf : 1;              /* using z-buffer */
        unsigned int    unique_mpg_info : 1;    /* =1 for unique mpg_info */
};

/****
 * cg12_sc_error(scr, er_num)
 * Error occured during screen create
 ****/
/*ARGUSED*/
SCREEN
cg12_sc_error(scr, er_num)
    SCREEN	scr;	
    int		 er_num;
{
#ifdef DEBUG    
    fprintf(stderr, "cg12 screen create error: %d\n", er_num);
#endif DEBUG
    
    close(scr->SCR_DEV_FD);
    Destroy_Obj(scr);
    return(NULL);

}


struct mpg_info cg12_color8_info, cg12_overlay_info, cg12_color24_info;

cg12_init_planegroup_lists(use1bit)
    int use1bit;	/* =1 if we're using 1 bit as overlay */
{

    if (use1bit) {
	/* 1 bit plane */
	mpg_insert_planegroup(&cg12_overlay_info, OVERLAY_PG, 
			      MPG_DRAWABLE, 0, MPG_NOP, 0);
    
	mpg_insert_planegroup(&cg12_overlay_info, OVERLAY_E_PG, 
			      MPG_ENABLE, 0, MPG_FILL, 1);
    } else {
	/* 4 bit Color plane */
	mpg_insert_planegroup(&cg12_overlay_info, COLOR4_PG, 
			      MPG_DRAWABLE, MPG_BIT_ENCODED(WID_PG),
			      MPG_NOP, 0);
         /* this is only in case dirt gets on the overlay*/
	mpg_insert_planegroup(&cg12_overlay_info, OVERLAY_PG,
			  MPG_ENABLE, 0, MPG_FILL, 0);
	mpg_insert_planegroup(&cg12_overlay_info, OVERLAY_E_PG, 
			      MPG_ENABLE, 0, MPG_FILL, 0);
    
	mpg_insert_planegroup(&cg12_overlay_info, WID2_PG, 
			      MPG_ENABLE, MPG_BIT_ENCODED(WID_PG),
			      MPG_FILL_WID, 0);
    }
    
    /* 8 bit Color plane */
    
    mpg_insert_planegroup(&cg12_color8_info, COLOR8_PG, 
			  MPG_DRAWABLE, MPG_BIT_ENCODED(COLOR24_PG),
			  MPG_NOP, 0);

    /* this is only in case dirt gets on the overlay*/
    mpg_insert_planegroup(&cg12_color8_info, OVERLAY_PG,
			  MPG_ENABLE, 0, MPG_FILL, 0);
    
    mpg_insert_planegroup(&cg12_color8_info, OVERLAY_E_PG, 
			  MPG_ENABLE, 0, MPG_FILL, 0);
    
    mpg_insert_planegroup(&cg12_color8_info, WID_PG, 
			  MPG_ENABLE, 0, MPG_FILL_WID, 0);


    /* 24 bit Image planes */
    
    mpg_insert_planegroup(&cg12_color24_info, COLOR24_PG,
			  MPG_DRAWABLE, 0, MPG_NOP, 0);

    /* this is only in case dirt gets on the overlay*/
    mpg_insert_planegroup(&cg12_color24_info, OVERLAY_PG,
			  MPG_ENABLE, 0, MPG_FILL, 0);
    
    mpg_insert_planegroup(&cg12_color24_info, OVERLAY_E_PG, 
			  MPG_ENABLE, 0, MPG_FILL, 0);

    mpg_insert_planegroup(&cg12_color24_info, WID_PG, 
			  MPG_ENABLE, 0, MPG_FILL_WID, 0);
}


/****
 *
 * init_cg12_overlay_pg(scr, plngrp)
 *
 ****/
static void
init_cg12_overlay_pg(scr, plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{
    
    scr->SCR_DEPTH = 1;
    scr->SCR_VINDEX = VIS_OVERLAY;
    scr->SCR_MAX_PLANE_MASK = 1;
    scr->scr_depth_index = RAS_DEPTH_1;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_STROKE_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_DASH_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_COPY_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH/8;
    scr->SCR_CMAP_SIZE = 2;
    
    /*	
     *	Map in 1-bit overlay plane memory  (from cg12)
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);
    
}

/****
 *
 * init_cg12_color4_pg(scr,plngrp)
 *
 ****/
static void
init_cg12_color4_pg(scr,plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{

    scr->SCR_MAX_PLANE_MASK = 0xf;
    scr->SCR_DEPTH = 8;
    scr->SCR_VINDEX = VIS_OVERLAY; /* Not really used */
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_DASH_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH; 
    scr->SCR_CMAP_SIZE = 16;
#ifdef	EGRET_ACCELERATION
    scr->SCR_STROKE_FUN = m8_stroke_fun;
    scr->SCR_COPY_FUN = m8_copy_fun;
    scr->SCR_FILL_FUN = m8_fill_fun;
#else
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
#endif
    /*	
     *	Map in window id control plane. 
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);

#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)
    gp3_mmap(scr->SCR_DEV_FD);
#endif
}
static 
init_cg12_wid2_pg(scr,plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{

    scr->SCR_MAX_PLANE_MASK = 0x30;
    scr->SCR_DEPTH = 8;
    scr->SCR_VINDEX = VIS_OVERLAY; /* Not really used */
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH; 
    scr->SCR_CMAP_SIZE = 0;
#ifdef	EGRET_ACCELERATION
    scr->SCR_STROKE_FUN = m8_stroke_fun;
    scr->SCR_COPY_FUN = m8_copy_fun;
    scr->SCR_FILL_FUN = m8_fill_fun;
#else
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
#endif
    /*	
     *	Map in window id control plane. 
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);

#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)
    gp3_mmap(scr->SCR_DEV_FD);
#endif
}
static 
init_cg12_zbuf_pg(scr,plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{

    scr->SCR_MAX_PLANE_MASK = 0xffff;
    scr->SCR_DEPTH = 16;
    scr->SCR_VINDEX = VIS_OVERLAY; /* Not really used */
    /*
    scr->scr_depth_index = RAS_DEPTH_16;
    */
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_COPY_FUN = zbuf_copy_fun;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH*2; 
    scr->SCR_CMAP_SIZE = 0;
    /*	
     *	Map in z buffer  plane. 
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);
}

/****
 *
 * init_cg12_color8_pg(scr,plngrp)
 *
 ****/
static void
init_cg12_color8_pg(scr,plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{
    
    scr->SCR_MAX_PLANE_MASK = 255;
    scr->SCR_DEPTH = 8;
    scr->SCR_VINDEX = VIS_8_BIT;
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_CMAP_SIZE = 256;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_DASH_FUN;
#ifndef EGRET_ACCELERATION
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
#else
    scr->SCR_COPY_FUN = m8_copy_fun;
    scr->SCR_STROKE_FUN = m8_stroke_fun;
    scr->SCR_FILL_FUN = m8_fill_fun;
#endif
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH; 
    /*	
     *	Map in 8-bit color plane memory  
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);
    
#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)
    gp3_mmap(scr->SCR_DEV_FD);
#endif
    
}
/****
 *
 * init_cg12_color24_pg(scr,plngrp)
 *
 ****/
static void
init_cg12_color24_pg(scr,plngrp)
     FAST	SCREEN	scr;	/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{
    
    scr->SCR_MAX_PLANE_MASK = 16777215;
    scr->SCR_DEPTH = 32;
    scr->SCR_VINDEX = VIS_24_BIT;
    scr->scr_depth_index = RAS_DEPTH_32;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_CMAP_SIZE = 256;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_PATH_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_DASH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_TRANS_FUN;
#ifndef EGRET_ACCELERATION
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_STROKE_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_COPY_FUN;
#else
    scr->SCR_STROKE_FUN = stroke_fun;
    scr->SCR_FILL_FUN = fill_fun;
    scr->SCR_COPY_FUN = copy_fun;
#endif
#ifndef EGRET_GLYPH_ACCELERATION
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_GLYPH_FUN;
#else
    scr->SCR_GLYPH_FUN = glyph_fun;
#endif
    scr->SCR_LINEBYTES = scr->SCR_WIDTH*4; 
    /*	
     *	Map in 24-bit color plane memory 
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);
    
#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)
    gp3_mmap(scr->SCR_DEV_FD);
#endif
}
/****
 *
 * init_cg12_wid_pg(scr,plngrp)
 *
 ****/
static void
init_cg12_wid_pg(scr,plngrp)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
     Unsgn32 plngrp; 
{
    
    scr->SCR_MAX_PLANE_MASK = 0x3f;
    scr->SCR_DEPTH = 8;
    scr->SCR_VINDEX = VIS_8_BIT; /* Not really used */
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_DASH_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH; 
    scr->SCR_CMAP_SIZE = 2;
#ifdef	EGRET_ACCELERATION
    scr->SCR_STROKE_FUN = m8_stroke_fun;
    scr->SCR_COPY_FUN = m8_copy_fun;
    scr->SCR_FILL_FUN = m8_fill_fun;
#else
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
#endif
    /*	
     *	Map in window id control plane. 
     */ 
    scr->SCR_RAS_START= cg12mmap(scr->SCR_DEV_FD,plngrp);

#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)
    gp3_mmap(scr->SCR_DEV_FD);
#endif
}

/* Initializes a screen object as per the planegroup */
SCREEN
init_cg12_screen(scr,pg)
     SCREEN  scr;
     u_int	pg;
{

    scr->SCR_NUM_HWCMAPS = 1;	/* All screens have only 1 colormap */
    switch (pg) 
      {
	case OVERLAY_PG:
	  init_cg12_overlay_pg(scr,pg);
	  break;
	  
	case OVERLAY_E_PG:
	  init_cg12_overlay_pg(scr, pg);
	  break;

	case WID2_PG:
	  init_cg12_wid2_pg(scr,pg);
	  break;

	case COLOR4_PG:
	  init_cg12_color4_pg(scr,pg);
	  break;

	case COLOR8_PG:
	  scr->SCR_NUM_HWCMAPS =
	    scr->SCR_VISUAL_INFO->vinfo[VIS_8_BIT].number_hwcmaps;
	  init_cg12_color8_pg(scr,pg);
	  break;
	  
	case COLOR24_PG:
	  init_cg12_color24_pg(scr,pg);
	  break;

	case ZBUF_PG:
	  init_cg12_zbuf_pg(scr,pg);
	  break;
	  
	case WID_PG:
	  init_cg12_wid_pg(scr,pg);
	  break;
	  
	  default:
	  fprintf(stderr, "cg12Ras, unknown pg:\n", pg);
      }

    /*
    ** once we create a screen for a plane group, we want it 
    ** to stay around.  Otherwise, transient screens would come
    ** and go during cscript-level MPG operations, which would
    ** be wasteful.
    */
    Set_Obj(scr, OBJ_FLAGS, OBJ_NOKILL);

    return(scr);
}

/****
 *
 * sh_init_cg12(scr)
 * Initialize CG12 device information
 * 1. Create CG12 Raster class (if necessary)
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
sh_init_cg12(scr)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
{
    /*    --calls--                  */    
    local  CLASS_OPER ops_raster_cg12[];
    local  CLASS_OPER ops_cmap_cg12[];
    local  CLASS_OPER ops_screen_cg12[];
    local  CLASS_OPER ops_cursor_cg12[];
    local  CLASS_OPER ops_ct_cg12[];
    local  CLASS_OPER ops_wid_cg12[];
    
    static	CLASS_DEF class_cg12[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, ops_screen_cg12},			/* SCREEN */
	{ CLASS_SRAS, ops_raster_cg12 }, 	/* RASTER */
	{ 0, ops_cmap_cg12 },			/* CMAP */
	{ 0, ops_cursor_cg12 },			/* CURSOR */
	{ 0, NULL },  
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, NULL },
	{ 0, ops_ct_cg12 },		/* CT */
	{ 0, NULL },
	{ 0, ops_wid_cg12 },
    };
    
    static struct visual_info cg12_vi = {
	{0, 0},			/* scrsize_pix */
	{352 , 275},		/* scrsize_mm  */
	{32,32},		/* cursor_best_size */
	{16,16},		/* stipple_best_size */
	{16,16},		/* tile_best_size */
	NULL,			/* colorname_path */
        VIS_8_BIT,		/* Preferred visual */
	SUNVIEW_INPUT_AND_APPS,	/* sv_support_level */
	NUM_VISUALS		/* nvinfo */
      };
    
    static struct per_visual_info static_1bit_overlay = {
	    1,					/* number_hwcmaps */
	    1,					/* visual_depth */
	    1,					/* bits_per_pixel */
	    0,					/* dynamic*/
	    0,					/* direct */
	    0,0,0,				/* Masks */
	    0,0,0,				/* Offsets */
	    1,					/* bits per rgb */
	    2,					/* colormap entries */
	    1,					/* nplanes */
	    0,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    1,					/* All-Planes Member */
	};
    static struct per_visual_info static_vi[NUM_VISUALS] = {
	{
	    1,					/* number_hwcmaps */
	    4,					/* visual_depth */
	    8,					/* bits_per_pixel */
	    1,					/* dynamic*/
	    0,					/* direct */
	    0,0,0,				/* Masks */
	    0,0,0,				/* Offsets */
	    8,					/* bits per rgb */
	    16,					/* colormap entries */
	    4,					/* nplanes */
	    0,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    1,					/* All-Planes Member */
	},			
	{
	    2,					/* number_hwcmaps */
	    8,					/* visual_depth */
	    8,					/* bits_per_pixel */
	    1,					/* dynamic*/
	    0,					/* direct */
	    0,0,0,			 	/* Masks */
	    0,0,0,				/* Offsets */
	    8,					/* bits per rgb */
	    256,				/* colormap entries */
	    8,					/* nplanes */
	    0,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    0,	/* subsumed by the 24 bit */	/* All-Planes Member */
	},
	{
	    1,					/* number_hwcmaps */
	    24,					/* visual_depth */
	    32,					/* bits_per_pixel */
	    1,					/* dynamic*/
	    1,					/* direct */
	    0x0000ff,0x00ff00,0xff0000,		/* Masks */
	    0,8,16,				/* Offsets */
	    8,					/* bits per rgb */
	    256,				/* colormap entries */
	    8,					/* nplanes */
	    2,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    1,					/* All-Planes Member */
	  }};


    VISUAL_INFO vi;
    int		video_on = FBVIDEO_ON;

    (void) ioctl(scr->SCR_DEV_FD, FBIOSVIDEO, &video_on);
    wid_list.wl_list = wid_item;
    if (!(vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info))))
      return NULL;
    *vi = cg12_vi;
    cg12_hr = scr->SCR_WIDTH == 1280;
    vi->scrsize_pix.width = scr->SCR_WIDTH;
    vi->scrsize_pix.height = scr->SCR_HEIGHT;

    if (!(vi->vinfo = (PER_VISUAL_INFO)
	  palloc(NULL,sizeof(struct per_visual_info) * NUM_VISUALS)))
      return NULL;
    memset(vi->vinfo, 0, sizeof(struct per_visual_info) * NUM_VISUALS);
    xnewscopy(vi->vinfo,static_vi,sizeof(struct per_visual_info) * NUM_VISUALS);
    scr->SCR_VISUAL_INFO = vi;


#ifndef USE_IOCTL_WID    
    {
    
	WID_TABLE wtable;
	if (!(wtable = wid_init(64))) return(NULL);
	vi->vinfo[VIS_OVERLAY].wtable = wtable;
	vi->vinfo[VIS_24_BIT].wtable = wtable;
	vi->vinfo[VIS_8_BIT].wtable = wtable;

    }
#endif /* ~USE_IOCTL_WID */

#ifdef CT_OVERLOAD_DISABLE
    /* 
    ** This is an undocumented feature which permits the disabling of
    ** CT overloading.  It's purpose is to provide a bug work-around by
    ** allowing the overloading code to be turned off in case bugs are 
    ** discovered in it.  The work-around is to disable multiple hardware
    ** colormap functionality and to only use a single hardware colormap.
    **
    ** $XNEWS_MAX_HW_CMAPS is an env var which specifies a limit on the
    ** number of hw cmaps used by the CT code.  By setting this to 1,
    ** MHC behavior and, hence, CT overloading are disabled.
    **
    ** Setting this env var to 0 is illegal and is ignored.  Setting it
    ** to 2 or greater is also ignored.
    */
    { char *max_hw_cmaps_str = (char *) getenv("XNEWS_MAX_HW_CMAPS");
      int  max_hw_cmaps;

      if (max_hw_cmaps_str) {
	  max_hw_cmaps = atoi(max_hw_cmaps_str);
	  if (max_hw_cmaps > 0 && 
	      vi->vinfo[VIS_8_BIT].number_hwcmaps > (Unsgn8) max_hw_cmaps)
	      vi->vinfo[VIS_8_BIT].number_hwcmaps = (Unsgn8) max_hw_cmaps;
      }
    }
#endif CT_OVERLOAD_DISABLE

    /* If the CG12 type is not there yet, create it */
    
    if (!sh_class_type[SCR_DEV_CG12] &&
	!NewType_Class(SCR_DEV_CG12, SCR_DEV_MEM8, class_cg12, 22)) {
	  return(cg12_sc_error(scr, 4));	/* OOM OK */
      }
    
    
    /* initialize common screen data */
    
#ifndef	ADD_OOM_CHECKS
    scr->SCR_PSCREENS = (SCREEN*)palloc(NULL,NUM_PGS*sizeof(SCREEN));
#else
    if (!(scr->SCR_PSCREENS = (SCREEN*)palloc(NULL,NUM_PGS*sizeof(SCREEN)))) return(NULL);
#endif	ADD_OOM_CHECKS
    memset(scr->SCR_PSCREENS, 0, sizeof(SCREEN)*NUM_PGS);
    scr->SCR_PHYS_DEV = SCR_DEV_CG12;
    scr->SCR_VIRT_DEV = SCR_DEV_CG12;
    
    scr->SCR_PSCREENS[DEFAULT_PG] = scr;
#ifndef	ADD_OOM_CHECKS
    scr->SCR_PRIVATE = (char*)palloc(NULL,sizeof(struct cg12_private_struct));
#else
    if (!(scr->SCR_PRIVATE = (char*)palloc(NULL,sizeof(struct cg12_private_struct)))) return(NULL);
#endif	ADD_OOM_CHECKS
    memset(scr->SCR_PRIVATE,0,sizeof(struct cg12_private_struct));

    {
	int id;
	if (ioctl(Get_Screen(scr,SCR_DEV_FD), FBIO_DEVID, &id, 0) < 0) {
#ifdef DEBUG	  
	    fprintf(stderr,"sh_init_cg12 DEVID ioctl failed errno = %d\n",
		    errno);
#endif
	    return NULL;
	} 
	priv(scr)->use_1bit = id == 1;	    
    }

    if (priv(scr)->use_1bit)
      vi->vinfo[VIS_OVERLAY] = static_1bit_overlay;
    
    init_cg12_screen(scr,DEFAULT_PG);
    cg12_init_planegroup_lists(priv(scr)->use_1bit);
    {
	struct	fbcmap sh_fbcmap;
	Unsgn8	r[2], g[2], b[2];
	r[0] = g[0] = b[0] = 0;
	r[1] = g[1] = b[1] = 255;

	/* Initialize the monochrome colormap */
	sh_fbcmap.count = 2;
	sh_fbcmap.red = r;
	sh_fbcmap.green = g;
	sh_fbcmap.blue = b;
	sh_fbcmap.index = 0 | PIX_GROUP(PIXPG_OVERLAY);
	ioctl(Get_Screen(scr, SCR_DEV_FD),FBIOPUTCMAP, &sh_fbcmap);
    }
    
    return(scr);
}
/*
 * Allocate window ID's for 4,8, and 24 bit windows.
 * This function MUST be called AFTER the screen object has been initialized
 * (outside sh_init_cg12) because in sh_init_cg12 the screen object still is
 * generic.
 */
static void
init_wids(scr)
    SCREEN scr;
{
    int fd,id;
    struct cg12_private_struct *p = priv(scr);
    struct fb_wid_alloc walloc;
    int free_ret;

    fd= Get_Screen(scr,SCR_DEV_FD);

    if (!priv(scr)->use_1bit) {
	/* We ask for 32 to force a 32 boundary */
	p->wid_4 = Create_Wid(scr, COLOR4_PG, 32);
	/*
	 * no contiguous chunk of 32 wids available ... need to kill all
	 * processes with /dev/cgtwelve open
	 */
	assert(p->wid_4);
	
	assert( (Get_Wid(p->wid_4,WID_VALUE) % 32) == 0);

	walloc.wa_type = FB_WID_DBL_24;
	walloc.wa_index = Get_Wid(p->wid_4,WID_VALUE)+16;
	walloc.wa_count = 16;
	free_ret = ioctl(fd,FBIO_WID_FREE, &walloc);
	assert(free_ret >= 0);		/* FBIO_WID_FREE failed? see errno */

	wid_list.wl_flags = 0;
	wid_list.wl_count = 16;

	for(id=0; id<16; id++) {
	      wid_item[id].wi_attrs = (1<<CG12_WID_8_BIT) |
				       (1 << CG12_WID_ENABLE_3);
	      wid_item[id].wi_values[CG12_WID_8_BIT] = CG12_WID_4BIT_ON;
	      wid_item[id].wi_values[CG12_WID_ENABLE_3] = CG12_WID_4BIT_ON;
	      wid_item[id].wi_index = Get_Wid(p->wid_4,WID_VALUE) + id;
	      wid_item[id].wi_type = 0;
	  }
	ioctl(fd, FBIO_WID_PUT, &wid_list);
    }

    /* Now initialize a wid for the 24 bit visual */
    p->wid_24 = Create_Wid(scr,COLOR24_PG,1);
    wid_list.wl_flags = 0;
    wid_list.wl_count = 1;
    wid_item[0].wi_attrs = (1<<CG12_WID_ENABLE_2) | (1<<CG12_WID_24_BIT) ;
    wid_item[0].wi_values[CG12_WID_24_BIT] = CG12_WID_24_ON;
    wid_item[0].wi_values[CG12_WID_ENABLE_2] = 0;
    wid_item[0].wi_index = Get_Wid(p->wid_24,WID_VALUE);
    wid_item[0].wi_type = 0;
    ioctl(fd,FBIO_WID_PUT,&wid_list);

#ifdef CT_OVERLOAD_DISABLE
    /* 
    ** If using only one of the 2 available hw cmaps, the generic 
    ** bind_raster_ct code will not assign a wid for 8-bit rasters.
    ** In this case, we need to have the cg12 bind_raster_ct make
    ** the wid assignment.  So here we initialize the wid to assign.
    */
    { VISUAL_INFO vi = (VISUAL_INFO) Get_Screen(scr, SCR_VISUAL_INFO);

      p->wid_8 = NULL;	
      if (vi->vinfo[VIS_8_BIT].number_hwcmaps == 1) {
          p->wid_8 = Create_Wid(scr, COLOR8_PG, 1);
          wid_list.wl_flags = 0;
          wid_list.wl_count = 1;
          wid_item[0].wi_attrs = (1<<CG12_WID_8_BIT);
          wid_item[0].wi_values[CG12_WID_8_BIT] = CG12_WID_8_ON;
          wid_item[0].wi_index = Get_Wid(p->wid_8, WID_VALUE);
          wid_item[0].wi_type = 0;
          ioctl(fd, FBIO_WID_PUT, &wid_list);
      }
    }
#endif CT_OVERLOAD_DISABLE
#ifdef DEBUG
    {
	int nwid;
	int atoi();

	/* The total number of wids depends on whether the kernel sucessfully
	   freed the un-used 16 from the 32 allocated for 4-bit visual */
	int max_nwids = (free_ret < 0)? 32 : 48;

	char *num_wids=getenv("XNEWS_NUM_IMAGE_WIDS");
	if (num_wids) {
	    nwid = atoi(num_wids);
	    if (nwid < 2 || nwid > max_nwids) 
	      nwid = max_nwids;
	} else
	  nwid = max_nwids;
	nwid = max_nwids - nwid;
	if (nwid > 0) {
	    /*  Waste this many wids */
	    int i;
	    for (i=0; i<nwid; i++)
	      Create_Wid(scr, COLOR8_PG, 1);
	}
	      
    }
#endif	/*DEBUG*/

}

SCREEN
sh_cg12_open(name, scr)
     char	*name;
     FAST	SCREEN	scr;
{
    int fd;
    struct fbtype fbd_type;
    
    if ((fd = open(name, O_RDWR, 0)) < 0)
      {
	  Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			 "\nsh_cg12_open: Unable to open device.");
	  Destroy_Obj(scr);
	  return (NULL);
      }
    
    if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1)
      {
	  Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			 "\nsh_cg12_open: Problem determining FBIOGTYPE.");
	  return(cg12_sc_error(scr, 9));
      }
    
    scr->SCR_DEV_FD = fd;
    scr->SCR_HEIGHT = fbd_type.fb_height;
    scr->SCR_WIDTH = fbd_type.fb_width;
    scr->SCR_DEPTH = fbd_type.fb_depth;
    
    return (sh_init_cg12(scr));
}

static RASTER
cg12_init_raster(ras)
     FAST	RASTER		ras;
{
    /* standard initialization is already called. */
    /* Do mpg initialization */
    FAST MPG mpg;
    int i;
    struct cg12_mpg_info* priv_mpg;

#ifndef	ADD_OOM_CHECKS
    mpg =  ras->RAS_MPG = (MPG)palloc(NULL,sizeof(struct sh_mpg));
#else
    if (!(mpg =  ras->RAS_MPG = (MPG)palloc(NULL,sizeof(struct sh_mpg)))) return(NULL);
#endif	ADD_OOM_CHECKS
    memset(mpg,0,sizeof(struct sh_mpg));
    mpg->plane_group = NO_PLANE_GROUP; 	/* An initial known state */
    mpg->ct = NULL;
    mpg->wid = NULL;

/* initialize private cg12_mpg_info structure */

#ifndef	ADD_OOM_CHECKS
	priv_mpg = (struct cg12_mpg_info *) malloc(sizeof(struct cg12_mpg_info));
#else
	if (!(priv_mpg = (struct cg12_mpg_info *) malloc(sizeof(struct cg12_mpg_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	mpg->private = (char*) priv_mpg;

	priv_mpg->z_buf = FALSE;
	priv_mpg->unique_mpg_info = FALSE;
    return ras;
}  

static RASTER
attach_screen(screen, ras)
	SCREEN screen;
	RASTER ras;
{
	int i;

/*
	RASTER rval;
	rval = (RASTER) Call_Class(SCR_DEV_GENERIC, 
				   CLASS_SCR, SCR_OP_Attach) (screen, ras);
*/
	VISUAL_INFO vi = (VISUAL_INFO)Get_Screen(screen,SCR_VISUAL_INFO);
	Assign_Obj(&(ras->ras_screen),screen);
	Coord_2D(&(ras->RAS_DIM),screen->SCR_WIDTH,screen->SCR_HEIGHT);
	Set_Obj(ras,OBJ_CLASS_TYPE,screen->SCR_VIRT_DEV);
	Set_Raster(ras,RAS_VISUAL_INDEX,vi->preferred_visual);


	if ( ras && !screen->SCR_PSCREENS[ZBUF_PG]) {

	    for (i=0; i<NUM_PGS; i++) {
		if (!screen->SCR_PSCREENS[i]) {
		    SCREEN newscreen;
		    screen->SCR_PSCREENS[i] = newscreen = Copy_Screen(screen);
		    newscreen->SCR_CMAPS = NULL;
		    init_cg12_screen(newscreen,i);
		    /* REMINDDDJ: currently not checking error status */
		    (void)Create_Screen_Cmaps(newscreen);
		}
	    }
	}

	return(ras);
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
/*ARGSUSED*/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{
	FAST MPG mpg;

        switch(attr){

        case RAS_Z_BUFFER:
            mpg = Get_Raster(ras, RAS_MPG);
            return( ((struct cg12_mpg_info *) mpg->private)->z_buf);

	case RAS_DGA_AVAILABLE:
	    return( RAS_DGA_AVAIL ) ;

        default:
            return(0);
        }

}

/****
 *
 * set_raster(ras, attr, value)
 *
 ****/
static void
set_raster(ras, attr, value)
     RASTER      ras;
     RAS_attr    attr;
     int         value;
{

    int                  rval;
    struct cg12_mpg_info *private_info;
    struct mpg_info      *old_mpg_info;

    VISUAL_INFO	vi;
    MPG 	mpg = Get_Raster(ras, RAS_MPG);
    
    switch (attr) {
      case RAS_PLNGRP:
	{
	    SCREEN      screen, newscreen;
	    
	    screen = ras->ras_screen;
	    
	    /* If already right plane group, return now */
	    
	    if (mpg->plane_group == value) return;
	    
	    newscreen = screen->SCR_PSCREENS[value] ;
	    
	    /* switch screen object */
	    if (!newscreen) {
		newscreen =  screen->SCR_PSCREENS[value] = 
		  Copy_Screen(screen);
		init_cg12_screen(newscreen,value);
		newscreen->SCR_CMAPS = NULL;
		/* REMINDDDJ: currently not checking error status */
		(void)Create_Screen_Cmaps(newscreen);
	    }
	    
	    ras->ras_screen = newscreen; /* switched */
	    screen = newscreen;
	    mpg->plane_group = value;  
	    mpg->phys_planegroups = MPG_BIT_ENCODED(value);
	    ras->RAS_CMAP =
	      screen->SCR_CMAPS[(value == COLOR8_PG && mpg->ct) ?
				mpg->ct->CT_HW_CMAP : 0];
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
	    struct mpg_info *mpgi;
	    struct cg12_private_struct *p = priv(ras->ras_screen);
	    
	    vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);

	    if (!mpg) {
#ifndef	SH_USER
		if (!p->wid_24) init_wids(ras->ras_screen);
#endif	/* SH_USER */
		cg12_init_raster(ras);
		mpg = Get_Raster(ras,RAS_MPG);
	    }
	    
	    if (value >= 0 && value < (int) vi->nvinfo) {
		mpg->visual_index = value;
		/* On egret the flavor is the same as the visual_info */
		mpg->flavor = value;
		ras->RAS_DEPTH = vi->vinfo[value].bits_per_pixel;
		
		switch (value) {

		  case VIS_OVERLAY:
		    mpg->mpg_info = (char*)&cg12_overlay_info;
		    break;

		  case VIS_8_BIT:
		    mpg->mpg_info = (char*)&cg12_color8_info;
		    break;
		    
		  case VIS_24_BIT:
		    mpg->mpg_info = (char*)&cg12_color24_info;

		    break;
		    
		    default:
		    fprintf(stderr, 
			    "cg12 set_raster, unkown visual (%d)\n", value);
		}
		
		mpgi = (struct mpg_info *) mpg->mpg_info;
		Set_Raster(ras,RAS_PLNGRP, mpgi->mpg_drawing_planegroup);
	    }
	}
	break;

	case RAS_Z_BUFFER:
            mpg = Get_Raster(ras, RAS_MPG);
            private_info = (struct cg12_mpg_info *) mpg->private;

            /*
             * If the correct value of RAS_Z_BUFFER is
             * already set, return now.
             */

             if (private_info->z_buf == value)
                return;


            /*
             * If this raster doesn't have a unique mpg_info structur,
             * create one now.
             */

            old_mpg_info = (struct mpg_info*) mpg->mpg_info;

            if ( !private_info->unique_mpg_info &&
                 !(mpg->mpg_info = (char *)mpg_info_copy(mpg->mpg_info))) {

                mpg->mpg_info = (char *) old_mpg_info;
                    break;
            }
	    /* Add or Delete the Z-buffer */

	    if(value){
		rval=mpg_insert_planegroup(mpg->mpg_info,ZBUF_PG,
						MPG_CLIPPING,0,MPG_NOP,0);
	    }
	    else {
		rval=mpg_delete_planegroup(mpg->mpg_info,ZBUF_PG,0);
	    }
	    if(rval == -1){
		if(old_mpg_info != (struct mpg_info*)mpg->mpg_info){
		    mpg_info_free(mpg->mpg_info);
		    mpg->mpg_info = (char *)old_mpg_info;
		}
		break;
	    }
	    /* Store new Z-buffer data */

	    private_info->z_buf = value;
	    private_info->unique_mpg_info=TRUE;
	    break;


      case RAS_ALLOC_WIDS:
	{
	    CT	ct = mpg->ct;
	    void *cv;

	    WID wid;
	    
	    int
	      devfd;

	    /*	If number of wids > 0 we allocate them, and then free up any
	     **	preallocated wids.  If number of wids = 0, we free up any
	     **	previously allocated wids, and then call set_raster with
	     **	RAS_VISUAL_INFO to return to default mode.
	     */

	    vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);
	    if (ct)
		cv = Unbind_Raster_Ct(ct, ras);
	    else
		cv = NULL;

	    if (mpg->wid) {
		if ( (value < 0) || (Get_Wid(mpg->wid,WID_NUMBER)==value &&
				     Get_Wid(mpg->wid,WID_UNIQUE)) )
		  break;

		/*	   Set 1st new wid wlut entry values equal to old */
		wid_item[0].wi_type = 0;
		wid_item[0].wi_attrs = 1; /* bug in ioctl */
		wid_item[0].wi_index = Get_Wid(mpg->wid, WID_VALUE);
		wid_list.wl_flags = 0;
		wid_list.wl_count = 1;

		/*	   Get old wid's data. */
		devfd = Get_Screen(ras->ras_screen,SCR_DEV_FD);	    

		if (ioctl(devfd,FBIO_WID_GET,&wid_list) < 0)
		  printf("Unable to get wid information\n") ;

		/*	Free any existing wids */	
		Destroy_Wid(mpg->wid);
		/* quit pointing to freed objects */
		mpg->wid = NULL;
	    }
	    if ( value > 0 ) {
		wid = Create_Wid(ras->ras_screen, mpg->plane_group, value);

		if ( !wid && (value == 1) && ct) {
		    /* No more wid's available so Let's get one back from the
		       ct's. Unfortunately, this is non-trivial for more than
		       one contiguous wid, so we limit it to getting one wid*/
		    if (Force_Overload_Ct(ct))
		      wid = Create_Wid(ras->ras_screen,
				       mpg->plane_group, value);
		}
		if (wid) {
		    /*  Assign old lut values to new wid. */
  
		    wid_item[0].wi_index = Get_Wid(wid, WID_VALUE);
		    if (ioctl(devfd,FBIO_WID_PUT,&wid_list) < 0)
		      printf("Unable to put wid information\n") ;

		    /* Have new wid, store it. */
		    Set_Wid(wid, WID_UNIQUE, TRUE);
		}
		/* If this is Null then we'll get it back in the
		   RAS_VISUAL_INFO set */
		mpg->wid = wid;
	    }
	    if (ct) (void) Bind_Raster_Ct(ct,ras,cv);
	}
	    break;     

      case RAS_BUFFER_COUNT:
	if ( (value > 0)   &&
	    (value <= 2 ) &&	/*(int)Get_Raster(ras,RAS_BUFFER_INFO)) */
	    (mpg->visual_index == VIS_24_BIT) ) {
	    if ( value > 1 && !Get_Wid(mpg->wid,WID_UNIQUE) )
	      Set_Raster(ras,RAS_ALLOC_WIDS,1);

	    if ( Get_Wid(mpg->wid, WID_UNIQUE))
	      mpg->buffer_count = value;
	}
	
	break;

      case RAS_BUFFER_DISPLAY:

	if (value == mpg->display_buffer)
	  return;

	if (Get_Wid(mpg->wid, WID_UNIQUE) &&
	    value >= 0      &&
	    (unsigned int) value < mpg->buffer_count) {

	    mpg->display_buffer = value;

	    wid_list.wl_list->wi_index = Get_Wid(mpg->wid, WID_VALUE);
	    wid_list.wl_count = 1;
	    wid_list.wl_flags = 0;
	    wid_item[0].wi_type = 0;
 
	    if ( mpg->display_buffer == WX_DB_A ) {
		wid_item[0].wi_attrs = (1 << CG12_WID_DBL_BUF_DISP_A);
		wid_item[0].wi_values[CG12_WID_DBL_BUF_DISP_A]
		  = CG12_WID_A_ON;
	    } else {
		wid_item[0].wi_attrs = (1 << CG12_WID_DBL_BUF_DISP_B);
		wid_item[0].wi_values[CG12_WID_DBL_BUF_DISP_B]
		  = CG12_WID_B_ON;
	    }
 
	    ioctl(Get_Screen(ras->ras_screen,SCR_DEV_FD),
		  FBIO_WID_PUT,&wid_list);
 
	}
	break;
	
      case RAS_BUFFER_READ:
	mpg = Get_Raster(ras,RAS_MPG);

	if (Get_Wid(mpg->wid,WID_UNIQUE) &&
	    value >= 0      &&
	    (unsigned int) value < mpg->buffer_count) {
	    mpg->read_buffer = value;
	}
	break;

      case RAS_BUFFER_WRITE:
	mpg = Get_Raster(ras,RAS_MPG);

	if (Get_Wid(mpg->wid,WID_UNIQUE) &&
	    value >= 0      &&
	    (unsigned int) value < mpg->buffer_count) {
	    mpg->write_buffer = value;
	}
	break;

	default:
	  return;
    }  
}



/****
 *
 * set_screen(scr, attr, value)
 *
 ****/
/*ARGSUSED*/
static void
set_screen(scr, attr, value)
     FAST SCREEN scr;
     RAS_attr    attr;
     int         value;
{
    /*
     * ignore all attributes
     */
}


/****
 *
 * get_screen(scr, attr)
 *
 ****/
static int
get_screen(scr, attr)
     FAST SCREEN scr;
     RAS_attr    attr;
{
    return((int) Call_Class(SCR_DEV_GENERIC, CLASS_SCR, SCR_OP_Get)
	   (scr, attr));
}


/*ARGSUSED*/
static void
destroy_screen(scr)
     FAST   SCREEN scr;
{
    /* 
    ** We don't actually ever destroy a screen object we are using
    ** OBJ_NOKILL, but make this function a no-op just in case.
    */
}


static void
destroy_raster(ras)
     FAST    RASTER ras;
{
    MPG mpg = Get_Raster(ras, RAS_MPG);
    struct cg12_mpg_info *private_info;

    /* Before doing the normal destroy operations. Let's destroy all the
       mpg stuff. */
    /* The start wid may be shared so free it only if
       there are no other references */
    switch (mpg->visual_index)
    {
	case VIS_8_BIT:
	    if (mpg->wid)
		Destroy_Wid(mpg->wid);
	    break;

	case VIS_24_BIT:
	    if (mpg->wid && Get_Wid(mpg->wid, WID_UNIQUE))
		Destroy_Wid(mpg->wid);
	    break;
    }

    private_info= (struct cg12_mpg_info*)mpg->private;
    if(private_info->unique_mpg_info)
	mpg_info_free(mpg->mpg_info);
    pfree(mpg->private);
    
    pfree(mpg);
}

static void
path_raster(ras, path, ctx, how)
/*    --needs--		 */
     RASTER	ras;	/* INP raster */
     FAST	PATH	path;	/* INP path to display */
     FAST	CONTEXT ctx;	/* INP context to display in */
     Unsgn8	how;	/* INP current path, render and/or flush? */
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Path)(ras, path, ctx, how);
}


static void
write_raster(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;		/* RASTER object */
FAST    Unsgn8		*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Write)(ras, data, type);
}

static void
read_raster(ras, data, type)
/*    --needs--                  */
FAST	RASTER  ras;		/* RASTER object */
FAST    unsigned char *data;	/* -> data area */
FAST	RAS_data_type type;
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Read)(ras, data, type);
}
/****
 *
 * clear_ras(ras, ctx)
 * Clears a raster
 * 
 ****/
static void
clear_raster(ras, ctx)
/*    --needs--                  */
FAST    RASTER  ras;
FAST    CONTEXT ctx;
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Clear)(ras, ctx);
}

/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes that context clip shape has been completely
 * precalculated and needs no further intersection with source raster.
 *
 * TODO: this is nearly a direct copy of the generic Display_Raster function
 *	 we can do some more device specific optimization
 *
 ****/
static void
display_raster(srcras, ctx, shape)
/*    --needs--			 */
FAST	RASTER srcras;
FAST	CONTEXT ctx;
        SHAPE	shape;
{
    extern	SHAPE	sh_shape_temp, sh_shape_temp1;
    FAST	RASTER	dstras = ctx->CTX_RASTER;
    SHAPE	tshape, srcshape;
    FAST	Sgn32	x, y;
    
    Lock_Cursor;
    if (Clip_Raster(dstras, ctx))
      {
	  FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	  FB_rop = ctx->CTX_ROP;
	  FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	  switch(dstras->ras_depth_index)
	    {
	      case RAS_DEPTH_1:
		FB_col = APPLY_CMAP_1(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		  APPLY_CMAP_1(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;
		
	      case RAS_DEPTH_8:
		FB_col = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		  APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;
		
	      case RAS_DEPTH_32:
		FB_col = APPLY_CMAP_32(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		  APPLY_CMAP_32(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;
		
		default:
		FB_col = Apply_Cmap(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol = Apply_Cmap(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    }
	  FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
	  FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y);
	  x = lfloorfr(FB_pen.x); y = lfloorfr(FB_pen.y);
	  /*
	   * Get the clip shape of the source raster.
	   * If a SHAPE is specified, it will be used.
	   * Otherwise, it is the bounding box of the source raster.
	   * Intersect the source and destination clip areas.
	   */
	  FB_pen.x -= fracti(srcras->RAS_ORG.x); /* subtract src raster */
	  FB_pen.y -= fracti(srcras->RAS_ORG.y);
	  if ((Sgn32)shape == -1)
	    tshape = &(dstras->ras_clip_shape);
	  else
	    {
	        if (!shape)
	          {
		      if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
						 Get_Raster(srcras, RAS_WIDTH),
						 Get_Raster(srcras, RAS_HEIGHT))))
			{
			    Unlock_Cursor;
			    return;
			}
		      tshape = Intersect_Shape
			(srcshape,&(dstras->ras_clip_shape), sh_shape_temp1);
	          }
	        else
	          {
		      Translate_Shape(shape, x, y);
		      tshape = Intersect_Shape
			(shape, &(dstras->ras_clip_shape), sh_shape_temp1);
		      Translate_Shape(shape, -x, -y);
	          }
	    }
	  if (!tshape || Get_Shape(tshape, SHAPE_EMPTY))
	    {
		Unlock_Cursor;
		return;
	    }
	  /*
	   * Copy the source raster into the destination, using the intersection
	   * of the two clip area.
	   */
	  FB_rnd_copy = *((RND_FUNC *)
			  Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
	    [FB_disp];
	  cg12_setpln(dstras->RAS_MPG->plane_group);
	  Dispatch_Raster(srcras, 0, -1);
	  RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
      }
    Unlock_Cursor;
}
static void
dispatch_raster(ras, attrs, func)
/*    --needs--			 */
RASTER 	ras;
FAST	FBATTR	*attrs;
int	func;		/* which function to set up */
{
    MPG mpg;
    struct wx_dbinfo wx_dbuf;

    cg12_setpln(ras->RAS_MPG->plane_group);

    if (func == -1) {
	/* We're setting up the source for copying */
 
	/*         Set up device for copying a buffer for this raster */
	mpg = Get_Raster(ras,RAS_MPG);
	wx_dbuf.read_buffer = mpg->read_buffer;
	cg12_init_for_copying(&wx_dbuf);
    }
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Dispatch)(ras,attrs,func);
}
/****
 *
 * Poly_Glyph(ras, ctx, gr, n, opt, org, dim)
 * Display glyph list within a context.
 *
 ****/
static void
glyph_raster(ras, ctx, gr, n, org, dim, opt)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;		/* context to display in */
	GLYPH_REF *gr;		/* glyph reference list */
	Unsgn16	n;		/* number of glyph references */
FAST	POINT_B2D *org;		/* upper left corner of bounding box */
FAST	POINT_B2D *dim;		/* pixel dimensions of bounding box */
	Unsgn32	opt;		/* optimization flags */
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Glyph)
      (ras, ctx, gr, n, org, dim, opt);
}


static 
RASTER image_raster(rasi, raso, ctx, odepth, gctransform,
		    cvtransform, mapi, mapo, imagekind, transfers,
		    fillRaster, 
		    red_inverse, green_inverse, blue_inverse,
		    grey_inverse)
     RASTER rasi;
     RASTER raso;
     register CONTEXT ctx;
     TRANSFORM gctransform, cvtransform;
     char *mapi, *mapo;
     int imagekind;
     struct cs_transfers *transfers;
     RASTER fillRaster;
     char red_inverse[], green_inverse[],
       blue_inverse[], grey_inverse[];
{
    cg12_setpln(rasi->RAS_MPG->plane_group);
    return Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
      (rasi, raso, ctx, odepth, gctransform,
       cvtransform, mapi, mapo, imagekind, transfers,
       fillRaster,
       red_inverse, green_inverse, blue_inverse,
       grey_inverse);
}

static void
points_raster(ctx, points, npoints, xoffset, yoffset)
    CONTEXT ctx;
    short *points;
    int npoints, xoffset, yoffset;
{
    RASTER  ras = ((CONTEXT) ctx)->CTX_RASTER;
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Points)
		(ctx, points, npoints, xoffset, yoffset);
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on raster.
 *
 * options are:
 *   SHAPE_NOCLIP	Do not clip to context/raster clip
 *   SHAPE_DEVICE	Shape is in device coordinates (default is
 *			raster coordinates which needs translation)
 *   SHAPE_REPEAT	Repeat with same internal attributes as
 *			previous call - do not validate clip / attributes.
 *   SHAPE_RECTLIST	Shape is actually an X11 polyrectangle list.  List
 *			is assumed to be in raster coordinates.  
 *
 * xoffset and yoffset are offsets to adjust for X11 window borders.
 *
 ****/
static void
shape_raster(ras, shape, ctx, opt, count, xoffset, yoffset)
/*    --needs--		 */
FAST	RASTER	ras;		/* raster */
	SHAPE	shape;		/* path to display */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Unsgn32	opt;		/* options */
	Unsgn32	count;		/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Shape)
      (ras, shape, ctx, opt, count, xoffset, yoffset);
}


/****
 *
 * Vectors_Raster(ras, ctx, pts, count, type, xoff, yoff);
 * Display_Vectors(ctx, pts, count, type, xoff, yoff);
 *
 * Display untransformed vectors on raster.  
 * 
 * pts is a list of signed 16 bit x,y pairs.
 * count is the total number of vertices or segments.
 * types are: 0 = absolute polyline with first vertex assumed to be abs. move.
 *	      1 = relative polyline with first vertex assumed to be abs. move.
 *	      2 = absolute line segments (move, draw, move, draw, ...).
 * xoffset and yoffset are per vector offsets to adjust for X11 window borders.
 *
 ****/
static void
vectors_raster(ras, ctx, pts, count, type, xoff, yoff)
/*    --needs--		 */
	FAST RASTER ras;	/* raster */
	FAST CONTEXT ctx;	/* context to display in */
	FAST Sgn16 *pts;	/* vector list */
	FAST Sgn32 count;	/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	Sgn32 xoff;		/* border offset */
	Sgn32 yoff;		/* border offset */
{
    cg12_setpln(ras->RAS_MPG->plane_group);
    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Vectors)
      (ras, ctx, pts, count, type, xoff, yoff);
}


static CMAP
init_cmap(cmap,root,input)
	CMAP	cmap;
    	OBJID	root;
	COL_type input;
{
    extern CMAP sh_init_cmap32(), sh_init_cmap8();
    switch (cmap->cmap_vindex) {
      case VIS_24_BIT:
	return sh_init_cmap32(cmap,root,input);
      default:
	return sh_init_cmap8(cmap,root,input);
    }
}

static int
write_cmap(cmap, data, format)
	CMAP	cmap;
	Unsgn8	*data;
	Unsgn32	format;
{
    switch (cmap->cmap_vindex) {
      case VIS_24_BIT:
	sh_write_cmap32(cmap, data, format);
	break;
      default:
	sh_write_cmap8(cmap, data, format);
	break;
    }
}


/********
 *
 * The data that goes into the high-order 7 bits of a colormap start index
 * is highly hardware-dependent.  For cg12, it's derived from the visual
 * index, and the colormap number.
 *
 *******/


static int
ioctl_index(cmap)
/*    --needs--			 */
CMAP	cmap;
{
    /* Because all operating systems do not have this version of pixrect
       Allow compilation anyway */

#ifndef PIX_GROUP
#define	PIX_GROUP(g)		((g) << 25)
#endif 

#ifndef PIXG_OVERLAY
#define PIXPG_OVERLAY	 	4
#endif

#ifndef PIXG_4BIT_OVERLAY
#define PIXPG_4BIT_OVERLAY	123
#endif

#ifndef PIXG_8BIT_COLOR
#define PIXPG_8BIT_COLOR	2
#endif

#ifndef PIXG_24BIT_COLOR
#define PIXPG_24BIT_COLOR	5
#endif    

#ifndef PIXPG_ALT_COLOR
#define PIXPG_ALT_COLOR		124
#endif
 
#ifndef PIXPG_ZBUF
#define PIXPG_ZBUF              10
#endif 

    switch (cmap->cmap_vindex) {
      case VIS_OVERLAY:
	if (priv(cmap->cmap_screen)->use_1bit)
	  return 0;
	else
	  return PIX_GROUP((unsigned int) PIXPG_4BIT_OVERLAY);

      case VIS_8_BIT:
	return PIX_GROUP(cmap->cmap_hwindex ? PIXPG_ALT_COLOR :
					PIXPG_8BIT_COLOR);

      case VIS_24_BIT:
	return PIX_GROUP(PIXPG_24BIT_COLOR);
    }
}


static void
install_cmap(cmap)
/*    --needs--			 */
CMAP	cmap;
{
    struct	fbcmap sh_fbcmap;
    /*
      No need for Sunview compatibility so load the right colormap for the
      right planegroup.
      */   

    if(cmap->cmap_vindex == VIS_OVERLAY && priv(cmap->cmap_screen)->use_1bit)
	return ;

    sh_fbcmap.index = 0 | ioctl_index(cmap) ;
    sh_fbcmap.count = cmap->CMAP_SIZE;
    sh_fbcmap.red = (Unsgn8 *)cmap->cmap_data ;
    sh_fbcmap.green = sh_fbcmap.red + cmap->CMAP_SIZE;
    sh_fbcmap.blue = sh_fbcmap.green + cmap->CMAP_SIZE;
    ioctl(Get_Screen(cmap->cmap_screen, SCR_DEV_FD),FBIOPUTCMAP, &sh_fbcmap);

#ifdef DEBUG
    { struct fbcmap     vrfy_cmap;
      Unsgn8		red[256];
      Unsgn8		green[256];
      Unsgn8		blue[256];
      int     	 	i;

      vrfy_cmap.index = sh_fbcmap.index;
      vrfy_cmap.count = sh_fbcmap.count;
      vrfy_cmap.red   = red;
      vrfy_cmap.green = green;
      vrfy_cmap.blue  = blue;
      ioctl(Get_Screen(cmap->cmap_screen, SCR_DEV_FD),FBIOGETCMAP, &vrfy_cmap);
      for (i = 0; i < cmap->CMAP_SIZE; i++) 
	if (sh_fbcmap.red[i]   != vrfy_cmap.red[i]   ||
            sh_fbcmap.green[i] != vrfy_cmap.green[i] ||
            sh_fbcmap.blue[i]  != vrfy_cmap.blue[i])
	  Error_Internal (SH_CMAP_FBIOPUTCMAP_FAILURE, "cg12_install_cmap: FBIOPUTCMAP failed.");
    }
#endif /*DEBUG*/

}

/****
 *
 * get_cmap(cmap,attr)
 *
 *****/
static int
get_cmap(cmap, attr)
     CMAP cmap;
     int attr;
{
    switch (attr) {
      case CMAP_IOCTL_INDEX:
	return ioctl_index(cmap) ;

      default:
	{
	  CLASS super;
	  super = Get_Class(Get_Obj(cmap, OBJ_CLASS), CLASS_SUPER);
	  return (int)Call_Class(super.type, super.id, CMAP_OP_Get)(cmap,attr);
	}
    }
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
 * 
 ****/
static
install_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	CONTEXT	sh_curs_ctx;
    FAST	Sgn32	x, y;
    RASTER	curs_ras, curs_e_ras;
    /*
     * wait until cursor is associated with a screen raster
     */
     if (!curs->CURS_RASTER)
 	return (NULL);
     else {
 	if (curs->CURS_RASTER->RAS_DEPTH != 1)
 	    Set_Raster(curs->CURS_RASTER,
 		       RAS_PLNGRP, OVERLAY_PG);
     }
    /*
     * if unable to determine backing store size requirements then error
     */
    if ((!curs->CURS_IMAGE_RASTER) || (!curs->CURS_MASK_RASTER))
      {
	  Error_Internal (SH_CURS_INIT_RAS,
			  "cg12_Install_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	  curs->CURS_RASTER = NULL;
	  return (NULL);
      }
    curs->curs_method = CURS_MPG;
    curs->curs_planegroups = MPG_BIT_ENCODED(OVERLAY_PG) |
      				MPG_BIT_ENCODED(OVERLAY_E_PG);
    curs->CURS_NEEDS_CUES = 1;
    /*
     * create working rasters if necessary. Make the cursor raster be associated
     with a COPY of the original screen raster because the screen will have it's
     planegroup switched from time to time.
     */
    curs_ras = priv(curs->CURS_RASTER->ras_screen)->curs_ras;
    curs_e_ras = priv(curs->CURS_RASTER->ras_screen)->curs_e_ras;
    if (!curs_ras) {
	curs_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(curs_ras);
	curs_e_ras = (RASTER) Copy_Raster(curs_ras);
	Use_Obj(curs_e_ras);
	Set_Raster(curs_ras, RAS_PLNGRP, OVERLAY_PG);
	Set_Raster(curs_e_ras, RAS_PLNGRP, OVERLAY_E_PG);
	
	Shape_Raster(curs_ras);
	Shape_Raster(curs_e_ras);

	priv(curs->CURS_RASTER->ras_screen)->curs_ras = curs_ras;
	priv(curs->CURS_RASTER->ras_screen)->curs_e_ras = curs_e_ras;
	
	if (!(curs_e_backing_ras = Create_Raster(RAS_MEMORY, NULL))) {
	    bad:
	    Error_Internal(SH_CURS_INIT_BACK_RAS,
			   "cg12_Install_Cursor: Can't create backing raster.");
	    curs->CURS_RASTER = NULL;
	    return (NULL);
	}
	Set_Raster(curs_e_backing_ras, RAS_DEPTH, 1);
	
	if (!(curs_e_ctx =
	      Create_Context(CTX_GENERIC, curs_e_ras))) {
	    goto bad;
	}
	
	/*
	 * create working image raster if necessary
	 */
	if (!curs_image_ras) {
	    if (!(curs_image_ras = Create_Raster(RAS_MEMORY, NULL))) {
		goto bad;
	    }
	    Set_Raster(curs_image_ras, RAS_DEPTH, 1);
	}
	
    }
    
    curs_ras->RAS_CURSOR_OVERLAP = 0;
    curs_e_ras->RAS_CURSOR_OVERLAP = 0;
    
    if (!curs->curs_backing_raster) {
	if (!(curs->curs_backing_raster =
	      Create_Raster(RAS_MEMORY, NULL))) {
	    goto bad;
	}
	Set_Raster(curs->curs_backing_raster, RAS_DEPTH, 1);
    } else {

	/* multi-headed may mean we get a cursor from another head */
	if (curs->CURS_RASTER->ras_depth_index !=
		curs->curs_backing_raster->ras_depth_index) {
	    Destroy_Raster(curs->curs_backing_raster);
	    if (!(curs->curs_backing_raster =
		  Create_Raster(RAS_MEMORY, NULL))) {
		Error_Internal(SH_CURS_INIT_BACK_RAS,
			       "Set_Cursor: Can't create backing raster.");
		curs->CURS_RASTER = NULL;
		return (NULL);
		/* OOM OK */
	    }
	    Set_Raster(curs->curs_backing_raster, RAS_DEPTH,
		       Get_Raster(curs->CURS_RASTER, RAS_DEPTH));
	}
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
    
    if ((curs_e_backing_ras->RAS_DIM.x != x) ||
	(curs_e_backing_ras->RAS_DIM.y != y))
      Set_Raster(curs_e_backing_ras, RAS_DIM, &curs->curs_dim);
    Shape_Raster(curs_e_backing_ras);
    if ((curs_image_ras->RAS_DIM.x != x) ||
	(curs_image_ras->RAS_DIM.y != y))
      Set_Raster(curs_image_ras, RAS_DIM, &curs->curs_dim);
    Shape_Raster(curs_image_ras);
    
    Set_Context(sh_curs_ctx, CTX_RASTER, curs_ras);
    
    /*
     *  logically AND Cursor image bits with enable bits and store in
     *  our working image raster.
     */
    /* Temproraily use the overlay enable context to create */
    /* The working raster */
    Set_Context(curs_e_ctx, CTX_RASTER, curs_image_ras);
    Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_SRC);
    Display_Raster(curs->CURS_MASK_RASTER, curs_e_ctx,
		   (SHAPE)NULL);
    Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_AND);
    Display_Raster(curs->CURS_IMAGE_RASTER, curs_e_ctx,
		   (SHAPE)NULL);
    Set_Context(curs_e_ctx, CTX_RASTER, curs_e_ras);
    Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_SRC);
    curs->curs_backing_is_valid = 0; /* invalidate backing */
    return (~0);
}

/****
 *
 * Remove_Cursor(curs)
 * This function restores the screen image where the cursor was
 * previously positioned thus removing the cursor.
 * 
 ****/
static void
remove_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	Unsgn8	sh_cursor_is_visible;
    extern	CONTEXT	sh_curs_ctx;
    extern	SHAPE	sh_shape_curs_temp;
    FAST	RASTER	dst_raster;
    FAST	Unsgn8	ras_cursor_overlap;
    SHAPE	shape;
    FAST	Sgn32	x, y;
    POINT_B2D p;
    FBATTR	save_attrs;
    CONTEXT	save_ctx;
    int save_plngrp;
    
    if (!sh_cursor_is_visible ||
	!curs->curs_backing_raster ||
	!curs->curs_backing_is_valid ||
	Get_Shape( &(curs->curs_clip_shape), SHAPE_EMPTY))
      return ;
    
    save_attrs = *FB_attrs;		/* save rendering attrs */
    save_plngrp = cg12_getpln();	/* should this be added to  attrs ? */ 
    save_ctx = FB_ctx;
    Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		Point_I2D(&p, curs->curs_prev_org.x, curs->curs_prev_org.y));
    dst_raster = sh_curs_ctx->CTX_RASTER;
    /*
     * save raster overlap status and disable possible recursive infinite loop
     */
    ras_cursor_overlap = dst_raster->RAS_CURSOR_OVERLAP;
    dst_raster->RAS_CURSOR_OVERLAP = 0;	
    
    if (! (Get_Shape(&(dst_raster->RAS_CLIP_AREA), SHAPE_EMPTY)))
      {
	  FB_disp = sh_curs_ctx->ctx_draw_disp&(FB_ROP_FIELD|FB_DRAW_PLANES);
	  FB_rop = sh_curs_ctx->CTX_ROP;
	  FB_plane_enable = (Unsgn32) sh_curs_ctx->CTX_PLANE_ENABLE;
	  switch(dst_raster->ras_depth_index)
	    {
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
	  x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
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
		  sh_shape_curs_temp->SHAPE_YMAX))
	    {
		sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
		
		FB_rnd_copy = *((RND_FUNC *)
				Get_Screen(dst_raster->ras_screen, SCR_COPY_FUN))
		  [FB_disp];
		Init_Planegroups(dst_raster);
		RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
			   curs->curs_backing_raster, &FB_pen);
		Init_Planegroups(Get_Context(curs_e_ctx,CTX_RASTER));
		RenderCopy(curs_e_ctx->CTX_RASTER, FB_attrs,
			   sh_shape_curs_temp, curs_e_backing_ras, &FB_pen);
	    }
	  else sh_shape_curs_temp->SHAPE_SIZE = 0;
      }
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attrs and clip */
    cg12_setpln(save_plngrp); /* restore original planegroup */
    dst_raster->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    sh_cursor_is_visible = 0;/* mark cursor as not visible */
}

/****
 *
 * Display_Cursor(curs)
 * This function prepares the cursor for rendering, if necessary, 
 * and displays the cursor at CURS_ORG.
 * 
 ****/
static void
display_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	Unsgn8	sh_cursor_is_visible;
    extern	SHAPE	sh_shape_curs_temp;
    extern	CONTEXT	sh_curs_ctx;
    extern	int	sh_FB_ROP_TRANS[];
    FAST	Sgn32	x, y;
    FAST	Unsgn8	ras_cursor_overlap;
    POINT_B2D p;
    FBATTR	save_attrs;
    CONTEXT	save_ctx;
    FAST	SHAPE	shape, cshape;
    RASTER	srcras, dstras;
    RASTER	curs_ras, curs_e_ras;
    int save_plngrp;
    
    save_attrs = *FB_attrs;		/* save rendering attrs */
    save_plngrp = cg12_getpln();	/* should this be added to  attrs ? */
    save_ctx = FB_ctx;
    Remove_Cursor(curs);

    curs_ras = priv(curs->CURS_RASTER->ras_screen)->curs_ras;
    curs_e_ras = priv(curs->CURS_RASTER->ras_screen)->curs_e_ras;

    /*
     * if cursor needs prepared, do it
     */
    if (!curs->curs_is_valid)
      {
	  if (!curs->CURS_RASTER)
	    {
		Error_Internal(SH_CURS_RND_RASTER,
			       "cg12_Display_Cursor: Cursor not associated with a screen raster.");
		return ;
	    }
	  if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER)
	    {
		Error_Internal(SH_CURS_RND_IMAGE,
			       "cg12_Display_Cursor:Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
		return ;
	    }
	  /*
	   * make sure image raster is visible
	   */
	  if (! Shape_Raster(curs->CURS_IMAGE_RASTER)) return ;
	  curs->curs_is_valid = ~0;	/* mark cursor valid */
      }
    
    x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
    y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
    Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
    shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
    cshape = &(curs->curs_clip_shape);
    Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
		shape->SHAPE_XMAX, shape->SHAPE_YMAX);
    shape = &(curs_ras->RAS_CLIP_AREA);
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
	|| (cshape->SHAPE_YMIN >= cshape->SHAPE_YMAX))
      {
	  cshape->SHAPE_SIZE = 0;
	  return;
      }
    else cshape->SHAPE_SIZE = SHAPE_RECT_SIZE;
    
    /*
     * record raster overlap status and disable possible recursive infinite loop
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
	!Get_Shape(&(dstras->RAS_CLIP_AREA), SHAPE_EMPTY))
      {
	  FB_col = APPLY_CMAP_1(dstras->RAS_CMAP, &(sh_curs_ctx->CTX_COLOR));
	  FB_bcol = APPLY_CMAP_1(dstras->RAS_CMAP, 
				 &(sh_curs_ctx->CTX_BACK_COLOR));
	  FB_rop = sh_curs_ctx->CTX_ROP;
	  FB_plane_enable = 255;
	  FB_disp = sh_curs_ctx->ctx_draw_disp & FB_ROP_FIELD;
	  x = sh_curs_ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	  y = sh_curs_ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
	  /*
	   * Get the clip shape of the destination raster (in screen space).
	   * This is just the bounding box of the raster (not the clip path).
	   */
	  FB_pen.x = x = fracti(dstras->RAS_ORG.x) - x;
	  FB_pen.y = y = fracti(dstras->RAS_ORG.y) - y;
	  x = floorfr(x);
	  y = floorfr(y);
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
		  sh_shape_curs_temp->SHAPE_YMAX))
	    {
		sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
		FB_rnd_copy = *((RND_FUNC *) Get_Screen(dstras->ras_screen,
							SCR_COPY_FUN)) [FB_disp];
		cg12_setpln(srcras->RAS_MPG->plane_group);
		RenderCopy(dstras, FB_attrs,
			   sh_shape_curs_temp, srcras, &FB_pen);
		
		/*
		 * also save overlay enable raster in overlay enable backing raster
		 */
		cg12_setpln((Get_Context(curs_e_ctx,CTX_RASTER))->RAS_MPG->plane_group);
		RenderCopy(curs_e_backing_ras, FB_attrs,
			   sh_shape_curs_temp, curs_e_ctx->CTX_RASTER,
			   &FB_pen);
	    }
	  else sh_shape_curs_temp->SHAPE_SIZE = 0;
      }
    
    curs->curs_backing_is_valid = ~0;/* mark backing raster valid */
    
    FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = ~0;
    
    /* clear out masked area. Note I assume that the image is smaller than
     * the mask
     */
    FB_bcol = 0;
    FB_fill_raster = curs->CURS_MASK_RASTER;
    if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0) {
	FB_rop = CTX_ROP_PAINT;
    } else {
	FB_rop = CTX_ROP_ERASE;
    }
    FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(curs_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    cg12_setpln(curs_ras->RAS_MPG->plane_group);
    RenderShape(curs_ras, FB_attrs, cshape);
    
    /* Punch hole in enable plane */
    FB_fill_raster = curs->CURS_MASK_RASTER;
    FB_bcol = 0;
    FB_rop = CTX_ROP_PAINT;
    FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
    
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(curs_e_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    cg12_setpln(curs_e_ras->RAS_MPG->plane_group);
    RenderShape(curs_e_ras, FB_attrs, cshape);

    /* Draw actual cursor */
    FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = ~0;
    FB_bcol = 0;
    FB_fill_raster = curs_image_ras; /* Use pre-trimmed raster */
    if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0) 
      {
	  FB_rop = CTX_ROP_ERASE;
	  FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
      }
    else
      {
	  FB_rop = CTX_ROP_PAINT;
	  FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
      }
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(curs_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    cg12_setpln(curs_ras->RAS_MPG->plane_group);
    RenderShape(curs_ras, FB_attrs, cshape);
    
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attributes */
    cg12_setpln(save_plngrp); /* restore original planegroup */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    sh_cursor_is_visible = ~0;	/* mark cursor as visible */
    curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
}

#endif	/* SH_NO_CURSOR */
/****
 *
 * set_ct_widlut(ct, mpg)
 *
 * Sets the wid lut according to the properties of the ct
 *
 ****/
static void
set_ct_widlut(ct,mpg)
    CT ct;
    MPG mpg;
{
    /* We make the assumption that this will NEVER be called with other
       than an 8 bit window */
    assert(mpg->visual_index == VIS_8_BIT);

  wid_list.wl_count = 1;
  wid_item[0].wi_attrs = (1<<CG12_WID_ENABLE_2) |
    (1<<CG12_WID_8_BIT) | (1<<CG12_WID_ALT_CMAP); 
  wid_item[0].wi_values[CG12_WID_8_BIT] = CG12_WID_8_ON;
  wid_item[0].wi_values[CG12_WID_ENABLE_2] = 0;
  wid_item[0].wi_values[CG12_WID_ALT_CMAP] =
    ct->CT_HW_CMAP ? CG12_WID_ALT_ON : 0;
  wid_item[0].wi_index = Get_Wid(mpg->wid,WID_VALUE);
  wid_item[0].wi_type = 0;
  ioctl(Get_Screen(ct->CT_screen,SCR_DEV_FD),
	FBIO_WID_PUT,&wid_list);
}

/****
 *
 * set_ct(ct,attr,val)
 *
 * Specialized to go through the wids and set the widluts to use the
 * hardware cmap
 *
 *****/
static void
set_ct(ct, attr, value)
     CT ct;
     int attr;
     int value;
{

    CT_LIST 	list;
    CT_NODE 	node;
    MPG		mpg;
    
    switch (attr) {
      case CT_HW_CMAP:
	/* This code may be specialized by an implementation that allocates
	   cmaps through the driver.*/
	
	ct->CT_HW_CMAP = value;
	/* Go through all rasters that share wids
	   and do one operation per flavor */

	for (list=ct->CT_share; list != NULL; list = list->next) {
	    if (list->list) {
		mpg = Get_Raster(list->list->ras, RAS_MPG);
		if (ct->CT_VINDEX == VIS_8_BIT) set_ct_widlut(ct,mpg);
		for(node = list->list; node != NULL; node = node->next) {
#ifdef DEBUG
	    	    MPG nodempg = Get_Raster(node->ras, RAS_MPG);
		    if (nodempg->wid != mpg->wid)
			assert(0);
#endif /*DEBUG*/
		    node->ras->RAS_CMAP =
		      node->ras->ras_screen->SCR_CMAPS[value];
		}
	    }
	}

	/* Now do all the unique wid folks */
	for (node=ct->CT_unique; node != NULL; node = node->next) {
	    mpg = Get_Raster(node->ras, RAS_MPG);
	    if (ct->CT_VINDEX == VIS_8_BIT) set_ct_widlut(ct,mpg);
	    node->ras->RAS_CMAP =
	      node->ras->ras_screen->SCR_CMAPS[value];
	}
	break;

      default:
	Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Set)(ct,attr,value);
	break;
    }
}

/****
 *
 * Bind_Raster_Ct
 *
 ****/
static int
bind_raster_ct(ct,ras,cv)
    CT ct;
    RASTER ras;
    void *cv;
{
    MPG		mpg = Get_Raster(ras, RAS_MPG);
    
    switch (mpg->visual_index) {
      case VIS_24_BIT:
	if ( !mpg->wid || !Get_Wid(mpg->wid,WID_UNIQUE) )
	Assign_Obj(&mpg->wid, priv(ras->ras_screen)->wid_24);
	break;
      case VIS_OVERLAY:
	if (!priv(ras->ras_screen)->use_1bit)
	  Assign_Obj(&mpg->wid, priv(ras->ras_screen)->wid_4);
	break;
    }

#ifdef CT_OVERLOAD_DISABLE
    /*
    ** If MHC is disabled (wid_8 == NULL), the generic bind_raster_ct
    ** won't assign the wid for the first non-unique 8-bit raster,
    ** so we must do it here.
    */
    if (mpg->visual_index == VIS_8_BIT && 
        priv(ras->ras_screen)->wid_8) {
        if (!mpg->wid || !Get_Wid(mpg->wid,WID_UNIQUE)) {
	    Assign_Obj(&mpg->wid, priv(ras->ras_screen)->wid_8);

	    /* init wid entry ct's current hw cmap */
	    set_ct_widlut(ct, mpg); 

	    ras->RAS_CMAP = ras->ras_screen->SCR_CMAPS[Get_Ct(ct, CT_HW_CMAP)];
	}
    }
#endif CT_OVERLOAD_DISABLE

    return 
      (int)Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Bind_Raster)(ct,ras,cv);
}
/***
 *
 * Alloc_wid/Free_wid
 *
 * WID operators specialized for cg12
 *
 ****/

static int
alloc_wid(wid, count)
    WID wid;
    int count;
{
#ifdef USE_IOCTL_WID
    int fd= Get_Screen(wid->wid_screen, SCR_DEV_FD);
    struct fb_wid_alloc walloc;
    int rval;
	
    walloc.wa_type = FB_WID_DBL_24;
    walloc.wa_index = 0;
    walloc.wa_count = count;
    rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);

    if (rval == -1) {
	wid->WID_VALUE = NO_WID;
    } else {
	wid->WID_VALUE = walloc.wa_index;
	wid->WID_NUMBER = count;
    }
    return wid->WID_VALUE != NO_WID;
#else
    return (int)
      Call_Class(SCR_DEV_GENERIC, CLASS_WID, WID_OP_Alloc)(wid, count);
#endif /*USE_IOCTL_WID */
}


static void
free_wid(wid)
    WID wid;
{
#ifdef USE_IOCTL_WID
    struct fb_wid_alloc walloc;
    int fd, rval;

    fd = Get_Screen(wid->wid_screen, SCR_DEV_FD); 

    walloc.wa_type = FB_WID_DBL_24;
    walloc.wa_index = Get_Wid(wid,WID_VALUE);
    walloc.wa_count = Get_Wid(wid,WID_NUMBER);
    rval = ioctl(fd, FBIO_WID_FREE, &walloc);

#ifdef DEBUG
    if (rval < 0) {
	fprintf(stderr,"cg12 free_wid: ioctl failed,wid= %d, count= %d\n", 
		Get_Wid(wid,WID_VALUE),
		Get_Wid(wid,WID_NUMBER));
    }
#endif /*DEBUG*/	
    if (Get_Wid(wid,WID_PLANE_GROUP) == COLOR8_PG) {
	PER_VISUAL_INFO	dv;
	VISUAL_INFO 	vinfo;
	vinfo = Get_Screen(wid->wid_screen,SCR_VISUAL_INFO);
	dv = &vinfo->vinfo[VIS_8_BIT];
	if ((dv->overload_count > 0) && dv->lri) Release_Overload_Ct(dv->lri);
    }
    return;
#else
    Call_Class(SCR_DEV_GENERIC, CLASS_WID, WID_OP_Free)(wid);
#endif /*USE_IOCTL_WID*/
}


/****
 *
 * Init_Device_Raster(ras, startup)
 * Initialize/Cleanup the CG12 raster device.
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

    /* REMINDDDJ: For now, don't do anything on startup */
    if (startup)
        return (1);

    orig_pg = Get_Raster(scrras, RAS_PLNGRP);
    Set_Context(sh_curs_ctx, CTX_RASTER, scrras);

    /* Set the cursor plane to white in case it's the boot monitor */
    Set_Raster(scrras, RAS_PLNGRP, OVERLAY_PG);
    Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
    Clear_Context(sh_curs_ctx);

    /*
    ** Set the cursor enable plane, in case this is the boot
    ** monitor.  
    */
    Set_Raster(scrras, RAS_PLNGRP, OVERLAY_E_PG);
    Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 1));
    Clear_Context(sh_curs_ctx);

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
 *		1 on success
 *		0 on failure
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


/****
 *
 * Dispatch functions for RASTER operations
 *
 ****/
CLASS_OPER  ops_raster_cg12[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,     	/* destroy */
    NULL,		 		/* init */
    (CLASS_OPER) get_raster,          	/* get */
    (CLASS_OPER) set_raster,    	/* set */
    NULL,                       	/* print */
    (CLASS_OPER) read_raster,          	/* read */
    (CLASS_OPER) write_raster,         	/* write */
    (CLASS_OPER) display_raster,       	/* display */
    NULL,                       	/* store */
    NULL,                       	/* attach */
    (CLASS_OPER) path_raster,         	/* path */
    NULL,                       	/* color */
    (CLASS_OPER) clear_raster,          /* clear */
    (CLASS_OPER) dispatch_raster,     	/* dispatch */
    (CLASS_OPER) glyph_raster,     	/* glyph */
    (CLASS_OPER) image_raster,     	/* image */
    (CLASS_OPER) points_raster,		/* dc plot points */
    NULL,			     	/* clip */
    (CLASS_OPER) shape_raster,	     	/* shape */
    (CLASS_OPER) vectors_raster,     	/* vectors */
    NULL,     				/* copy */
    (CLASS_OPER) grab_raster,		/* op_grab */
    (CLASS_OPER) init_device_raster,	/* init device */
};

/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
CLASS_OPER  ops_cmap_cg12[CMAP_OPERS] = {
    NULL,  			/* destroy */
    (CLASS_OPER) init_cmap,     /* init */
    (CLASS_OPER) get_cmap,	/* get */
    NULL,                       /* set */
    NULL,                       /* print */
    (CLASS_OPER) install_cmap,	/* install */
    NULL,			/* remove */
    NULL,			/* read */
    (CLASS_OPER) write_cmap,	/* write */
};

/****
 *
 * Dispatch functions for SCREEN operations
 *
 ****/

CLASS_OPER  ops_screen_cg12[SCR_OPERS] = {
    (CLASS_OPER) destroy_screen,	/* destroy */
    NULL,                       	/* init */
    (CLASS_OPER) get_screen,
    (CLASS_OPER) set_screen,
    NULL,				/* print */
    (CLASS_OPER) attach_screen,		/* attach */
    NULL,				/* close */
    NULL,				/* copy  */
};


extern int sh_mem1_updatecolors_cursor();

/****
 *
 * Dispatch functions CURSOR operations
 *
 ****/
static CLASS_OPER ops_cursor_cg12[CURS_OPERS] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,                      	/* get */
    NULL,                      	/* set */
#ifndef SH_NO_CURSOR
    (CLASS_OPER) install_cursor,
    (CLASS_OPER) remove_cursor,
    (CLASS_OPER) display_cursor,
    (CLASS_OPER) sh_mem1_updatecolors_cursor,
#endif  /* SH_NO_CURSOR */
};

/****
 *
 * Dispatch functions CT operations
 *
 ****/
	
static CLASS_OPER ops_ct_cg12[CT_OPERS] = {
    (CLASS_OPER)	NULL,		/* destroy */
    (CLASS_OPER)	NULL,		/* init */
    (CLASS_OPER)	NULL,		/* get */
    (CLASS_OPER)	set_ct,		/* set */
    (CLASS_OPER)	NULL,		/* print */
    (CLASS_OPER)	NULL,		/* install */
    (CLASS_OPER)	NULL,		/* uninstall */
    (CLASS_OPER)	NULL,		/* load */
    (CLASS_OPER)	bind_raster_ct,	/* bind_raster */
    (CLASS_OPER)	NULL		/* unbind */
  };

static CLASS_OPER ops_wid_cg12[WID_OPERS] = {
    (CLASS_OPER)	NULL,		/* destroy */
    (CLASS_OPER)	alloc_wid,	/* install */
    (CLASS_OPER)	free_wid,	/* uninstall */
  };

#ifdef DEBUG
Unsgn8
cg12_peek_wid(ras, x, y)
    RASTER ras;
    int x,y;
{

    MPG mpg = Get_Raster(ras, RAS_MPG);
    int old_pg = mpg->plane_group;
    Unsgn8 *value;
    SCREEN scr;

    Set_Raster(ras, RAS_PLNGRP, WID_PG);
    cg12_setpln(WID_PG);			/* to set up host access regs */
    scr = ras->ras_screen;
    value =  scr->SCR_RAS_START + y * scr->SCR_LINEBYTES + x;
    Set_Raster(ras, RAS_PLNGRP, old_pg);
    return *value;
}
#endif /*DEBUG*/

#endif /*SH_NO_CG12*/
