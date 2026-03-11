#ifndef lint
  static char sccsid[] = "@(#)cg4MpgRas.c	1.20 91/06/24 SMI";
#endif

/****************
  
  Multiple Plane Group implementation of CG4.
  
  ****************/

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
#include <memory.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>
#include <sun/fbio.h>
#include <sys/file.h>
#include <pixrect/pixrect_hs.h>
#include <pixrect/memreg.h>

/*
 * The only files Shapes needs below are cms.h and win_ioctl.h.  All the
 * others are needed for those two files to have all their needs defined.
 */
#include <sys/time.h>
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>

#include "sh_win_grab.h"
/* Round value up to specified granularity -- gran must be a power of two */
#define	roundup(val, gran)	((val) + (gran) - 1 & ~((gran) - 1))


#ifndef	SH_NO_CURSOR

enum {
    VIS_1_BIT=0,
    VIS_8_BIT};

static	RASTER	cg4_ovl_ras = NULL;
static	RASTER	cg4_ove_ras = NULL;
static	RASTER	cg4_ove_backing_ras = NULL;
static  RASTER  cg4_image_raster = NULL; /* Already clipped to mask */
static	CONTEXT	cg4_curs_ove_ctx = NULL;

#endif	/* SH_NO_CURSOR */

#define NUM_VISUALS	2	/* number of visual types exported */

#define NUM_PGS 	3	/* number of plane groups */

enum {
    OVERLAY_ENABLE_PG=0,
    OVERLAY_PG,
    COLOR_PG,
};

#define DEFAULT_PG  COLOR_PG

local	CLASS_OPER ops_raster_cg4[];
local	CLASS_OPER ops_cursor_cg4[];
local	CLASS_OPER ops_cmap_cg4[];
local 	CLASS_OPER ops_screen_cg4[];

static struct mpg_info overlay_info, color_info;

static
cg4_init_planegroup_lists()
{
    /* Monochrome windows */
    mpg_insert_planegroup(&overlay_info, OVERLAY_PG, MPG_DRAWABLE, 0,
			  MPG_NOP, 0);

    mpg_insert_planegroup(&overlay_info, OVERLAY_ENABLE_PG, MPG_ENABLE, 0, 
			  MPG_FILL, 1);
    /* The color planegroup is here for children windows */
    mpg_insert_planegroup(&overlay_info, COLOR_PG, MPG_UNKNOWN, 0, 
			  MPG_NOP, 0);

    /* color windows */
    mpg_insert_planegroup(&color_info, COLOR_PG, MPG_DRAWABLE, 0, 
			  MPG_NOP, 0);
    mpg_insert_planegroup(&color_info, OVERLAY_ENABLE_PG, MPG_ENABLE, 0,
			  MPG_FILL, 0);
    /* The mono planegroup is here for children windows */
    mpg_insert_planegroup(&color_info, OVERLAY_PG, MPG_UNKNOWN, 0, 
			  MPG_NOP, 0);
}

SCREEN
sh_init_cg4_mpg(scr)
    FAST SCREEN scr;		/* INP SCREEN object to initialize */
{
    int bytes;
    static	CLASS_DEF class_cg4[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, ops_screen_cg4 },		/* SCREEN */
	{ CLASS_SRAS, ops_raster_cg4 },	/* RASTER */
	{ 0, ops_cmap_cg4 },		/* CMAP */
	{ 0, ops_cursor_cg4 },		/* CURSOR */
    };
    
    static struct visual_info cg4_vi = {
	{1152, 900},		/* scrsize_pix */
	{352 , 275},		/* scrsize_mm  */
	{0,0},			/* cursor_best_size */
	{0,0},			/* stipple_best_size */
	{0,0},			/* tile_best_size */
	NULL,			/* colormane_path */
	VIS_8_BIT,		/* preferred visual */
	SUNVIEW_INPUT_AND_APPS,	/* sv_support_level */
	2			/* nvinfo */
      };
    static struct per_visual_info static_vi[2] = {
	{
	    1,					/* number_hwcmaps */
	    1,					/* visual_depth */
	    1,					/* bits_per_pixel */
	    0,					/* dynamic*/
	    0,					/* direct */
	    0,0,0,				/* Masks */
	    0,0,0,				/* Offsets */
	    1,					/* bits per rgb */
	    2,					/* colormap entries */
	    2,					/* nplanes */
	    0,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    1,					/* All-Planes Member */
	},
	{
	    1,					/* number_hwcmaps */
	    8,					/* visual_depth */
	    8,					/* bits_per_pixel */
	    1,					/* dynamic*/
	    0, 			 	        /* direct */
	    0,0,0,				/* Masks */
	    0,0,0,				/* Offsets */
	    8,					/* bits per rgb */
	    256,				/* colormap entries */
	    8,					/* nplanes */
	    0,					/* number of buffers */
	    1,					/* Allowable default */
	    1,					/* Exported */
	    1,					/* All-Planes Member */
	  }};

    VISUAL_INFO vi;

#ifndef	ADD_OOM_CHECKS
    vi = (VISUAL_INFO) malloc(sizeof(struct visual_info));
#else
    if (!(vi = (VISUAL_INFO) malloc(sizeof(struct visual_info))))
      goto bad;
#endif	ADD_OOM_CHECKS
    *vi = cg4_vi;

    vi->vinfo = (PER_VISUAL_INFO)
      malloc(sizeof(struct per_visual_info) * NUM_PGS);
    bzero(vi->vinfo,sizeof(struct per_visual_info) * NUM_PGS);
    bcopy(static_vi,vi->vinfo,sizeof(struct per_visual_info) * NUM_PGS);
    
    if (!sh_class_type[SCR_DEV_CG4] && 
	!NewType_Class(SCR_DEV_CG4, SCR_DEV_MEM8, class_cg4, 5)) {
	bad:	   close(scr->SCR_DEV_FD);
	  Destroy_Obj(scr);
	  return (NULL);	/* OOM OK */
      } 
    
    scr->SCR_VISUAL_INFO = vi;
    scr->SCR_PSCREENS = (SCREEN*)malloc(NUM_PGS*sizeof(SCREEN));
    scr->SCR_PSCREENS[OVERLAY_ENABLE_PG] =  NULL;
    scr->SCR_PSCREENS[OVERLAY_PG] =  NULL;
    scr->SCR_PSCREENS[COLOR_PG] = NULL;
    scr->SCR_PSCREENS[DEFAULT_PG] = scr;
    scr->SCR_PHYS_DEV = SCR_DEV_CG4;
    scr->SCR_VIRT_DEV = SCR_DEV_CG4;
    init_cg4_screen(scr,DEFAULT_PG);
    cg4_init_planegroup_lists();
    {
	/* Initialize the monochrome colormap only once
	   (it's considered static)  */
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
    Set_Obj(scr, OBJ_FLAGS, OBJ_NOKILL);
    return scr;
}

extern	unsigned char *sh_fb_mmap(); /* memory map framebuffer */

static 
init_mono_scr(scr,mapofs)
    SCREEN 	scr;
    Unsgn32	mapofs;		/* INP memory map offset */
{
    Unsgn32	bytes, pagesize;
    
    pagesize = getpagesize();
    scr->SCR_DEPTH = 1;
    scr->SCR_VINDEX = VIS_1_BIT;    
    scr->SCR_MAX_PLANE_MASK = 1;
    scr->scr_depth_index = RAS_DEPTH_1;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_STROKE_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_DASH_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_COPY_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = ((scr->SCR_WIDTH + 15) >> 3) & ~1;
    scr->SCR_CMAP_SIZE = 2;
    bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
    if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes,
					  scr->SCR_DEV_FD, mapofs * bytes))) {
	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
    }
    
}

static 
init_color_scr(scr)
    FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
{
    
    Unsgn32	bytes, pagesize, ofs;
    
    pagesize = getpagesize();
    scr->SCR_DEPTH = 8;
    scr->SCR_VINDEX = VIS_8_BIT;    
    scr->SCR_MAX_PLANE_MASK = 255;
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
    scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_DASH_FUN;
    scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
    scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
    scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_GLYPH_FUN;
    scr->SCR_LINEBYTES = scr->SCR_WIDTH;
    scr->SCR_CMAP_SIZE = 256;

    ofs  =  2 * roundup((((scr->SCR_LINEBYTES + 15) >> 3) &~ 1) *
			scr->SCR_HEIGHT, pagesize);
    bytes = roundup(((scr->SCR_LINEBYTES + 1) & ~1) *
		    scr->SCR_HEIGHT, pagesize);
    if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes, scr->SCR_DEV_FD, ofs))) {
	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
    }
}

static
init_cg4_screen(screen,type)
    SCREEN screen;
    int type;
{
    switch (type) {
      case OVERLAY_ENABLE_PG:
	init_mono_scr(screen,1);
	break;
      case OVERLAY_PG:
	init_mono_scr(screen,0);
	break;
      case COLOR_PG:
	init_color_scr(screen);
	break;
	default:
	/* An illegal planegroup value */
	return;
    }
}
static RASTER
init_raster(ras, type, name)
/*    --needs--			 */
FAST	RASTER		ras;
RAS_type	type;
char		*name;
{
    FAST MPG mpg;
    /* standard initialization is already called */
    /* Now do mpg initialization */
    mpg =  ras->RAS_MPG = (MPG)malloc(sizeof(struct sh_mpg));
#ifdef	ADD_OOM_CHECKS
    if (!mpg) return(NULL);
#endif	ADD_OOM_CHECKS
    memset(mpg,0,sizeof(struct sh_mpg));
    mpg->plane_group = NO_PLANE_GROUP; 		/* An initial known state */
    return ras;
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
        if ((attr == RAS_ANTI_ALIAS_SCALE) && (ras->RAS_DEPTH == 8))
		 return RAS_AA_SCALE;
	return(0);
}

static void
set_raster(ras, attr, value)
    RASTER      ras;
    RAS_attr    attr;
    int         value;
{
    switch (attr) {
      case RAS_PLNGRP:
	{
	    SCREEN      screen, newscreen;
	    FAST MPG mpg = Get_Raster(ras, RAS_MPG);
	    FAST struct mpg_info *mpgi = (struct mpg_info*)mpg->mpg_info;
	    
	    screen = ras->ras_screen;
	    /* Don't do more harm than good */
	    if (mpg->plane_group == value) return; 

	    /* Store physical planegroups. On CG4 it is simply planegroup bit */
	    /* encoded.  On devices with virtual and composite
	       planes it is more complex */
	    mpg->phys_planegroups = 1 << value;
	    
	    newscreen = screen->SCR_PSCREENS[value] ;
	    if (!newscreen) {
		newscreen =  screen->SCR_PSCREENS[value] = Copy_Screen(screen);
		init_cg4_screen(newscreen,value);
		newscreen->SCR_CMAPS = NULL;
		/* REMINDDDJ: currently not checking error status */
		(void)Create_Screen_Cmaps(newscreen);
	    }
	    ras->ras_screen = newscreen; /* switched */
	    screen = newscreen;
	    mpg->plane_group = value;
	    ras->RAS_DEPTH = screen->SCR_DEPTH;
	    ras->RAS_LINEBYTES = screen->SCR_LINEBYTES;
	    ras->RAS_DATA = screen->SCR_RAS_START;
	    ras->ras_depth_index = screen->scr_depth_index;
	    ras->RAS_CMAP =
	      screen->SCR_CMAPS[mpg->ct ? mpg->ct->CT_HW_CMAP : 0];
	    Set_Obj(ras, OBJ_CLASS_TYPE, Get_Screen(screen, SCR_VIRT_DEV));
	}
	
	break;

	/* Set the raster's visual index, and update related structures. */

	case RAS_VISUAL_INDEX: /* prefered call, has symmetric "get_raster" */  
	case RAS_VISUAL_INFO:  /* non-symmetric call, but still in use. */
	{
	    FAST MPG mpg = Get_Raster(ras, RAS_MPG);
	    struct mpg_info *mpgi;
	    VISUAL_INFO vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);
	    if (!mpg) {
	        init_raster(ras, Get_Raster(ras,RAS_TYPE),"");
		mpg = Get_Raster(ras,RAS_MPG);
	    }
	    if (value >= 0 && value < vi->nvinfo) {
		mpg->visual_index = value;
		ras->RAS_DEPTH = vi->vinfo[value].visual_depth;
		switch (value) {
		  case VIS_1_BIT:
		    mpg->mpg_info = (char*)&overlay_info;
		    break;
		  case VIS_8_BIT:
		    mpg->mpg_info = (char*)&color_info;
		    break;
		}

		mpgi = (struct mpg_info *) mpg->mpg_info;
		
		if (mpg->plane_group == NO_PLANE_GROUP) {
		    /* This is the first call after initialization. We are in a
		       known state but don't realize it. */
		    mpg->plane_group = mpgi->mpg_drawing_planegroup;
		} else 
		  Set_Raster(ras,RAS_PLNGRP, mpgi->mpg_drawing_planegroup);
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

static void
set_screen(scr, attr, value)
    FAST SCREEN scr;
    RAS_attr    attr;
    int         value;
{
}

static int
get_screen(scr, attr)
    FAST SCREEN scr;
    RAS_attr    attr;
{
    switch (attr) {
	default:
	return(int)Call_Class(SCR_DEV_GENERIC, CLASS_SCR, SCR_OP_Get)
	  (scr, attr);
    }
}

static void
destroy_screen(scr)
    FAST   SCREEN scr;
{
    
    /* Before doing the normal destroy operations. First get rid of Other
       non-referenced screens. If all are non-refereced then dump the array.
       */
    return;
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
install_cmap(cmap)
/*    --needs--			 */
CMAP	cmap;    
{
/*    --uses--			 */
    struct	fbcmap sh_fbcmap;
    struct	cmschange	cmschange;
    SCREEN	scr = cmap->cmap_screen;
    int		rtrnval;


    if (cmap->cmap_vindex != VIS_8_BIT) 
	return;

    if (Get_Screen(scr, SCR_WIN_FD) == -1) {		
	sh_fbcmap.index = 0 | PIX_GROUP(PIXPG_8BIT_COLOR);
    } else {
	/* Only share with Sunview, the 8 bit cmap */
	cmschange.cc_map.cm_red = NULL; /* get existing cmap */
	cmschange.cc_map.cm_green = NULL;
	cmschange.cc_map.cm_blue = NULL;
	ioctl(Get_Screen(scr, SCR_WIN_FD), WINGETCMS, &cmschange);
	cmschange.cc_cms.cms_addr = 0;
	if (cmschange.cc_cms.cms_name[0] == 0) /* set cmap name */
	  strcpy(cmschange.cc_cms.cms_name, "cg4cmap"); 
	cmschange.cc_cms.cms_size = cmap->CMAP_SIZE;
	cmschange.cc_map.cm_red = (Unsgn8 *)cmap->cmap_data;
	cmschange.cc_map.cm_green = ((Unsgn8 *)cmap->cmap_data)
	  				+ cmap->CMAP_SIZE;
	cmschange.cc_map.cm_blue = ((Unsgn8 *)cmap->cmap_data)
	  				+  2 * cmap->CMAP_SIZE;
	sh_adjustcmapseg (&cmschange);
	rtrnval = ioctl(Get_Screen(scr, SCR_WIN_FD),WINSETCMS, &cmschange);
    }

    if (Get_Screen(scr, SCR_WIN_FD) == -1) {		
	sh_fbcmap.count = cmap->CMAP_SIZE;
	sh_fbcmap.red = ((Unsgn8 *)cmap->cmap_data);
	sh_fbcmap.green = ((Unsgn8 *)cmap->cmap_data) + cmap->CMAP_SIZE;
	sh_fbcmap.blue = ((Unsgn8 *)cmap->cmap_data) + 2 * cmap->CMAP_SIZE;
	ioctl(Get_Screen(scr, SCR_DEV_FD),FBIOPUTCMAP, &sh_fbcmap);
    }
}

CLASS_OPER ops_raster_cg4[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,     	/* destroy */
    (CLASS_OPER) init_raster, 		/* init */
    (CLASS_OPER) get_raster, 	      	/* get */
    (CLASS_OPER) set_raster,    	/* set */
    NULL,                       	/* print */
    NULL,		          	/* read */
    NULL,		         	/* write */
    NULL,			       	/* display */
    NULL,                       	/* store */
    NULL,                       	/* attach */
    NULL,		         	/* path */
    NULL,                       	/* color */
    NULL,			          /* clear */
    NULL,			     	/* dispatch */
    NULL,			     	/* glyph */
    NULL,			     	/* image */
    NULL,			     	/* dc plot points */
    NULL,			     	/* clip */
    NULL,			     	/* shape */
    NULL,			     	/* vectors */
    NULL,     				/* copy */
  };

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
    /*
     * wait until cursor is associated with a screen raster
     */
    if (!curs->CURS_RASTER) return (NULL);
    /*
     * if unable to determine backing store size requirements then error
     */
    if ((!curs->CURS_IMAGE_RASTER) || (!curs->CURS_MASK_RASTER))
      {
	  Error_Internal(SH_CURS_INIT_RAS,
			 "Set_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	  curs->CURS_RASTER = NULL;
	  return (NULL);
      }
    
    
    curs->curs_method = CURS_MPG;
    curs->curs_planegroups = (1 << OVERLAY_PG) |  (1 << OVERLAY_ENABLE_PG);
    curs->CURS_NEEDS_CUES = 1;
    /*
     * create working rasters if necessary. Make the cursor raster be associated
     with a COPY of the original screen raster because the screen will have it's
     planegroup switched from time to time.
     */
    if (!cg4_ovl_ras) {
	cg4_ovl_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(cg4_ovl_ras);
	cg4_ove_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(cg4_ove_ras);
	Set_Raster(cg4_ovl_ras, RAS_PLNGRP, OVERLAY_PG);
	Set_Raster(cg4_ove_ras, RAS_PLNGRP, OVERLAY_ENABLE_PG);
	
	Shape_Raster(cg4_ovl_ras);
	Shape_Raster(cg4_ove_ras);
	
	if (!(cg4_ove_backing_ras = Create_Raster(RAS_MEMORY, NULL))) {
	    bad:
	    Error_Internal(SH_CURS_INIT_BACK_RAS,
			   "Set_Cursor: Can't create backing raster.");
	    curs->CURS_RASTER = NULL;
	    return (NULL);
	}
	Set_Raster(cg4_ove_backing_ras, RAS_DEPTH, 1);
	
	if (!(cg4_curs_ove_ctx =
	      Create_Context(CTX_GENERIC, cg4_ove_ras))) {
	    goto bad;
	}
	
	/*
	 * create working image raster if necessary
	 */
	if (!cg4_image_raster) {
	    if (!(cg4_image_raster = Create_Raster(RAS_MEMORY, NULL))) {
		goto bad;
	    }
	    Set_Raster(cg4_image_raster, RAS_DEPTH, 1);
	}
	
    }
    
    cg4_ovl_ras->RAS_CURSOR_OVERLAP = 0;
    cg4_ove_ras->RAS_CURSOR_OVERLAP = 0;
    
    if (!curs->curs_backing_raster) {
	if (!(curs->curs_backing_raster =
	      Create_Raster(RAS_MEMORY, NULL))) {
	    goto bad;
	}
	Set_Raster(curs->curs_backing_raster, RAS_DEPTH, 1);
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
    
    if ((cg4_ove_backing_ras->RAS_DIM.x != x) ||
	(cg4_ove_backing_ras->RAS_DIM.y != y))
      Set_Raster(cg4_ove_backing_ras, RAS_DIM, &curs->curs_dim);
    Shape_Raster(cg4_ove_backing_ras);
    if ((cg4_image_raster->RAS_DIM.x != x) ||
	(cg4_image_raster->RAS_DIM.y != y))
      Set_Raster(cg4_image_raster, RAS_DIM, &curs->curs_dim);
    Shape_Raster(cg4_image_raster);
    
    Set_Context(sh_curs_ctx, CTX_RASTER, cg4_ovl_ras);
    
    /*
     *  logically AND Cursor image bits with enable bits and store in
     *  our working image raster.
     */
    /* Temproraily use the overlay enable context to create */
    /* The working raster */
    Set_Context(cg4_curs_ove_ctx, CTX_RASTER, cg4_image_raster);
    Set_Context(cg4_curs_ove_ctx, CTX_ROP, CTX_ROP_SRC);
    Display_Raster(curs->CURS_MASK_RASTER, cg4_curs_ove_ctx,
		   (SHAPE)NULL);
    Set_Context(cg4_curs_ove_ctx, CTX_ROP, CTX_ROP_AND);
    Display_Raster(curs->CURS_IMAGE_RASTER, cg4_curs_ove_ctx,
		   (SHAPE)NULL);
    
    Set_Context(cg4_curs_ove_ctx, CTX_RASTER, cg4_ove_ras);
    Set_Context(cg4_curs_ove_ctx, CTX_ROP, CTX_ROP_SRC);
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
static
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
    
    if (!sh_cursor_is_visible ||
	!curs->curs_backing_raster ||
	!curs->curs_backing_is_valid ||
	Get_Shape( &(curs->curs_clip_shape), SHAPE_EMPTY))
      return (NULL);
    
    save_attrs = *FB_attrs;		/* save rendering attrs */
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
	  FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.b.x + 
	    fracti(dst_raster->RAS_ORG.x);
	  FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.b.y + 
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
		RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
			   curs->curs_backing_raster, &FB_pen);
		
		RenderCopy(cg4_curs_ove_ctx->CTX_RASTER, FB_attrs,
			   sh_shape_curs_temp, cg4_ove_backing_ras, &FB_pen);
	    }
	  else sh_shape_curs_temp->SHAPE_SIZE = 0;
      }
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;		/* restore rendering attrs and clip */
    dst_raster->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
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
    
    
    save_attrs = *FB_attrs;		/* save rendering attrs */
    save_ctx = FB_ctx;
    Remove_Cursor(curs);
    /*
     * if cursor needs prepared, do it
     */
    if (!curs->curs_is_valid)
      {
	  if (!curs->CURS_RASTER)
	    {
		Error_Internal(SH_CURS_RND_RASTER,
			       "Render_Cursor: Cursor not associated with a screen raster.");
		return (NULL);
	    }
	  if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER)
	    {
		Error_Internal(SH_CURS_RND_IMAGE,
			       "Render_Cursor:Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
		return (NULL);
	    }
	  /*
	   * make sure image raster is visible
	   */
	  if (! Shape_Raster(curs->CURS_IMAGE_RASTER)) return NULL;
	  curs->curs_is_valid = ~0;	/* mark cursor valid */
      }
    
    x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
    y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
    Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
    shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
    cshape = &(curs->curs_clip_shape);
    Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
		shape->SHAPE_XMAX, shape->SHAPE_YMAX);
    shape = &(cg4_ovl_ras->RAS_CLIP_AREA);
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
	  x = sh_curs_ctx->CTX_RASTER_PEN.b.x + fracti(srcras->RAS_ORG.x);
	  y = sh_curs_ctx->CTX_RASTER_PEN.b.y + fracti(srcras->RAS_ORG.y);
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
		RenderCopy(dstras, FB_attrs,
			   sh_shape_curs_temp, srcras, &FB_pen);
		
		/*
		 * also save overlay enable raster in overlay enable backing raster
		 */
		RenderCopy(cg4_ove_backing_ras, FB_attrs,
			   sh_shape_curs_temp, cg4_curs_ove_ctx->CTX_RASTER,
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
		    Get_Screen(cg4_ovl_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    RenderShape(cg4_ovl_ras, FB_attrs, cshape);
    
    /* Draw actual cursor */
    FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = ~0;
    FB_bcol = 0;
    FB_fill_raster = cg4_image_raster; /* Use pre-trimmed raster */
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
		    Get_Screen(cg4_ovl_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    RenderShape(cg4_ovl_ras, FB_attrs, cshape);
    
    /* Punch hole in enable plane */
    FB_fill_raster = curs->CURS_MASK_RASTER;
    FB_bcol = 0;
    FB_rop = CTX_ROP_PAINT;
    FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
    
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(cg4_ove_ras->ras_screen, SCR_FILL_FUN))
      [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
    RenderShape(cg4_ove_ras, FB_attrs, cshape);
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;		/* restore rendering attributes */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    sh_cursor_is_visible = ~0;	/* mark cursor as visible */
    curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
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


#endif	/* SH_NO_CURSOR */

/****
 *
 * Dispatch functions for CG4 CMAP operations
 *
 ****/
extern nullfunc();

static CLASS_OPER ops_cmap_cg4[CMAP_OPERS] = {
    NULL,				/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    NULL,				/* set */
    NULL,				/* print */
    (CLASS_OPER) install_cmap		/* install */
  };

extern int sh_mem1_updatecolors_cursor();

/****
 *
 * Dispatch functions for CG4 CURSOR operations
 *
 ****/
static CLASS_OPER ops_cursor_cg4[CURS_OPERS] = {
    NULL,				/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    NULL,				/* set */
#ifndef	SH_NO_CURSOR
    (CLASS_OPER)	install_cursor,
    (CLASS_OPER)	remove_cursor,
    (CLASS_OPER)	display_cursor,
    (CLASS_OPER) 	sh_mem1_updatecolors_cursor,
#endif				/* SH_NO_CURSOR */
  };
static CLASS_OPER  ops_screen_cg4[SCR_OPERS] = {
    (CLASS_OPER) destroy_screen,	/* destroy */
    NULL,				/* init */
    (CLASS_OPER) get_screen,
    (CLASS_OPER) set_screen
		 NULL,	/* print */
		 NULL,	/* read */
		 NULL,	/* write */
		 NULL,	/* display */
		 NULL,	/* store */
		 NULL,	/* attach */
		 NULL,	/* path */
		 NULL,	/* color */
		 NULL,	/* clear */
		 NULL,	/* dispatch */
		 NULL,	/* glyph */
		 NULL,	/* image */
		 NULL,	/* points */
		 NULL,	/* clip */
		 NULL,	/* shape */
		 NULL,	/* vectors */
		 NULL,	/* copy */
		 (CLASS_OPER) grab_raster,
  };
