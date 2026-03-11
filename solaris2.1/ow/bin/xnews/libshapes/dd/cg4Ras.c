#ident "@(#)cg4Ras.c	23.24 91/08/28 LIBSHAPES/DD SMI"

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
 *       @@@  @@@@@  @   
 *      @     @      @  @  
 *      @     @  @@  @@@@@
 *      @     @   @     @
 *       @@@  @@@@@     @ 
 *
 *	Cg4 memory framebuffer raster operations
 *
 ****/
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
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
#include <sys/pixrect.h>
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
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#else SYSV
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#endif /* SYSV */
#endif /* NO_SUNVIEW */

#define	DEFAULT_PLANES	0	/* cg4 default plane */
#define	OVL_PLANE	1	/* cg4 overlay plane */
#define	OVE_PLANE	2	/* cg4 overlay enable plane */
#define	CLR_PLANES	3	/* cg4 color planes */

#include "sh_win_grab.h"

/* Round value up to specified granularity -- gran must be a power of two */
#define	roundup(val, gran)	((val) + (gran) - 1 & ~((gran) - 1))

static  char	*cmapname[] = {
	NULL, "shapes1", "shapes2", "shapes3", "shapes4",
	"shapes5", "shapes6", "shapes7", "shapes8" };

#ifndef	SH_NO_CURSOR

static	RASTER	cg4_ovl_ras = NULL;
static	RASTER	cg4_ove_ras = NULL;
static	RASTER	cg4_ove_backing_ras = NULL;
static	CONTEXT	cg4_curs_ove_ctx = NULL;

#endif	/* SH_NO_CURSOR */

#ifdef NEWSHAPE
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x)  ((int)(x))
#endif /* NEWSHAPE */
/****
 *
 * sh_init_cg4(scr, ofs)
 * Initialize CG4 device information
 * 1. Create CG4 Raster class (if necessary)
 * 2. Create CG4 Cmap class
 * 3. Assign dispatch vectors for rendering pipelines
 * 4. Map in framebuffer memory memory
 *
 * notes:
 * It is assumed that the following fields of the SCREEN
 * object are already initialized:
 *	SCR_DEV_FD	file descriptor of open FB
 *	SCR_WIDTH	pixel width of FB
 *	SCR_HEIGHT	pixel height of FB
 *	SCR_DEPTH	depth
 *
 * ofs indicates whether this is really a cg4 (2) or cg3 (0)
 *
 ****/
SCREEN
sh_init_cg4(scr, ofs)
FAST	SCREEN	scr;			/* INP SCREEN object to initialize */
{
/*    --calls--				 */
extern	unsigned char *sh_fb_mmap();	/* memory map framebuffer */

/*    --uses--			 */
local	CLASS_OPER ops_ras_cg4[];
local	CLASS_OPER ops_cmap_cg4[];
local	CLASS_OPER ops_cursor_cg4[];

static	CLASS_DEF class_cg4[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },		/* SCREEN */
	{ CLASS_SRAS, ops_ras_cg4 },	/* RASTER */
	{ 0, ops_cmap_cg4 },	/* CMAP */
	{ 0, ops_cursor_cg4 },	/* CURSOR */
};
	Unsgn32	bytes, pagesize;

	if (!sh_class_type[SCR_DEV_CG4] &&
	    !NewType_Class(SCR_DEV_CG4, SCR_DEV_MEM8, class_cg4, 5))
          {
bad:	   close(scr->SCR_DEV_FD);
	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
	if (!sh_class_type[SCR_DEV_CG3] &&
	    !NewType_Class(SCR_DEV_CG3, SCR_DEV_MEM8, class_cg4, 5))
	       goto bad;	/* OOM OK */
#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif
	if (scr->SCR_DEPTH != 8) goto bad;
	scr->SCR_MAX_PLANE_MASK = 255;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	if (ofs) scr->SCR_VIRT_DEV = SCR_DEV_CG4;
	else scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_STROKE_FUN;
	scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_DASH_FUN;
	scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_FILL_FUN;
	scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_COPY_FUN;
	scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_GLYPH_FUN;
	scr->SCR_LINEBYTES = scr->SCR_WIDTH;
	if (ofs) ofs *= roundup(((((int)scr->SCR_LINEBYTES + 15) >> 3) &~ 1) *
				  scr->SCR_HEIGHT, pagesize);
	bytes = roundup(((scr->SCR_LINEBYTES + 1) & ~1) *
			  scr->SCR_HEIGHT, pagesize);
	if (!(scr->SCR_RAS_START = sh_fb_mmap(bytes, scr->SCR_DEV_FD, ofs)))
	   goto bad;	/* OOM OK */
	return (scr);
}

/****
 *
 * sh_cg4_open(name, scr)
 * Open CG4 screen raster
 *
 * returns:
 *   file descriptor of successfully opened FB
 *   0 = could not open
 *
 * notes:
 * recognized /dev/cgfour logical frame buffers include:
 *	/dev/cgfourX_ovl = cg4 overlay plane
 *	/dev/cgfourX_ove = cg4 overlay enable plane
 *	/dev/cgfourX_clr = cg4 color planes
 *
 *	where X is the physical device number (usually 0)
 *
 ****/
SCREEN
sh_cg4_open(name, scr)
/*    --needs--			 */
	char	*name;
FAST	SCREEN	scr;
{
/*    --calls--			 */
extern	SCREEN	sh_init_cg4();	/* initialize CG4 SCREEN object */
extern	SCREEN	sh_init_bw2();	/* initialize BW2 SCREEN object */

/*    --uses--			 */
	int	fd;
	Unsgn8	cg4_pln_grp, pln_grp_index;
	struct	fbgattr	fbd_gattr;
	struct  fbtype  fbd_type;

	cg4_pln_grp = DEFAULT_PLANES;
	if ((pln_grp_index = sh_strindex(name, "_ovl")) > 0)
	   cg4_pln_grp = OVL_PLANE;
	else if ((pln_grp_index = sh_strindex(name, "_ove")) > 0)
	   cg4_pln_grp = OVE_PLANE;
	else if ((pln_grp_index = sh_strindex(name, "_clr")) > 0)
	   cg4_pln_grp = CLR_PLANES;
/*
 * isolate just the physical device name
 */
	if (cg4_pln_grp > DEFAULT_PLANES) name[pln_grp_index] = '\0';
	if ((fd = open(name, O_RDWR, 0)) < 0)
	  {
	   Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			"\nsh_cg4_open: Unable to open device.");
	   Destroy_Obj(scr);
	   return (NULL);
	  }
	if ((cg4_pln_grp > DEFAULT_PLANES)
	    && (pln_grp_index)) name[pln_grp_index] = '_';
	if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1)
	  {
	   Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			"\nsh_cg4_open: Problem determining FBIOGTYPE.");
bad:	   close(fd);
	   Destroy_Obj(scr);
	   return (NULL);
	  }
/*
 * If ioctl responds to a get attributes request, record 'real' attributes
 */
        if (ioctl(fd, FBIOGATTR, &fbd_gattr) == -1)
           goto bad;
        scr->SCR_DEV_FD = fd;
        scr->SCR_HEIGHT = fbd_gattr.fbtype.fb_height;
        scr->SCR_WIDTH = fbd_gattr.fbtype.fb_width;
        scr->SCR_DEPTH = fbd_gattr.fbtype.fb_depth;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_MAX_PLANE_MASK = 255;
        scr->SCR_CMAP_SIZE = fbd_gattr.fbtype.fb_cmsize;
/*
 * Map the frame buffer into the process address space.
 */
	switch (fbd_gattr.fbtype.fb_type)
	  {
	   case FBTYPE_SUN4COLOR:
	   switch (cg4_pln_grp)
	     {
	      case DEFAULT_PLANES:
	      return (sh_init_cg4(scr, 2));	/* OOM OK */

	      case OVL_PLANE:
	      scr->SCR_DEPTH = 1;
	      scr->scr_depth_index = RAS_DEPTH_1;
	      scr->SCR_MAX_PLANE_MASK = 1;
	      if (scr = sh_init_bw2(scr, 0)) /* OOM OK - scr gets returned */
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;
	
	      case OVE_PLANE:
	      scr->SCR_DEPTH = 1;
	      scr->scr_depth_index = RAS_DEPTH_1;
	      scr->SCR_MAX_PLANE_MASK = 1;
	      if (scr = sh_init_bw2(scr, 1)) /* OOM OK - scr gets returned */
		  scr->SCR_PHYS_DEV = SCR_DEV_CG4;
	      break;

	      case CLR_PLANES:
	      if (scr = sh_init_cg4(scr, 2)) /* OOM OK - scr gets returned */
		  scr->SCR_VIRT_DEV = SCR_DEV_CG3;
	     }
	   break;

	   default:
	   Fatal_Internal(SH_RAS_FB_OPEN_TYPE,
			"\nsh_cg4_open: Unrecognized frame buffer type.");
	   goto bad;
	  }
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
	  case RAS_ANTI_ALIAS_SCALE:
	    return RAS_AA_SCALE ;

	  case RAS_DGA_AVAILABLE:
	    return ras->ras_screen->SCR_VIRT_DEV == SCR_DEV_CG3 ?
			RAS_DGA_CURS :
			RAS_DGA_NONE ;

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
 *
 * install_cmap(cmap)
 * Install CG4 color map. For COL_INDEX, the color map data is in
 * the cmap_data field. For COL_RGB, the color map is in static
 * array sh_red_map, sh_blue_map, sh_green_map
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
static
install_cmap(cmap)
/*    --needs--			 */
FAST	CMAP	cmap;
{
/*    --uses--			 */
FAST	SCREEN	scr;
	Unsgn8	*r, *g, *b;
	char	*name;
	Unsgn16	n, real_size;
	struct	fbcmap		sh_fbcmap;
#ifndef NO_SUNVIEW
	struct	cmschange	cmschange;
#endif /* NO_SUNVIEW */
	int	rtrnval;

	scr = cmap->cmap_screen;
	  {
	   n = cmap->CMAP_SIZE;
	   real_size = 1 << cmap->cmap_depth;
	   r = cmap->cmap_data;
	   g = r + real_size;
	   b = g + real_size;
	   name = cmapname[cmap->cmap_depth];
	  }
#ifndef NO_SUNVIEW
/*
 * If Sunview is not also running on this frame buffer load
 * color map non-cooperatively assuming color map management
 * is being handled elsewhere.
 */
	if (Get_Screen(scr, SCR_WIN_FD) == -1)
#endif /* NO_SUNVIEW */
	  {
	   sh_fbcmap.index = 0;
	   sh_fbcmap.count = real_size;
	   sh_fbcmap.red = r;
	   sh_fbcmap.green = g;
	   sh_fbcmap.blue = b;
	   rtrnval = ioctl(Get_Screen(scr, SCR_DEV_FD),
		FBIOPUTCMAP, &sh_fbcmap);
	  }
#ifndef NO_SUNVIEW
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
	   sh_adjustcmapseg (&cmschange);
	   rtrnval = ioctl(Get_Screen(scr, SCR_WIN_FD),
		WINSETCMS, &cmschange);
	  }
#endif /* NO_SUNVIEW */

/*
 * ioctl() returns 0 for success so it needs converted
 */
	if (rtrnval) return (0);
	else return (~0);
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
	Unsgn8	cg4_pln_grp, pln_grp_index;
	Unsgn8 ovl_name[FB_NAME_SIZE + 4], ove_name[FB_NAME_SIZE + 4];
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

	cg4_pln_grp = 0;
	if ((pln_grp_index =
	    sh_strindex(curs->CURS_RASTER->ras_screen->SCR_NAME, "_ovl")) > 0)
	   cg4_pln_grp = OVL_PLANE;
	else if ((pln_grp_index =
	    sh_strindex(curs->CURS_RASTER->ras_screen->SCR_NAME, "_ove")) > 0)
	   cg4_pln_grp = OVE_PLANE;
	else if ((pln_grp_index =
	    sh_strindex(curs->CURS_RASTER->ras_screen->SCR_NAME, "_clr")) > 0)
	   cg4_pln_grp = CLR_PLANES;

	if (curs->CURS_RASTER->ras_screen->SCR_VIRT_DEV == SCR_DEV_CG3)
	   cg4_pln_grp = CLR_PLANES;


/*
 * if necessary to use generic cursor code
 */
	if (cg4_pln_grp)
	  {
	   curs->curs_method = CURS_GENERIC;
	   curs->CURS_NEEDS_CUES = ~0;

/*
 * select generic cursor operators
 */
	   Set_Obj(curs, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
/*
 * initialize cursor for use with new screen raster
 */
	   if (!Install_Cursor(curs)) return (0);
	   else return (~0);
	  }
/*
 * if rendering cursor into overlay
 */
	else
	  {
	   curs->curs_method = CURS_OVERLAY;
	   curs->CURS_NEEDS_CUES = 0;
/*
 * create working rasters if necessary
 */
	   if (!(cg4_ovl_ras))
	    {	
	      strcpy(ovl_name, curs->CURS_RASTER->ras_screen->SCR_NAME);
	      strcpy(ove_name, curs->CURS_RASTER->ras_screen->SCR_NAME);
	      strcat(ovl_name, "_ovl");
	      strcat(ove_name, "_ove");
	      if (!(cg4_ovl_ras =
		    Create_Raster(RAS_SCREEN, ovl_name)))
		{
bad:		 Error_Internal(SH_CURS_INIT_BACK_RAS,
				"Set_Cursor: Can't create backing raster.");
		 curs->CURS_RASTER = NULL;
		 return (NULL);	/* OOM OK */
		}
	      Shape_Raster(cg4_ovl_ras);

	      if (!(cg4_ove_ras =
		    Create_Raster(RAS_SCREEN, ove_name)))
	         goto bad;	/* OOM OK */
	      Shape_Raster(cg4_ove_ras);

	      if (!(cg4_ove_backing_ras =
		   Create_Raster(RAS_MEMORY, NULL)))
	         goto bad;	/* OOM OK */
	      Set_Raster(cg4_ove_backing_ras, RAS_DEPTH, 1);

	      if (!(cg4_curs_ove_ctx =
		   Create_Context(CTX_GENERIC, cg4_ove_ras)))
	        {
	         curs->CURS_RASTER = NULL;
	         return (NULL);	/* OOM OK */
	        }
	     }

	   if (!curs->curs_backing_raster)
	     {
		if (!(curs->curs_backing_raster =
		    Create_Raster(RAS_MEMORY, NULL)))
	          goto bad;	/* OOM OK */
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
 * redimension backing rasters if necessary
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
	   Set_Context(sh_curs_ctx, CTX_RASTER, cg4_ovl_ras);
	   Set_Context(cg4_curs_ove_ctx, CTX_RASTER, cg4_ove_ras);
	   curs->curs_backing_is_valid = 0;	/* invalidate backing */
	  }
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
	POINT_2D p;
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
	    	    RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
			    curs->curs_backing_raster, &FB_pen);
	    	    RenderCopy(cg4_curs_ove_ctx->CTX_RASTER, FB_attrs,
			    sh_shape_curs_temp, cg4_ove_backing_ras, &FB_pen);
		  }
		else sh_shape_curs_temp->SHAPE_SIZE = 0;
	  }
	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attrs and clip */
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
	POINT_2D   p;
	FBATTR	save_attrs;
	CONTEXT	save_ctx;
FAST	SHAPE	shape, cshape;
	RASTER	srcras, dstras;

	Remove_Cursor(curs);
	save_attrs = *FB_attrs;		/* save rendering attrs */
	save_ctx = FB_ctx;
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
	FB_bcol = 0;
	FB_fill_raster = curs->CURS_IMAGE_RASTER;
        if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0) 
	  {
	   FB_rop = CTX_ROP_DRAW_INVERTED;
	   FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	  }
	else
	  {
	   FB_rop = CTX_ROP_DRAW;
	   FB_disp = 0;
	  }
	FB_rnd_shape = ((RND_FUNC **)
	    Get_Screen(cg4_ovl_ras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
	RenderShape(cg4_ovl_ras, FB_attrs, cshape);

	FB_fill_raster = curs->CURS_MASK_RASTER;
	FB_col = 1;
	FB_rop = CTX_ROP_DRAW;
	FB_disp = 0;
	FB_rnd_shape = ((RND_FUNC **)
	    Get_Screen(cg4_ove_ras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
	RenderShape(cg4_ove_ras, FB_attrs, cshape);
	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attributes */
	sh_cursor_is_visible = ~0;	/* mark cursor as visible */
	curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
}

#endif	/* SH_NO_CURSOR */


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

    /* REMINDDDJ: For now, don't do anything on startup */
    if (startup)
        return (1);

    /* might be a cg3 */
    if (scrras->ras_screen->SCR_VIRT_DEV == SCR_DEV_CG3)
	return (int) Call_Class(SCR_DEV_MEM8, CLASS_RAS, 
				RAS_OP_InitDev)(scrras, startup);

    /* truly a cg4 */

    /* Set the cursor plane to white in case it's the boot monitor */
    if (cg4_ovl_ras) {
        Set_Context(sh_curs_ctx, CTX_RASTER, cg4_ovl_ras);
        Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
        Clear_Context(sh_curs_ctx);
    }

    /*
    ** Set the cursor enable plane, in case this is the boot
    ** monitor.  
    */
    if (cg4_ove_ras) {
        Set_Context(sh_curs_ctx, CTX_RASTER, cg4_ove_ras);
        Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 1));
        Clear_Context(sh_curs_ctx);
    }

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

static	CLASS_OPER  ops_ras_cg4[RAS_OPERS] = {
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
    		NULL,     		/* copy */
(CLASS_OPER)	grab_raster,		/* op_grab */
(CLASS_OPER) 	init_device_raster,	/* init device */
};


/****
 *
 * Dispatch functions for CG4 CMAP operations
 *
 ****/
	CLASS_OPER ops_cmap_cg4[CMAP_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* print */
(CLASS_OPER) 	install_cmap,	/* install */
};

extern int sh_mem1_updatecolors_cursor();

/****
 *
 * Dispatch functions for CG4 CURSOR operations
 *
 ****/
static	CLASS_OPER ops_cursor_cg4[CURS_OPERS] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
#ifndef	SH_NO_CURSOR
(CLASS_OPER)	install_cursor,
(CLASS_OPER)	remove_cursor,
(CLASS_OPER)	display_cursor,
(CLASS_OPER) 	sh_mem1_updatecolors_cursor,
#endif	/* SH_NO_CURSOR */
};
