#ident "@(#)smcRas.c 1.22 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * SPAM/MDI multi plane group (overlay, 8 and 24 bit) raster frame buffer.
 *
 ****/

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "sh_CURSOR.h"
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_glyph.h"
#include "di/fb_render.h"
#include "di/mpg_wid.h"
#include "di/sh_WID.h"
#include "di/mpg.h"
#include "smc_disp.h"
#include "smc_plngrps.h"
#include "smc_spam.h"

#ifdef SMC_ENABLE_MEM
/* This flag switches rendering to use memory code where possible */ 
int smc_use_mem = 0;
int smc_use_mem_glyphs = 0;
int smc_use_mem_cursor = 0;
int smc_use_mem_image = 1;
int smc_refresh_vram = 1;
#endif /* SMC_ENABLE_MEM*/;

extern void smc_vectors_raster();

/* Define the globals in this header file to live here */
#define extern
#include "smc_fb_render.h"
#undef extern
#include <memory.h>

#ifdef SYSVR4
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#include <errno.h>
#include <pixrect/pixrect_hs.h>

int smc_cmap_to_blend[3] = {
    BLEND_CLUT1,
    BLEND_CLUT2,
    BLEND_CLUT3 };

/*
 *	spam_rop -- convert Shapes ROP code to SPAM ROP function
 */

int spam_rop[16] = { 0x00,		/* clear */
		     0x11,		/* nor */
		     0x22,		/* erase */
		     0x33,		/* draw inverted */
		     0x44,		/* erase reversed */
		     0x55,		/* invert */
		     0x66,		/* xor */
		     0x77,		/* nand */
		     0x88,		/* and */
		     0x99,		/* equivalent */
		     0xaa,		/* no-op (dst) */
		     0xbb,		/* paint inverted */
		     0xcc,		/* draw (src) */
		     0xdd,		/* paint reversed */
		     0xee,		/* paint */
		     0xff		/* set */
		   };


/****
 * smc_phys_planegroups maps a planegroup into it's physical planegroup
 * Eventhough this info is also present in the mpg node describing the
 * planegroup it is quicker to just look it up rather than searching for it.
 ****/
static int smc_phys_planegroups[NUM_PGS] = {
    MPG_BIT_ENCODED(PG_X),MPG_BIT_ENCODED(PG_B),MPG_BIT_ENCODED(PG_G),
    MPG_BIT_ENCODED(PG_R),MPG_BIT_ENCODED(PG_BGR),
    MPG_BIT_ENCODED(PG_X),MPG_BIT_ENCODED(PG_X),MPG_BIT_ENCODED(PG_XBGR)
  };

/****
 * smc_sc_error(scr, msg)
 * Error occured during screen create
 ****/
/*ARGUSED*/
SCREEN
smc_sc_error(scr, msg)
    SCREEN	scr;	
    char	*msg;
{
#ifdef DEBUG    
    fprintf(stderr, "smc screen create error: %s\n", msg);
#endif DEBUG
    close(scr->SCR_DEV_FD);
    Destroy_Obj(scr);
    return(NULL);
}

/****
 * There is an mpg_info struct for each visual type
 * When the raster is set to a different visual type the RAS_MPG->mpg_info
 * field must point to the right table. An array lookup optimizes over an
 * if statement.
 *
 ****/


struct mpg_info smc_color8_info,
		smc_overlay_info,
		smc_color24_info,
		smc_color32_info;

static struct mpg_info *mpg_info_tab[4];

smc_init_planegroup_lists(overlay, use_24)
    int overlay;	/* >0 if we're using a overlay visual */
    int use_24;		/* =1 if we're using a 24 bit visual */
{

    if (overlay) {
	/* overlay visual */
	mpg_insert_planegroup(&smc_overlay_info, PG_OVERLAY, 
			      MPG_DRAWABLE, MPG_BIT_ENCODED(PG_X),
			      MPG_NOP, 0);

	if (overlay < 8)
	  mpg_insert_planegroup(&smc_overlay_info, PG_OVERLAY_PREP, 
				MPG_ENABLE, MPG_BIT_ENCODED(PG_X),
				MPG_FILL_WID, 0);
    }
    
    /* 8 bit Color plane */
    
    mpg_insert_planegroup(&smc_color8_info, PG_NON_DGA_8, 
			  MPG_DRAWABLE, MPG_BIT_ENCODED(PG_BGR),
			  MPG_NOP, 0);
    mpg_insert_planegroup(&smc_color8_info, PG_X, 
			  MPG_ENABLE, 0, MPG_FILL_WID, 0);

    if (use_24) {
	/* 24 bit Image planes */
    
	mpg_insert_planegroup(&smc_color24_info, PG_BGR,
			      MPG_DRAWABLE, 0, MPG_NOP, 0);
	mpg_insert_planegroup(&smc_color24_info, PG_X, 
			      MPG_ENABLE, 0, MPG_FILL_WID, 0);
	mpg_insert_planegroup(&smc_color32_info, PG_XBGR,
			      MPG_DRAWABLE, 0, MPG_NOP, 0);
    }
}
/*-
 *-----------------------------------------------------------------------
 * smc_mmap(scr, plngrp)
 * Memory maps a planegroup according to the current configuration
 *-----------------------------------------------------------------------
 */

static Unsgn8 *
smc_mmap(scr, plngrp)
    SCREEN	scr;
    u_int	plngrp;
{
    u_int			fd = scr->SCR_DEV_FD;
    smc_screen_private_pg	private_pg = screen_priv_pg(scr);
    smc_screen_private		private = screen_priv(scr);
    Unsgn8			*fb_addr;
    enum sl_mdi_maps		map;

    switch(plngrp) {
      case PG_X:
      case PG_OVERLAY:
      case PG_OVERLAY_PREP:
	map = private->use_24 ? SL_VRAM_PLANAR_32_X : SL_VRAM_PLANAR_8_X;
	break;
      case PG_R:
	if (private->use_24)
	  map = SL_VRAM_PLANAR_32_R;
	else if (private->overlay > 0)
	  map = SL_VRAM_PLANAR_8_C;

	/* Now we need to specify the case for the packed pixel 8 bit mode by:

	else
	  map = SL_VRAM_PACKED_8;

	*/
	break;
      case PG_G:
	map = SL_VRAM_PLANAR_32_G;
	break;
      case PG_B:
	map = SL_VRAM_PLANAR_32_B;
	break;
      case PG_BGR:
	map = SL_VRAM_CHUNKY_BGR;
	break;
      case PG_XBGR:
	map = SL_VRAM_CHUNKY_XBGR;
	break;
    }

    {
	/* These fields are 16 bits long and spamlib uses 32 bits so pass
	   temporaries when calling sl_mdi_map */

	sl_s32			width, height, linebytes;
    
	if (!sl_mdi_map(fd, map, &fb_addr, &private_pg->vram_size,
			&width, &height, &linebytes))
	  return (Unsgn8 *) smc_sc_error(scr,"in mdi_map");

	scr->SCR_WIDTH = width;
	scr->SCR_HEIGHT = height;
	scr->SCR_LINEBYTES = linebytes;
    }
      /* Get alternate mapping */
      sl_spam_map(fd, fb_addr, private_pg->vram_size,
		  &private_pg->screen_raster);

    if (fb_addr == NULL) {
	return (Unsgn8 *) smc_sc_error(scr, "in spam_map");
    }
#ifdef SMC_ENABLE_MEM

    /* XXX Should be just return fb_addr */
    if (scr->scr_depth_index == RAS_DEPTH_32) {
	extern Unsgn8 *spam_get_vram_base();
	extern unsigned char *sh_fb_mmap();	/* memory map framebuffer */
	Unsgn32     bytes,pagesize;
#define roundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))

#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
	private->cg8_framebuffer = (sl_u8*)
	  sh_fb_mmap(bytes,scr->SCR_DEV_FD, 0x40000);
	
	return spam_get_vram_base();
    } else 

#endif /*SMC_ENABLE_MEM*/

    return fb_addr;

}


/****
 *
 * init_smc_8_pg(scr,plngrp,mask,cmapsize,vis)
 *
 * Used to initialize all 8 bit planegroups
 *
 ****/
static void
init_smc_8_pg(scr, plngrp, mask, cmapsize, vis)
    SCREEN	scr;		/* INP SCREEN object to initialize */
    Unsgn32 	plngrp;		/* Planegroup to initialize screen for */
    Unsgn32 	mask;		/* Plane mask for plane group */
    int		cmapsize;	/* Size of the colormap */
    int 	vis;
{

    scr->SCR_MAX_PLANE_MASK = mask;
    scr->SCR_DEPTH = 8;
    scr->scr_depth_index = RAS_DEPTH_8;
    scr->SCR_VINDEX = vis;
    scr->SCR_PHYS_DEV = SCR_DEV_SMC;
    scr->SCR_VIRT_DEV = SCR_DEV_SMC;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
    scr->SCR_DASH_FUN = dash_fun8;
    scr->SCR_GLYPH_FUN = glyph_fun8;
    scr->SCR_STROKE_FUN = stroke_fun8;
    scr->SCR_FILL_FUN = fill_fun8;
    scr->SCR_COPY_FUN = copy_fun8;
    scr->SCR_CMAP_SIZE = cmapsize;
    /*	
     *	Map in window id control plane. 
     */ 
    scr->SCR_RAS_START= smc_mmap(scr, plngrp);
}
/****
 *
 * init_smc_32_pg(scr,plngrp,mask)
 *
 ****/
static void
init_smc_32_pg(scr,plngrp,mask)
    SCREEN	scr;	/* INP SCREEN object to initialize */
    Unsgn32 	plngrp; /* Actual planegroup to set */
    Unsgn32	mask;	/* Mask to use */
{
    
    scr->SCR_MAX_PLANE_MASK = mask;
    scr->SCR_DEPTH = 32;
    scr->SCR_VINDEX = screen_priv(scr)->vis_24;
    scr->scr_depth_index = RAS_DEPTH_32;
    scr->SCR_PHYS_DEV = SCR_DEV_SMC;
    scr->SCR_VIRT_DEV = SCR_DEV_SMC;
    scr->SCR_CMAP_SIZE = 256;
    scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_PATH_FUN;
    scr->SCR_DASH_FUN = dash_fun32;
    scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_TRANS_FUN;
    scr->SCR_STROKE_FUN = stroke_fun32;
    scr->SCR_FILL_FUN = fill_fun32;
    scr->SCR_COPY_FUN = copy_fun32;
    scr->SCR_GLYPH_FUN = glyph_fun32;
    /*	
     *	Map in 24-bit color plane memory 
     */ 
    scr->SCR_RAS_START= smc_mmap(scr, plngrp);
}

/* Initializes a screen object as per the planegroup */
static SCREEN
init_smc_screen(scr,pg)
     SCREEN  scr;
     u_int	pg;
{

    
    scr->SCR_NUM_HWCMAPS = 1;	/* All screens have only 1 colormap */
    switch (pg) 
      {
	case PG_R:
	case PG_G:
	case PG_B:
	case PG_X:
	  init_smc_8_pg(scr,pg,255,256,screen_priv(scr)->vis_8);
	  scr->SCR_NUM_HWCMAPS = 2;
	  /* The indexed planegroups only exist in the PG_DEFAULT channels */
	  /* !!! Assumes that PG_DEFAULT get created FIRST !! */
	  if (pg == PG_DEFAULT) {
	      if (scr->SCR_CMAPS) pfree(scr->SCR_CMAPS);
	      scr->SCR_CMAPS = 0;
	      Create_Screen_Cmaps(scr);
	  } else
	    scr->SCR_CMAPS = scr->SCR_PSCREENS[PG_DEFAULT]->SCR_CMAPS;
	  break;
	  
	case PG_BGR:
	  init_smc_32_pg(scr, pg, 0XFFFFFF);
	  scr->SCR_CMAPS = 0;
	  Create_Screen_Cmaps(scr);
	  break;

	case PG_XBGR:
	  init_smc_32_pg(scr, pg, 0xFFFFFFFF);
	  scr->SCR_CMAPS = 0;
	  Create_Screen_Cmaps(scr);
	  break;

	case PG_OVERLAY:
	  {
	      int num_colors =  1<<screen_priv(scr)->overlay;
	      scr->SCR_NUM_HWCMAPS = 2;
	      init_smc_8_pg(scr,pg,num_colors-1, num_colors,
			    screen_priv(scr)->vis_overlay);
	      scr->SCR_CMAPS = scr->SCR_PSCREENS[PG_DEFAULT]->SCR_CMAPS;
	  }
	  break;

	case PG_OVERLAY_PREP:
	  {
	      int mask = ( ~((1<<screen_priv(scr)->overlay)-1) ) & 255 ;
	      init_smc_8_pg(scr,pg,mask,0,screen_priv(scr)->vis_overlay);
	  }
	  break;
       default:
	  fprintf(stderr, "smcRas, unknown pg:\n", pg);
      }
    return(scr);
}

/****
 *
 * sh_init_smc(scr)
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
sh_init_smc(scr)
     FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
{
    /*    --calls--                  */    
    local  CLASS_OPER ops_raster_smc[];
    local  CLASS_OPER ops_sraster_smc[];
    local  CLASS_OPER ops_cmap_smc[];
    local  CLASS_OPER ops_screen_smc[];
    extern CLASS_OPER ops_cursor_smc[];
    extern CLASS_OPER ops_ct_smc[];
    
    static	CLASS_DEF class_smc[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, ops_screen_smc},			/* SCREEN */
	{ 0, ops_raster_smc },		 	/* RASTER */
	{ 0, ops_cmap_smc },			/* CMAP */
	{ 0, ops_cursor_smc },			/* CURSOR */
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
	{ 0, ops_ct_smc},		/* CT */
	{ 0, NULL },
	{ 0, NULL },
	{ 0, ops_sraster_smc }, /* SRAS_RASTER */
    };
    
    static struct visual_info smc_vi = {
	{1152, 900},		/* scrsize_pix */
	{352 , 275},		/* scrsize_mm  */
	{0,0},			/* cursor_best_size */
	{0,0},			/* stipple_best_size */
	{0,0},			/* tile_best_size */
	NULL,			/* colorname_path */
        0,			/* Preferred visual */
	SUNVIEW_INPUT_AND_APPS,	/* sv_support_level */
	4			/* nvinfo */
      };
    
    static struct per_visual_info static_overlay = {
	1,			/* number_hwcmaps */
	8,			/* visual_depth */
	8,			/* bits_per_pixel */
	1,			/* dynamic*/
	0,			/* direct */
	0,0,0,			/* Masks */
	0,0,0,			/* Offsets */
	8,			/* bits per rgb */
	230,			/* colormap entries */
	4,			/* nplanes */
	1,			/* number of buffers */
	1,			/* Allowable default */
	1,			/* Exported */
	0,			/* All-Planes Member */
    };
    static struct per_visual_info static_8 = {
	2,			/* number_hwcmaps */
	8,			/* visual_depth */
	8,			/* bits_per_pixel */
	1,			/* dynamic*/
	0,			/* direct */
	0,0,0,			/* Masks */
	0,0,0,			/* Offsets */
	8,			/* bits per rgb */
	256,			/* colormap entries */
	8,			/* nplanes */
	2,			/* number of buffers */
	1,			/* Allowable default */
	1,			/* Exported */
	0,			/* All-Planes Member */
    };
    static struct per_visual_info static_24 = {
	1,			/* number_hwcmaps */
	24,			/* visual_depth */
	32,			/* bits_per_pixel */
	0,			/* dynamic*/
	1,			/* direct */
	0x0000ff,0x00ff00,0xff0000, /* Masks */
	0,8,16,			/* Offsets */
	8,			/* bits per rgb */
	256,			/* colormap entries */
	8,			/* nplanes */
	1,			/* number of buffers */
	1,			/* Allowable default */
	1,			/* Exported */
	0,			/* All-Planes Member */
    };
    static struct per_visual_info static_allplanes = {
	1,			/* number_hwcmaps */
	32,			/* visual_depth */
	32,			/* bits_per_pixel */
	0,			/* dynamic*/
	1,			/* direct */
	0x0000ff,0x00ff00,0xff0000, /* Masks */
	0,8,16,			/* Offsets */
	8,			/* bits per rgb */
	256,			/* colormap entries */
	8,			/* nplanes */
	1,			/* number of buffers */
	1,			/* Allowable default */
	0,			/* Exported */
	1,			/* All-Planes Member */
    };

    VISUAL_INFO 		vi;
    int				nvisuals;
    smc_screen_private 		p;
    smc_screen_private_pg 	p_pg;
    int 			use_overlay;
    int				vis_allplanes;
    WID_TABLE 			wtable;

    /* Allocate the global private shared by all screens */
    if (!(p_pg = (smc_screen_private_pg)
	  palloc(NULL,sizeof(struct smc_screen_private_pg_struct))))
      return NULL;

    scr->SCR_PRIVATE = (char*)p_pg;

    memset(p_pg,0,sizeof(struct smc_screen_private_pg_struct));

    /* Allocate the private structure particular to this screen */
    if (!(screen_priv(scr) = p = (smc_screen_private)
	  palloc(NULL,sizeof(struct smc_screen_private_struct))))
      return NULL;

    memset(p,0,sizeof(struct smc_screen_private_struct));

    if (!(vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info))))
      return NULL;
    *vi = smc_vi;

    /* Assume Configuration file has been read giving following information:

       Monitor rate 		==> screen resolution,
       Configuration mode 	==> overlay, use_24

       Replace the following code with a read of /etc/C2_configure or
       whatever that configuration file ends up being */

    if (smc_read_configuration(&p->overlay, &p->num_overlay_colors,
			       &p->use_24)) {

	p->overlay = 0;		/* Number of bits in overlay visual */
	p->num_overlay_colors = 230;
	p->use_24 = 1;
    }
    
    nvisuals =  2 * p->use_24		/* One for the 24 bit visual *
					 * And one for allplanes */
      		+ (p->overlay > 0) 	/* One for overlay visual */
		+ 1 ;			/* Always have 8 bit visual */

    vi->nvinfo = nvisuals;

    if (!(vi->vinfo = (PER_VISUAL_INFO)
	  palloc(NULL,sizeof(struct per_visual_info) * nvisuals)))
      return NULL;
    
    /* Based on the combination of the two parameters overlay and use_24,
       we get different vinfo tables */

    use_overlay = p->overlay > 0;

    /* -1 means that the visual is not in use */
    p->vis_overlay = use_overlay ? 0 : -1; 
    p->vis_8 = p->vis_overlay + 1;

    vi->preferred_visual = p->vis_8;
    if (p->use_24) {
	/* We can have 24 bit so we can also have a 32 bit all plane visual */
	p->vis_24 = p->vis_8 + 1;
	vis_allplanes = p->vis_24+1;
    } else {
	p->vis_24 = -1;
	vis_allplanes = -1;
    }
    
    if (use_overlay) {
	vi->vinfo[p->vis_overlay] = static_overlay;
	if (p->num_overlay_colors > (1<<p->overlay))
	  p->num_overlay_colors = 1 << p->overlay;
	vi->vinfo[p->vis_overlay].colormap_entries = p->num_overlay_colors;
    }
    vi->vinfo[p->vis_8] = static_8;

    if (p->use_24) {
	vi->vinfo[p->vis_24] = static_24;
	vi->vinfo[vis_allplanes] = static_allplanes;
    } else {
	/* No 24/32 bit visuals so set the all-planes fields differently */
	vi->vinfo[p->vis_8].allplanes_member = 1;
	if (use_overlay) 
	  vi->vinfo[p->vis_overlay].allplanes_member = 1;
    }    
    scr->SCR_VISUAL_INFO = vi;

    /* Must create wid table w/ 2 elements removed for cursor */
    if (!(wtable = wid_init(254)))
      return(NULL);
    
    if (use_overlay){
	vi->vinfo[p->vis_overlay].wtable = wtable;
	mpg_info_tab[p->vis_overlay] = &smc_overlay_info;
    }
    if (p->use_24) {
	vi->vinfo[p->vis_24].wtable = wtable;
	mpg_info_tab[p->vis_24] = &smc_color24_info;
	mpg_info_tab[vis_allplanes] = &smc_color32_info;
    }
    vi->vinfo[p->vis_8].wtable = wtable;
    mpg_info_tab[p->vis_8] = &smc_color8_info;

    /* If the SMC type is not there yet, create it */
    
    if (!sh_class_type[SCR_DEV_SMC] &&
	!NewType_Class(SCR_DEV_SMC, SCR_DEV_MEM32, class_smc,23))
      return smc_sc_error(scr,"NewType_Class failed" );   
    
    /* Kludge around Shapes broken Screen Raster class.
       Basically we must force the screen raster's super class' type to be
       just plain old raster. Something NewType_Class should have done. */
    sh_class_type[SCR_DEV_SMC][CLASS_SRAS].CLASS_SUPER.id = CLASS_RAS;

    {
	/* Make memory raster class pass through spamlib code. All we need
	   is to trap the Set_Raster call to provide an alternate mapping
	   when the depth is allocated. */
	
	local void smc_set_mem_raster(), smc_display_mem_raster();
	sh_class_type[SCR_DEV_MEM1][CLASS_RAS].CLASS_OPERS[RAS_OP_Set] = 
	  (CLASS_OPER) smc_set_mem_raster;
	sh_class_type[SCR_DEV_MEM8][CLASS_RAS].CLASS_OPERS[RAS_OP_Set] = 
	  (CLASS_OPER) smc_set_mem_raster;
	sh_class_type[SCR_DEV_MEM32][CLASS_RAS].CLASS_OPERS[RAS_OP_Set] = 
	  (CLASS_OPER) smc_set_mem_raster;
	/* Need to wrap 8-bit memory display for when the source is a spam
	   raster */
	sh_class_type[SCR_DEV_MEM8][CLASS_RAS].CLASS_OPERS[RAS_OP_Display] = 
	  (CLASS_OPER) smc_display_mem_raster;
    }
    /* initialize common screen data */
    
    if (!(scr->SCR_PSCREENS = (SCREEN*)palloc(NULL,NUM_PGS*sizeof(SCREEN))))
      return(NULL);

    memset(scr->SCR_PSCREENS, 0, sizeof(SCREEN)*NUM_PGS);

    Set_Obj(scr, OBJ_CLASS_TYPE, SCR_DEV_SMC);
    scr->SCR_PHYS_DEV = SCR_DEV_SMC;
    scr->SCR_VIRT_DEV = SCR_DEV_SMC;
    
    scr->SCR_PSCREENS[PG_DEFAULT] = scr;

    if (use_overlay) {
	struct per_visual_info *voverlay = &vi->vinfo[p->vis_overlay];

	*voverlay= static_overlay;
	voverlay->nplanes = voverlay->visual_depth = p->overlay;
	voverlay->colormap_entries = p->num_overlay_colors;

	/*  XXX -If a overlay visual exists then we are no longer an MHC device 
	vi->vinfo[p->vis_8].number_hwcmaps = 1;
	**/
    }

    sl_dev_map(Get_Screen(scr,SCR_DEV_FD), &p->spam,&p->mdi);
    init_smc_screen(scr,PG_DEFAULT);
    smc_init_planegroup_lists(p->overlay,p->use_24);

    /* Not in wid table but hard wired */
    p->curs_xindex = 254;
    init_wids(scr);
    return(scr);
}
/*
 * Allocate window ID's for 24 bit windows and overlay visual.
 * This function MUST be called AFTER the screen object has been initialized
 * (outside sh_init_smc) because in sh_init_smc the screen object still is
 * generic.
 */
static
init_wids(scr)
    SCREEN scr;
{

    int 		fd,id;
    smc_screen_private 	p = screen_priv(scr);
    sl_u8 		xtab[2];
    int			i;

    fd= Get_Screen(scr,SCR_DEV_FD);

    if (p->overlay) {
	p->wid_overlay = Create_Wid(scr, PG_OVERLAY, p->num_overlay_colors);
	
	assert( Get_Wid(p->wid_overlay,WID_VALUE) == 0);

	for (i=256; i; i--) {
	    xtab[0] = (BLEND_CLUT2 << 6) | (SRC_X<<2);
	    sl_mdi_xlut_set(fd, Get_Wid(p->wid_overlay,WID_VALUE), 1,&xtab[0]);
	}
    }

    /* Initialize a wid for 24 bit visuals */
    p->wid_24 = Create_Wid(scr,PG_BGR,1);
    xtab[0] = (BLEND_DIRECT << 6) | (SRC_TRUE << 2);
    sl_mdi_xlut_set(fd, Get_Wid(p->wid_24,WID_VALUE), 1 ,&xtab[0]);

    /* Initialize a wid for the grayscale visual */
    p->wid_gray = Create_Wid(scr,PG_NON_DGA_8,1);
    xtab[0] = (BLEND_DIRECT << 6) | (SRC_R << 2);
    sl_mdi_xlut_set(fd, Get_Wid(p->wid_gray,WID_VALUE), 1 ,&xtab[0]);

    /* Initialize the xlut for the 2 cursor values */
    xtab[0] = xtab[1] = (BLEND_CLUT2 << 6) | (SRC_X << 2);
    sl_mdi_xlut_set(fd, p->curs_xindex, 2, &xtab[0]);

}

SCREEN
sh_smc_open(name, scr)
     char	*name;
     FAST	SCREEN	scr;
{
    int fd;
    struct fbtype fbd_type;
    
    if ((fd = open(name, O_RDWR, 0)) < 0)
      {
	  Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			 "\nsh_smc_open: Unable to open device.");
	  Destroy_Obj(scr);
	  return (NULL);
      }
    
    if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1)
      {
	  Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			 "\nsh_smc_open: Problem determining FBIOGTYPE.");
	  return smc_sc_error(scr, "FBIOTYPE");
      }
    
    scr->SCR_DEV_FD = fd;
    
    return (sh_init_smc(scr));
}

static RASTER
smc_init_raster(ras)
    RASTER	ras;
{
    /* standard initialization is already called. */
    /* Do mpg initialization */
    MPG			  mpg;
    SCREEN		  scr = ras->ras_screen;
    smc_screen_private_pg scr_pg = screen_priv_pg(scr);
    smc_raster_private	  rpriv;

    if (!(mpg = ras->RAS_MPG = (MPG)palloc(NULL,sizeof(struct sh_mpg))))
	return(NULL);

    memset(mpg,0,sizeof(struct sh_mpg));
    mpg->plane_group = NO_PLANE_GROUP; 	/* An initial known state */
    mpg->ct = NULL;
    mpg->wid = NULL;

    if (!(rpriv = (smc_raster_private)
	  (mpg->private = (char *)
	   palloc(NULL, sizeof(struct smc_raster_private)))))
      return NULL;

    memset(mpg->private,0,sizeof(struct smc_raster_private));

    /* initialize private SPAM structure pointed to by mpg->private */

    switch (ras->ras_type_index) {
      case RAS_MEM:
	/* THIS CASE NEVER GETS CALLED !!! */
    	/* if we are allocating a memory raster, it must be allocated
	   from uncached SPAM memory */

	free(ras->RAS_DATA);
	if (!sl_dev_alloc(ras->ras_screen->SCR_DEV_FD,
			  scr_pg->vram_size, &scr_pg->screen_raster))
	  return(NULL);
	break;

      case RAS_SCR:
      case RAS_CHLD_MEM:
      case RAS_CHLD_SCR:
	rpriv->ras = scr_pg->screen_raster;
	break;
    }
    return ras;
}  

/****
 *
 * smc_display_mem_raster
 *
 * We trap the Display_Raster call for memory rasters because this
 * is the only place where a memory raster will try to copy from a spam
 * raster.
 *
 * XXX - The fix for now is to rely on the use_mem option to copy the MDI into
 * a cache for 8-bit data.
 * For 24-bit rasters it should work already
 *
 ****/
static void
smc_display_mem_raster(srcras, ctx, shape)
    RASTER	srcras;
    CONTEXT	ctx;
    SHAPE	shape;
{

    int x1, x2, y1, y2;


#ifdef SMC_ENABLE_MEM
    if (Get_Obj(srcras, OBJ_CLASS_TYPE) == SCR_DEV_SMC) {
	x1 = srcras->RAS_ORG.x + shape->SHAPE_XMIN;
	y1 = srcras->RAS_ORG.y + shape->SHAPE_YMIN;
	x2 = srcras->RAS_ORG.x + shape->SHAPE_XMAX;
	y2 = srcras->RAS_ORG.y + shape->SHAPE_YMAX;

	smc_mem_begin(srcras, x1, y1, x2, y2);
	sh_display_raster(srcras,ctx,shape);
	/* Don't need mem_end because the effects aren't on the mdi but on
	   the memory destination raster */
	smc_mem_restore(srcras);
    } else
#endif /*SMC_ENABLE_MEM*/
    sh_display_raster(srcras,ctx,shape);
}
#ifdef SMC_ENABLE_MEM
/****
 *
 * Display_Raster
 * This operator is only specialized when we want the option to use mem code.
 *
 ****/
static void
smc_display_raster(srcras, ctx, shape)
    RASTER	srcras;
    CONTEXT	ctx;
    SHAPE	shape;
{
    extern	SHAPE	sh_shape_temp, sh_shape_temp1;
    RASTER	dstras = ctx->CTX_RASTER;
    SHAPE	tshape, srcshape;
    Sgn32	x, y;

    Lock_Cursor;
    wg_lock(dstras);
    if (Clip_Raster(dstras, ctx)) {
	wg_lock(srcras);
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = Get_Col_Index(&(ctx->CTX_COLOR));
	FB_bcol = Get_Col_Index(&(ctx->CTX_BACK_COLOR));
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
	else {
	    if (!shape) {
		if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
					   Get_Raster(srcras, RAS_WIDTH),
					   Get_Raster(srcras, RAS_HEIGHT)))) {
		    wg_unlock(srcras);
		    wg_unlock(dstras);
		    Unlock_Cursor;
		    return;
		}
		tshape = Intersect_Shape(srcshape,
					 &(dstras->ras_clip_shape), sh_shape_temp1);
	    } else {
		Translate_Shape(shape, x, y);
		tshape = Intersect_Shape
		  (shape,&(dstras->ras_clip_shape), sh_shape_temp1);
		Translate_Shape(shape, -x, -y);
	    }
	}
	if (!tshape || Get_Shape(tshape, SHAPE_EMPTY)) {
	    wg_unlock(srcras);
	    wg_unlock(dstras);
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
	/* We have to prepare the source, the dest is prepared in device
	   specific code.
	   */
	Dispatch_Raster(srcras, 0, -1);
	{
	    int x1, y1, x2, y2;
	    int done = 0;
	    Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	    Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	    ctx->CTX_PLANE_ENABLE &= srcras->ras_screen->SCR_MAX_PLANE_MASK;
	    ctx->ctx_draw_disp = FB_DRAW_PLANES;
	    x1 = tshape->SHAPE_XMIN;
	    y1 = tshape->SHAPE_YMIN;
	    x2 = tshape->SHAPE_XMAX;
	    y2 = tshape->SHAPE_YMAX;
	    if (Get_Raster(dstras,RAS_TYPE) != RAS_MEMORY) 
	      smc_mem_begin(dstras,x1,y1,x2,y2);
	    if (Get_Raster(srcras,RAS_TYPE) != RAS_MEMORY) 
	      smc_mem_begin(srcras,x1,y1,x2,y2);
	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
	    if (Get_Raster(srcras,RAS_TYPE) != RAS_MEMORY) {
		done = 1;
		smc_mem_end(srcras,x1,y1,x2,y2);
	    }
	    if (Get_Raster(dstras,RAS_TYPE) != RAS_MEMORY) {
		if (done)
		  smc_mem_restore(dstras);
		else
		  smc_mem_end(dstras,x1,y1,x2,y2);
	    }
	    ctx->CTX_PLANE_ENABLE = save_ctx_pm;
	    ctx->ctx_draw_disp = save_ctx_d;
	}
	wg_unlock(srcras);
    }
    wg_unlock(dstras);
    Unlock_Cursor;
}
static void
display_raster(ras, ctx, shape)
    RASTER	ras;
    CONTEXT	ctx;
    SHAPE	shape;
{
    RASTER	dst_ras = ctx->CTX_RASTER;

    if (smc_use_mem) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= ras->ras_screen->SCR_MAX_PLANE_MASK;
	if (Get_Raster(ras,RAS_DEPTH) == 32) {
	    smc_mem_save(ras);
	    smc_mem_save(dst_ras);
	    ras->ras_screen->SCR_COPY_FUN =
	      sh_Scr_Virt[SCR_DEV_MEM32]->SCR_COPY_FUN;
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Display)
	      (ras, ctx,shape);
	    smc_mem_use_cg8(ras);
	    smc_mem_use_cg8(dst_ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Display)
	      (ras, ctx,shape);
	    smc_mem_restore(ras);
	    smc_mem_restore(dst_ras);
	} else {
	    smc_display_raster(ras, ctx,shape);
	}
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
	ctx->ctx_draw_disp = save_ctx_d;
    } else 
      Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Display)(ras, ctx,shape);
}
#endif /*SMC_ENABLE_MEM*/

#ifdef SMC_ENABLE_MEM
/****
 *
 * Path_Raster
 * This operator is only specialized when we want the option to use mem code
 *
 *
 ****/
static void
path_raster(ras, path, ctx, how)
    RASTER	ras;	/* INP raster */
    PATH	path;	/* INP path to display */
    CONTEXT	ctx;	/* INP context to display in */
    Unsgn8	how;	/* INP current path, render and/or flush? */
{
    extern void sh_smc_Path_Raster();

    if (smc_use_mem) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= ras->ras_screen->SCR_MAX_PLANE_MASK;

	if (Get_Raster(ras,RAS_DEPTH) == 32) {
	    smc_mem_save(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Path)
	      (ras, path, ctx, how);
	    smc_mem_use_cg8(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Path)
	      (ras, path, ctx, how);
	    smc_mem_restore(ras);
	} else {
	    POINT org, dim;
	    int x1, x2, y1, y2;
	    Bound_Path(path, &org, &dim);
	    x1 = floorfr(org.b.x);
	    y1 = floorfr(org.b.y);
	    x2 = floorfr(org.b.x + dim.b.x);
	    y2 = floorfr(org.b.y + dim.b.y);
   	    smc_mem_begin(ras, x1, y1, x2, y2);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Path)
	      (ras, path, ctx, how);
	    smc_mem_end(ras, x1, y1, x2, y2);
	}
	ctx->ctx_draw_disp = save_ctx_d;
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
    } else 
     sh_smc_Path_Raster(ras, path, ctx, how);
}
#endif /*SMC_ENABLE_MEM*/

#ifdef SMC_ENABLE_MEM
/****
 *
 * Clear_Raster
 * This operator is only specialized when we want the option to use mem code
 *
 *
 ****/
static void
clear_raster(ras, ctx)
    RASTER	ras;
    CONTEXT	ctx;
{
    if (smc_use_mem) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= ras->ras_screen->SCR_MAX_PLANE_MASK;
	if (Get_Raster(ras,RAS_DEPTH) == 32) {
	    smc_mem_save(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Clear)(ras, ctx);
	    smc_mem_use_cg8(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Clear)(ras, ctx);
	    smc_mem_restore(ras);
	} else {
	    SHAPE	shape = Shape_Raster(ras);
	    int x1, x2, y1, y2;
	    x1 = shape->SHAPE_XMIN;
	    y1 = shape->SHAPE_YMIN;
	    x2 = shape->SHAPE_XMAX;
	    y2 = shape->SHAPE_YMAX;

	    smc_mem_begin(ras,x1,y1,x2,y2);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Clear)
	      (ras, ctx,shape);
	    smc_mem_end(ras,x1,y1,x2,y2);
	}
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
	ctx->ctx_draw_disp = save_ctx_d;
    } else 
      Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Clear)(ras, ctx);
}
#endif /*SMC_ENABLE_MEM*/
#ifdef SMC_ENABLE_MEM
/****
 *
 * Glyph_Raster
 * This operator is only specialized when we want the option to use mem code
 *
 *
 ****/
static void
glyph_raster(ras, ctx, gr, n, org, dim, opt)
    RASTER	ras;
    CONTEXT	ctx;		/* context to display in */
    GLYPH_REF *gr;		/* glyph reference list */
    Unsgn16	n;		/* number of glyph references */
    POINT_B2D *org;		/* upper left corner of bounding box */
    POINT_B2D *dim;		/* pixel dimensions of bounding box */
    Unsgn32	opt;		/* optimization flags */
{
    if (smc_use_mem_glyphs) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= ras->ras_screen->SCR_MAX_PLANE_MASK;
	if (Get_Raster(ras,RAS_DEPTH) == 32) {
	    smc_mem_save(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Glyph)
	      (ras, ctx, gr, n, org, dim, opt);
	    smc_mem_use_cg8(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Glyph)
	      (ras, ctx, gr, n, org, dim, opt);
	    smc_mem_restore(ras);
	} else {
	    int x1,y1, x2, y2;
	    x1 = floorfr(org->x) + ras->RAS_ORG.x;
	    y1 = floorfr(org->y) + ras->RAS_ORG.y;
	    x2 = x1 + floorfr(dim->x);
	    y2 = y1 + floorfr(dim->y);
	    smc_mem_begin(ras, x1, y1, x2, y2);

	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Glyph)
	      (ras, ctx, gr, n, org, dim, opt);
	    smc_mem_end(ras, x1, y1, x2, y2);
	}
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
	ctx->ctx_draw_disp = save_ctx_d;
    } else 
      Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Glyph)
	(ras, ctx, gr, n, org, dim, opt);
}
#endif /*SMC_ENABLE_MEM*/
#ifdef SMC_ENABLE_MEM
/****
 *
 * Image_Raster
 * This operator is only specialized when we want the option to use mem code
 *
 *
 ****/
static 
RASTER
image_raster(rasi, raso, ctx, odepth, gctransform,
	     cvtransform, mapi, mapo, imagekind, transfers,
	     fillRaster, red_map, green_map, blue_map,
	     red_inverse, green_inverse, blue_inverse,
	     grey_inverse)
    RASTER rasi;
    RASTER raso;
    register CONTEXT ctx;
    TRANSFORM gctransform, cvtransform;
    char *mapi, *mapo;
    int imagekind;
    char *transfers;
    RASTER fillRaster;
    char red_map[], green_map[], blue_map[], red_inverse[], green_inverse[],
      blue_inverse[], grey_inverse[];
{
    RASTER retras;
    if (smc_use_mem_image) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= raso->ras_screen->SCR_MAX_PLANE_MASK;
	if (Get_Raster(raso,RAS_DEPTH) == 32) {
	    int used_one = 0;
	    if (Get_Raster(rasi,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_save(rasi);
		used_one = 1;
	    }
	    if (Get_Raster(raso,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_save(raso);
		used_one = 1;
	    }
	    if (!used_one) goto generic;

	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
	      (rasi, raso, ctx, odepth, gctransform,
	       cvtransform, mapi, mapo, imagekind, transfers,
	       fillRaster, red_map, green_map, blue_map,
	       red_inverse, green_inverse, blue_inverse,
	       grey_inverse);
	    smc_mem_use_cg8(rasi);
	    if (Get_Raster(rasi,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_save(rasi);
		smc_mem_use_cg8(rasi);
	    }
	    if (Get_Raster(raso,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_save(raso);
		smc_mem_use_cg8(raso);
	    }
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
	      (rasi, raso, ctx, odepth, gctransform,
	       cvtransform, mapi, mapo, imagekind, transfers,
	       fillRaster, red_map, green_map, blue_map,
	       red_inverse, green_inverse, blue_inverse,
	       grey_inverse);
	    smc_mem_use_cg8(rasi);
	} else {
	    /* Non-32 bit rasters */
	    int x1, y1, x2, y2;
	    int used_one = 0;
	    if (Get_Raster(rasi,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_begin(rasi,rasi->RAS_ORG.x,rasi->RAS_ORG.y,
			      rasi->RAS_ORG.x+rasi->RAS_DIM.x,
			      rasi->RAS_ORG.y+rasi->RAS_DIM.y);
		used_one = 1;
	    }
	    if (Get_Raster(raso,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_begin(raso,raso->RAS_ORG.x,raso->RAS_ORG.y,
			      raso->RAS_ORG.x+raso->RAS_DIM.x,
			      raso->RAS_ORG.y+raso->RAS_DIM.y);
	    }
	    if (!used_one) goto generic;

	    retras = Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
	      (rasi, raso, ctx, odepth, gctransform,
	       cvtransform, mapi, mapo, imagekind, transfers,
	       fillRaster, red_map, green_map, blue_map,
	       red_inverse, green_inverse, blue_inverse,
	       grey_inverse);

	    used_one = 0;
	    if (Get_Raster(raso,RAS_TYPE) != RAS_MEMORY) {
		smc_mem_end(raso,raso->RAS_ORG.x,raso->RAS_ORG.y,
			    raso->RAS_ORG.x+raso->RAS_DIM.x,
			    raso->RAS_ORG.y+raso->RAS_DIM.y);
		used_one = 1;
	    }
	    

	    if (Get_Raster(rasi,RAS_TYPE) != RAS_MEMORY) {
		if (used_one)
		  smc_mem_restore(rasi);
		else
		  smc_mem_end(rasi,rasi->RAS_ORG.x,rasi->RAS_ORG.y,
			      rasi->RAS_ORG.x+rasi->RAS_DIM.x,
			      rasi->RAS_ORG.y+rasi->RAS_DIM.y);
	    }
	}
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
  	ctx->ctx_draw_disp = save_ctx_d;
	return retras;
    } else
generic:
    retras = Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
      (rasi, raso, ctx, odepth, gctransform,
       cvtransform, mapi, mapo, imagekind, transfers,
       fillRaster, red_map, green_map, blue_map,
       red_inverse, green_inverse, blue_inverse,
       grey_inverse);
    return retras;
}
#endif /*SMC_ENABLE_MEM*/
#ifdef SMC_ENABLE_MEM
smc_DC_Plot_Points(ctx, points, npoints, xoffset, yoffset)
    FAST CONTEXT ctx;
    Sgn16      *points;
    Sgn32      npoints;
    Sgn32      xoffset, yoffset;	/* border width */
{
    RASTER ras = Get_Context(ctx, CTX_RASTER);

    if (Get_Raster(ras, RAS_DEPTH) == 8) {
	short	*p = points;
	int		n = npoints;
	int		x,y;
	int		xmin,xmax,ymin,ymax;
	int		xoff = ras->RAS_ORG.x - ras->ras_base.x;
	int		yoff = ras->RAS_ORG.y - ras->ras_base.y;

	ymin = xmin = 999999;
	xmax = ymax = -9999999;
	while (--n >= 0) {
	    x = xoff + p[0];
	    y = yoff + p[1];
	    if (x < xmin) xmin = x;
	    if (x > xmax) xmax = x;
	    if (y < ymin) ymin = y;
	    if (y > ymax) ymax = y;
	    p += 2;
	}
	smc_mem_begin(ras, xmin, ymin, xmax, ymax);
	sh_fb_DC_Plot_Points(ctx, points, npoints, xoffset, yoffset);
	smc_mem_end(ras, xmin, ymin, xmax, ymax);
    }
}
#endif /*SMC_ENABLE_MEM*/
#ifdef SMC_ENABLE_MEM
/****
 *
 * Display_Shape
 * This operator is only specialized when we want the option to use mem code
 *
 *
 ****/
static void
shape_raster(ras, shape, ctx, opt, count, xoffset, yoffset)
	RASTER	ras;		/* raster */
	SHAPE	shape;		/* path to display */
	CONTEXT ctx;		/* context to display in */
	Unsgn32	opt;		/* options */
	Unsgn32	count;		/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
    if (smc_use_mem) {
	Unsgn32 save_ctx_pm = ctx->CTX_PLANE_ENABLE;
	Unsgn32 save_ctx_d = ctx->ctx_draw_disp;
	ctx->ctx_draw_disp = FB_DRAW_PLANES;
	ctx->CTX_PLANE_ENABLE &= ras->ras_screen->SCR_MAX_PLANE_MASK;
	if (Get_Raster(ras,RAS_DEPTH) == 32) {
	    smc_mem_save(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Shape)
	      (ras, shape, ctx, opt, count, xoffset, yoffset);
	    smc_mem_use_cg8(ras);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Shape)
	      (ras, shape, ctx, opt, count, xoffset, yoffset);
	    smc_mem_restore(ras);
	} else if (shape->SHAPE_SIZE) {
	    int x1, x2, y1, y2;
	    x1 = ras->RAS_ORG.x + shape->SHAPE_XMIN;
	    y1 = ras->RAS_ORG.y + shape->SHAPE_YMIN;
	    x2 = ras->RAS_ORG.x + shape->SHAPE_XMAX;
	    y2 = ras->RAS_ORG.y + shape->SHAPE_YMAX;

	    smc_mem_begin(ras,x1,y1,x2,y2);
	    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Shape)
	      (ras, shape, ctx, opt, count, xoffset, yoffset);
	    smc_mem_end(ras,x1,y1,x2,y2);
	}
	ctx->CTX_PLANE_ENABLE = save_ctx_pm;
	ctx->ctx_draw_disp = save_ctx_d;
    } else 
      Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Shape)
	(ras, shape, ctx, opt, count, xoffset, yoffset);
}
#endif /*SMC_ENABLE_MEM*/
/****
 * init_device_raster
 * Prepare the display surface for display.
 *
 ****/
static int
init_device_raster(ras, startup)
    RASTER 	ras;
    int		startup;
{
    COLOR		color;
    int			orig_pg;
    MPG			mpg = Get_Raster(ras, RAS_MPG);
    smc_screen_private	priv = screen_priv(ras->ras_screen);
#ifdef SMC_ENABLE_MEM
    int			save_mem = smc_use_mem;
    int			save_refresh = smc_refresh_vram;
    smc_use_mem = 1;
    smc_refresh_vram = 0;
#endif /*SMC_ENABLE_MEM*/
    orig_pg = Get_Raster(ras, RAS_PLNGRP);
    if (!priv->ctx)
      priv->ctx = Create_Context(CTX_GENERIC, ras);
    Set_Context(priv->ctx, CTX_RASTER, ras);
    
    /* Set the x plane group to display 24 bit values */
    Set_Raster(ras, RAS_PLNGRP, PG_X);
    Set_Context(priv->ctx, CTX_BACK_COLOR,
		Color_Index(&color, Get_Wid(priv->wid_24,WID_VALUE)));
    Clear_Context(priv->ctx);

    /* restore original planegroup */
    Set_Raster(ras, RAS_PLNGRP, orig_pg);

#ifdef SMC_ENABLE_MEM
    smc_use_mem = save_mem;
    smc_refresh_vram = save_refresh;
#endif /*SMC_ENABLE_MEM*/    
    return 1;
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
    return (int)Call_Class(SCR_DEV_GENERIC, CLASS_SRAS, RAS_OP_Get)(ras, attr);	
}

/****
 *
 * smc_set_xlut(fd, hw_cmap, dga, buffer, x_value)
 *
 * Sets the X lut to display a particular planegroup and colormap 
 *
 ****/

/* This map translates from dga*2 + Buffer into a valid blend value */
int smc_buffer_map[4] = {
    PG_NON_DGA_8, PG_NON_DGA_8, PG_DGA_8_0, PG_DGA_8_1};

void
smc_set_xlut(fd, hw_cmap, dga, buffer, x_value)
    int fd;		/* Screen file descriptor for ioctl usage */
    int hw_cmap;	/* Hardware cmap before blend translation */
    int dga;		/* = 1 if dga has been set and we have buffers */
    int buffer;		/* Buffer index */
    int x_value; 	/* X value being display for raster */
{

    sl_u8 xtab;
    
    /* Convert from 0 origin to 1 origin */
    hw_cmap = smc_cmap_to_blend[hw_cmap];


    /* Buffer 0 == non_dga, */
    xtab = (hw_cmap << 6) | (smc_buffer_map[dga*2+buffer]<<2);
    sl_mdi_xlut_set(fd, x_value,1,&xtab);
}

/****
 * smc_set_mem_raster(ras, attr, value)
 *
 * Memory rasters now use this function for Set_Raster
 * We look for RAS_DIM setting so we can allocate the memory via the special
 * smc mmap and provide an alternate mapping.
 *
 ****/
static void
smc_set_mem_raster(ras, attr, value)
    RASTER      ras;
    RAS_attr    attr;
    int         value;
{
    switch (attr){
      case RAS_DIM:
      case RAS_DEPTH:
      case RAS_DATA:
	if ((ras->ras_type_index == RAS_MEM)) {
	    /* XXX use the appropriate mmap for allocating memory.
	       For now just call the generic function and set up
	       the 'alternate' mapping in RAS_MPG*/

	    sh_set_raster(ras, attr, value);	
	    ras->RAS_MPG = (MPG) ras->RAS_DATA;
	    return;
	}
     default:
	sh_set_raster(ras, attr, value);
    }
}
/****
 *
 * Set_Raster(ras, attr, value)
 *
 * For screen rasters
 *
 ****/
static void
set_sraster(ras, attr, value)
     RASTER      ras;
     RAS_attr    attr;
     int         value;
{

    VISUAL_INFO	vi;
    MPG 	mpg = Get_Raster(ras, RAS_MPG);
    
    switch (attr) {
      case RAS_PLNGRP:
	{
	    SCREEN     			screen, newscreen;
	    smc_screen_private_pg 	scr_pg;
	    smc_raster_private		rpriv;
	    
	    screen = ras->ras_screen;
	    
	    /* If already right plane group, return now */
	    
	    if (mpg->plane_group == value) return;
	    
	    newscreen = screen->SCR_PSCREENS[value] ;
	    
	    /* switch screen object */
	    if (!newscreen) {
		newscreen =  screen->SCR_PSCREENS[value] = 
		  Copy_Screen(screen);
		init_smc_screen(newscreen,value);
	    }
	    
	    ras->ras_screen = newscreen; /* switched */
	    screen = newscreen;
	    mpg->plane_group = value;  
	    mpg->phys_planegroups = smc_phys_planegroups[value];
	    ras->RAS_CMAP =
	      screen->SCR_CMAPS[(screen->SCR_DEPTH == 8 && mpg->ct) ?
				mpg->ct->CT_HW_CMAP : 0];
	    ras->RAS_DEPTH = screen->SCR_DEPTH;
	    ras->RAS_LINEBYTES = screen->SCR_LINEBYTES;
#ifdef SMC_ENABLE_MEM
	    /* XXX - This should be a straight assignment, but for now,
	       we will have the simulator vram mdi address */
	    if (ras->RAS_DEPTH == 32) {
		extern Unsgn8 *spam_get_vram_base();
		ras->RAS_DATA = spam_get_vram_base();
	    } else
#endif /*SMC_ENABLE_MEM*/
	      ras->RAS_DATA =  screen->SCR_RAS_START;
	    scr_pg = screen_priv_pg(newscreen);
	    rpriv = ras_priv(ras);
	    rpriv->ras = scr_pg->screen_raster;
	    ras->ras_depth_index = screen->scr_depth_index;
	}
	break;
	
      case RAS_VISUAL_INDEX: 
      case RAS_VISUAL_INFO:
	{
	    struct mpg_info *mpgi;
	    smc_screen_private p = screen_priv(ras->ras_screen);
	    
	    vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);

	    if (!mpg) {
		smc_init_raster(ras);
		mpg = Get_Raster(ras,RAS_MPG);
	    }
	    
	    if (value >= 0 && value < (int)vi->nvinfo) {
		mpg->visual_index = value;
		/* On C2 the flavor is the same as the visual_index */
		mpg->flavor = value;
		ras->RAS_DEPTH = vi->vinfo[value].bits_per_pixel;

		mpg->mpg_info = (char*)mpg_info_tab[value];
		
		mpgi = (struct mpg_info *) mpg->mpg_info;
		Set_Raster(ras,RAS_PLNGRP, mpgi->mpg_drawing_planegroup);
	    }
	}
	break;

	
      case RAS_ALLOC_WIDS:
	{
	    CT	ct = mpg->ct;
	    void *cv;
	    sl_u8 xtab;
	    smc_screen_private p = screen_priv(ras->ras_screen);

	    WID wid;
	    
	    int
	      devfd;

	    /*	If number of wids > 0 we allocate them, and then free up any
	     **	preallocated wids.  If number of wids = 0, we free up any
	     **	previously allocated wids, and then call set_raster with
	     **	RAS_VISUAL_INFO to return to default mode.
	     */

	    /* Can't allocate unique wid for overlay visual */
	    if (mpg->visual_index == p->vis_overlay)
	      break;

	    vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);

	    if (mpg->wid) {
		if ( (value < 0) || (Get_Wid(mpg->wid,WID_NUMBER)==value &&
				     Get_Wid(mpg->wid,WID_UNIQUE)) )
		  break;


		/*	   Get old wid's data. */
		/*	   Set 1st new wid wlut value to set it to old */
		devfd = Get_Screen(ras->ras_screen,SCR_DEV_FD);	    
		sl_mdi_xlut_get(devfd, Get_Wid(mpg->wid, WID_VALUE), 1, &xtab);

		/*	Free any existing wids */	
		Destroy_Wid(mpg->wid);
	    }
	    if ( value > 0 ) {
		if (ct) cv = Unbind_Raster_Ct(ct,ras);

		wid = Create_Wid(ras->ras_screen, mpg->plane_group, value);

		if ( !wid && (value == 1) && ct) {
		    /* No more wid's available so Let's get one back from the
		       ct's. Unfortunately, this is non-trivial for more than
		       one contiguous wid, so we limit it to getting one wid*/
		    if (Force_Overload_Ct(mpg->ct))
		      wid = Create_Wid(ras->ras_screen,
				       mpg->plane_group, value);
		}
		if (wid) {
		    /*  Assign old lut values to new wid. */
  
		    sl_mdi_xlut_set(devfd, Get_Wid(wid,WID_VALUE), 1, &xtab);
		    /* Have new wid, store it. */
		    Set_Wid(wid, WID_UNIQUE, TRUE);
		}
		/* If this is Null then we'll get it back in the
		   RAS_VISUAL_INFO set */
		mpg->wid = wid;
	    }
	    if (ct) Bind_Raster_Ct(ct,ras,cv);
	}
	break;     

      case RAS_BUFFER_COUNT:
	if ( (value > 0)   &&
	    (value <= 2 ) &&	/*(int)Get_Raster(ras,RAS_BUFFER_INFO)) */
	    (mpg->visual_index == screen_priv(ras->ras_screen)->vis_8) ) {
	    if ( value > 1 && !Get_Wid(mpg->wid,WID_UNIQUE) )
	      Set_Raster(ras,RAS_ALLOC_WIDS,1);

	    if ( Get_Wid(mpg->wid, WID_UNIQUE))
	      mpg->buffer_count = value;
	}
	
	break;

      case RAS_BUFFER_DISPLAY:

	{
	    CT ct;
	    int hw_cmap;

	    if (value == mpg->display_buffer)
	      return;

	    
	    if (Get_Wid(mpg->wid, WID_UNIQUE) &&
		value >= 0      &&
		value < (int)mpg->buffer_count) {
		mpg->display_buffer = value;

		if (ct = mpg->ct) {		    
		    hw_cmap = Get_Ct(ct, CT_HW_CMAP);
		} else
		  hw_cmap = 0;
		
		smc_set_xlut(Get_Screen(ct->CT_screen,SCR_DEV_FD),
			 hw_cmap, 1, value, Get_Wid(mpg->wid,WID_VALUE));

	    }
	}
	break;
	
      case RAS_BUFFER_READ:
	mpg = Get_Raster(ras,RAS_MPG);

	if (Get_Wid(mpg->wid,WID_UNIQUE) &&
	    value >= 0      &&
	    value < (int)mpg->buffer_count) {
	    mpg->read_buffer = value;
	}
	break;

      case RAS_BUFFER_WRITE:
	mpg = Get_Raster(ras,RAS_MPG);

	if (Get_Wid(mpg->wid,WID_UNIQUE) &&
	    value >= 0      &&
	    value < (int)mpg->buffer_count) {
	    mpg->write_buffer = value;
	}
	break;

	/*
	 * RAS_CURSOR_OVERLAP
	 * Set flag indicating cursor overlaps raster
	 */
      case RAS_CURSOR_OVERLAP:
	ras->RAS_CURSOR_OVERLAP = value;
	break;

     default:
	Call_Class(SCR_DEV_GENERIC, CLASS_SRAS, RAS_OP_Set)(ras, attr, value);	
	break;
    }
    return;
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

/****
 *
 * Destroy_Screen
 * Null out this operator because we don't want screens destroyed
 *
 ****/

/*ARGSUSED*/
static void
destroy_screen(scr)
     FAST   SCREEN scr;
{
    
    /* We don't actually ever destroy a screen object because it's
       actually being pointed to by the SCR_PSCREENS array */
}
/****
 *
 * We specialize the Copy_Raster operator by making sure that the private area
 * is also copied
 *
 ****/
static RASTER
copy_raster(ras)
    FAST	RASTER ras;
{
    RASTER 	ret;
    MPG		mpg,rmpg;
  

    if (!ras) return ras;
  
    ret = (RASTER)Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Copy)(ras);
    mpg = Get_Raster(ras,RAS_MPG);
    rmpg = Get_Raster(ret,RAS_MPG);

    rmpg->private = (char *)palloc(NULL, sizeof(struct smc_raster_private));
    *rmpg->private =  *mpg->private;
    return ret;
}

/****
 *
 * Attach_Screen(screen, ras)
 * Attach a raster to a screen object
 *
 * The simplest MPG attach screen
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
    VISUAL_INFO 	vi = (VISUAL_INFO)Get_Screen(screen, SCR_VISUAL_INFO);
    SCREEN		newscreen;

    (RASTER) Call_Class(SCR_DEV_GENERIC, 
			CLASS_SCR, SCR_OP_Attach) (screen, ras);
    Set_Raster(ras, RAS_VISUAL_INDEX, vi->preferred_visual);
    return ras;
}

static SCREEN
copy_screen(scr)
     FAST   SCREEN scr;
{
    SCREEN ret = (SCREEN)Call_Class(SCR_DEV_GENERIC, CLASS_SCR, SCR_OP_Copy)
      								(scr);
    smc_screen_private_pg src_pg = screen_priv_pg(scr);
    smc_screen_private_pg ret_pg;
    
    /* Copy the screen as usual but then create a local smc_screen_private_pg*/
    if (!ret || (NULL ==
		 (ret_pg = (smc_screen_private_pg)
		  palloc(NULL,sizeof(struct smc_screen_private_pg_struct)))))
      return NULL;

    *ret_pg = *src_pg;
    ret->SCR_PRIVATE = (char*)ret_pg;

    return ret;    
}



static void
destroy_raster(ras)
     FAST    RASTER ras;
{
    MPG 		mpg = Get_Raster(ras, RAS_MPG);
    smc_raster_private	rpriv=ras_priv(ras);
    smc_screen_private 	p = screen_priv(ras->ras_screen);

    /* Before doing the normal destroy operations. Let's destroy all the
       mpg stuff. */
    /* The start wid may be shared so free it only if
       there are no other references */
    if ((mpg->visual_index == p->vis_8)
	&& mpg->wid) {
	Destroy_Wid(mpg->wid);
    }
#ifdef SMC_BLEND
    Assign_Obj(&rpriv->partner, NULL);
#endif /*SMC_BLEND*/
    pfree(rpriv);
    pfree(mpg);
}

static CMAP
init_cmap(cmap,root,input)
	CMAP	cmap;
    	OBJID	root;
	COL_type input;
{
    extern CMAP sh_init_cmap32(), sh_init_cmap8();
    smc_screen_private p = screen_priv(cmap->cmap_screen);
    
    if (cmap->cmap_vindex == p->vis_24)
	return sh_init_cmap32(cmap,root,input);
    else
	return sh_init_cmap8(cmap,root,input);
}

static int
write_cmap(cmap, data, format)
	CMAP	cmap;
	Unsgn8	*data;
	Unsgn32	format;
{
    smc_screen_private p = screen_priv(cmap->cmap_screen);

    if (cmap->cmap_vindex == p->vis_24)
	sh_write_cmap32(cmap, data, format);
    else
	sh_write_cmap8(cmap, data, format);
}

static void
install_cmap(cmap)
/*    --needs--			 */
CMAP	cmap;
{
    enum sl_mdi_cluts clut;
    static sl_u8 alpha[256];
    smc_screen_private p = screen_priv(cmap->cmap_screen);

    if (cmap->cmap_vindex == p->vis_overlay)
	clut = SL_MDI_CLUT1;
    else if (cmap->cmap_vindex == p->vis_8)
	clut = cmap->cmap_hwindex;
    else
	return; /* There is no install for 24 bit because it't read only */

    /* This is called with rbg for some obscure reason */
    /* XXX - We don`t use the spamlib version of this sl_mdi_clut_set because
       it would cause us to pack the bytes. */
    mdi_set_clut(clut, 0, cmap->CMAP_SIZE,
		 (Unsgn8 *)cmap->cmap_data,
		 (Unsgn8 *)cmap->cmap_data + 2*cmap->CMAP_SIZE,
		 (Unsgn8 *)cmap->cmap_data + cmap->CMAP_SIZE,
		 alpha);

}

/****
 *
 * Dispatch functions for RASTER operations
 *
 ****/
#ifdef SMC_ENABLE_MEM    
CLASS_OPER  ops_raster_smc[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,	/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    NULL,				/* set */
    NULL,				/* print */
    NULL,				/* read */
    NULL,				/* write */
    (CLASS_OPER) display_raster, 	/* display */
    NULL,				/* store */
    NULL,				/* attach */
    (CLASS_OPER) path_raster,		/* path */
    NULL,				/* color */
    (CLASS_OPER) clear_raster,		/* clear */
    NULL,				/* dispatch */
    (CLASS_OPER) glyph_raster,		/* glyph */
    (CLASS_OPER) image_raster,		/* image */
    (CLASS_OPER) smc_DC_Plot_Points,	/* dc plot points */
    NULL,				/* clip */
    (CLASS_OPER) shape_raster,		/* shape */
    (CLASS_OPER) smc_vectors_raster, 	/* vectors */
    NULL,				/* copy */
    NULL,				/* grab */
    (CLASS_OPER) init_device_raster,	/* init device */    
};
#else /* SMC_ENABLE_MEM */
extern void sh_smc_Path_Raster();
CLASS_OPER  ops_raster_smc[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,	/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    NULL,				/* set */
    NULL,				/* print */
    NULL,				/* read */
    NULL,				/* write */
    NULL,				/* display */
    NULL,				/* store */
    NULL,				/* attach */
    (CLASS_OPER) sh_smc_Path_Raster,	/* path */
    NULL,				/* color */
    NULL,				/* clear */
    NULL,				/* dispatch */
    NULL,				/* glyph */
    NULL,				/* image */
    NULL,				/* dc plot points */
    NULL,				/* clip */
    NULL,				/* shape */
    (CLASS_OPER) smc_vectors_raster, 	/* vectors */
    NULL,				/* copy */
    NULL,				/* grab */
    (CLASS_OPER) init_device_raster,	/* init device */    
};
#endif /* SMC_ENABLE_MEM */

/****
 *
 * Dispatch functions for screen RASTER operations
 *
 ****/
#ifdef SMC_ENABLE_MEM    
CLASS_OPER  ops_sraster_smc[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,	/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    (CLASS_OPER) set_sraster,		/* set */
    NULL,				/* print */
    NULL,				/* read */
    NULL,				/* write */
    (CLASS_OPER) display_raster, 	/* display */
    NULL,				/* store */
    NULL,				/* attach */
    (CLASS_OPER) path_raster,		/* path */
    NULL,				/* color */
    (CLASS_OPER) clear_raster,		/* clear */
    NULL,				/* dispatch */
    (CLASS_OPER) glyph_raster,		/* glyph */
    (CLASS_OPER) image_raster,		/* image */
    (CLASS_OPER) smc_DC_Plot_Points,	/* dc plot points */
    NULL,				/* clip */
    (CLASS_OPER) shape_raster,		/* shape */
    (CLASS_OPER) smc_vectors_raster, 	/* vectors */
    (CLASS_OPER) copy_raster,		/* copy */
    NULL,				/* grab */
    (CLASS_OPER) init_device_raster,	/* init device */    
};
#else /* SMC_ENABLE_MEM */
CLASS_OPER  ops_sraster_smc[RAS_OPERS] = {
    (CLASS_OPER) destroy_raster,	/* destroy */
    NULL,				/* init */
    NULL,				/* get */
    (CLASS_OPER) set_sraster,		/* set */
    NULL,				/* print */
    NULL,				/* read */
    NULL,				/* write */
    NULL,				/* display */
    NULL,				/* store */
    NULL,				/* attach */
    (CLASS_OPER) sh_smc_Path_Raster,	/* path */
    NULL,				/* color */
    NULL,				/* clear */
    NULL,				/* dispatch */
    NULL,				/* glyph */
    NULL,				/* image */
    NULL,				/* dc plot points */
    NULL,				/* clip */
    NULL,				/* shape */
    (CLASS_OPER) smc_vectors_raster, 	/* vectors */
    (CLASS_OPER) copy_raster,		/* copy */
    NULL,				/* grab */
    (CLASS_OPER) init_device_raster,	/* init device */    
};
#endif /* SMC_ENABLE_MEM */

/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
CLASS_OPER  ops_cmap_smc[CMAP_OPERS] = {
    NULL,  			/* destroy */
    (CLASS_OPER) init_cmap,     /* init */
    NULL,                       /* get */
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

CLASS_OPER  ops_screen_smc[SCR_OPERS] = {
    (CLASS_OPER) destroy_screen,	/* destroy */
    NULL,                       	/* init */
    (CLASS_OPER) get_screen,
    (CLASS_OPER) set_screen,
    NULL,				/* print */
    (CLASS_OPER) attach_screen,		/* attach */
    NULL,				/* close */
    (CLASS_OPER) copy_screen,		/* copy  */
};
