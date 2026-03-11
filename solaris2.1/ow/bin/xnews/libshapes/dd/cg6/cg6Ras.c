#ident "@(#)cg6Ras.c	23.97 92/10/09 SHAPES/CG6 SMI"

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


/**********
 *
 *
 *	RASCG6 - CG6 Screen raster routines
 *
 **********/
#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_SHAPE.h"
#include "sh_glyph.h"
#include "sh_draw.h"
#include "di/sh_SCR.h"
#include "di/shape.h"
#include "di/fb_render.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/trans.h"
#include "lg_SCR.h"
#include "ras.h"
#include "ctx.h"
#include "lg_trans.h"	/* for XFORM_xxx in exception handler */
#include "sh_scr_dev.h"
#include "rasRop.h"
#include "ras_mac.h"
#include <sys/types.h>
#include <sys/ioctl.h>
#ifdef SYSV
#include <sys/fbio.h>
#include <sys/unistd.h>
#else
#include <sun/fbio.h>
#endif
#include <sys/file.h>
#include <sys/mman.h>
#ifdef SYSV
#include <sys/pixrect.h>
#else
#include <pixrect/pixrect_hs.h>
#endif

#define EPS 0.01
/*
 * The only files Shapes needs below are cms.h and win_ioctl.h.  All the
 * others are needed for those two files to have all their needs defined.
 */
#ifndef NO_SUNVIEW
#include <sys/time.h>
#ifdef SYSV
#include <sys/rect.h>
#include <sys/rectlist.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#else
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#endif /* SYSV */
#endif	/* NO_SUNVIEW */

#ifndef _MAP_NEW
#define _MAP_NEW        0x80000000
#endif	/* _MAP_NEW */

#ifndef MAP_FIXED
#define	MAP_FIXED	0x10
#endif	/* MAP_FIXED */

#ifndef FBIOGXINFO
/* get GX info */
#ifdef	SYSV
#define FBIOGXINFO	_IOR('F', 39, GX_INFO)
#else	/* SYSV */
#define FBIOGXINFO	_IOR(F, 39, GX_INFO)
#endif	/* SYSV */
#endif	/* FBIOGXINFO */

static	Unsgn8	*lego_regs_base_addr;
static	Unsgn8	*lego_video_base_addr;		/* Jet only */

/* Round value up to specified granularity -- gran must be a power of two */
#define	roundup(val, gran)	((val) + (gran) - 1 & ~((gran) - 1))


#define NOT_VALID               ((RND_FUNC) NULL)
#define DISPATCH_CAST(a)        ((RND_FUNC) a)

#define FBC_RESET_CLIP(fbc, ras, rbx, rby)	\
{						\
    FBC_ST(fbc, fbc_CLIPMINY,ras->ras_clip_shape.SHAPE_YMIN - rby); \
    FBC_ST(fbc, fbc_CLIPMAXY,ras->ras_clip_shape.SHAPE_YMAX - 1 - rby); \
    FBC_ST(fbc, fbc_CLIPMINX,ras->ras_clip_shape.SHAPE_XMIN - rbx); \
    FBC_ST(fbc, fbc_CLIPMAXX,ras->ras_clip_shape.SHAPE_XMAX - 1 - rbx); \
}


/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape 		table[rop, pe]
 *	stroke_line		table[fillstyle]
 *	stroke_curve		function
 *	invalid
 *	curve_pipe		function
 *
 *	fill_shape 		table[fillstyle, rop, pe]
 *	fill_line		NULL
 *	fill_curve		function
 *	fill_pgon		table[fillstyle,shade][# edges - 3]
 *	curve_pipe		function
 *
 *	copy_raster		table[rop,pe]
 *
 *	glyph			table[fillstyle]
 */

/*
 * A Fillstyle Table is:
 *      2 bit table: {solid, texture, opaque_stippled, stippled}
 *      use Get_Context(ctx, CTX_FILL_STYLE) (masks off shade/depth bit)
 *
 * A Fillstyle+Shape Table is:
 *      3 bit table: {solid, texture, opaque_stippled, stippled,
 *                    shade, shade,   shade,           shade    }
 *      bit 2 set to indicate shading or depth cueing
 *      use ctx->CTX_FILL_STYLE (includes shade/depth bit)
 */
extern	void	sh_cg6_Area_Rect();	/* solid area clipped to rectangle */
extern	void	sh_cg6_FLRS8pg(); 	/* fill shape */
extern	void	sh_cg6_TXRSx8pg();	/* texture shape */

extern	void	sh_cg6_CPRS_8pg();	/* copy raster */

#ifndef	SH_NO_GLYPHS
extern	void	sh_cg6_FLGLs___();	/* filled glyphs */
extern	void	sh_cg6_TXGLs___();	/* textured glyphs */
extern	void	sh_cg6_STGLs___();	/* stippled glyphs */
#endif	/* SH_NO_GLYPHS */

extern	void	sh_fb_A2Ds();		/* area clipped to shape */
extern	void	sh_fb_Q2Ds();		/* quad clipped to shape */
extern	void	sh_fb_T2Ds();		/* triangle clipped to shape */
extern	void	sh_lg_curve_vec_disp();	/* curve vector dispatch setup */
extern	void	sh_lg_curve_area_disp(); /* curve area dispatch setup */

extern  void	sh_fb_render_curve_2d(); /* stroked curve rendering */
extern  void	sh_fb_edge_curve_2d();	/* filled curve rendering */
extern  void	sh_fb_Dash_Vect();	/* thin, dashed vector, rect clip */
extern	void	sh_lg_L2Drg();		/* thin, solid vector, rect clip */
extern	void	sh_lg_L2Dsg();		/* thin, solid vector, shape clip */
extern	void	sh_fb_L2Ds();		/* thin, textured vector */

/*
 * fill_shape: fill a shape with color or texture
 * This table really only depends on fill style for dispatching
 * (all combinations of ROP,PE are the same). It is in this format
 * to be consistent with other fill_shape tables so that depth-independent
 * code can dispatch them the same.
 * sh_cg6_FLRS8pg    Fill shape with solid color
 * sh_cg6_TXTS8pg    Fill shape with texture
 */
static	RND_FUNC	fill_shape[] = { /* fillstyle */
	sh_cg6_FLRS8pg,		/* solid */
	sh_cg6_TXRSx8pg,	/* textured */
	sh_cg6_TXRSx8pg,	/* opaque stippled */
	sh_cg6_TXRSx8pg };	/* stippled */

/*
 * Solid vector dispatch table
 * sh_lg_L2Drg	solid, thin vectors rendered to a single rectangle.
 *              This routine should never be called unless there is
 *		an exception because autoload is used in the vector pipeline.
 * sh_lg_L2Dsg	solid, thin vectors rendered individually to each
 *		rectangle in the clip list.
 * sh_fb_L2Ds   Textured, opaque stippled or stippled thin vectors
 *              vector shape made and filled with texture
 * sh_lg_L3DQg	solid, thin, depth-cued vectors rendered individually
 *              to each rectangle. Depth-cueing done by setting color of
 *              vector and then rendering to each rectangle in the clip list.
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */
static  RND_FUNC      vec_rect[] = { /* fillstyle, shade */
	sh_lg_L2Drg,	/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

	};

	RND_FUNC      vec_shape[] = { /* fillstyle, shade */
	sh_lg_L2Dsg,	/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

      };

/*
 * Dashed vector dispatch table
 * sh_fb_Dash_Vect    dashed, thin vectors rendered to a single rectangle.
 *              This routine should never be called unless dashing is to
 *            be done at the pixel rendering level.  This only occurs
 *            for X11 style thin dashed vectors with no fill style.
 * sh_lg_L2Dsg	solid, thin vectors rendered individually to each
 *		rectangle in the clip list.
 * sh_fb_L2Ds   Textured, opaque stippled or stippled thin vectors
 *              vector shape made and filled with texture
 * sh_lg_L3DQg	solid, thin, depth-cued vectors rendered individually
 *              to each rectangle. Depth-cueing done by setting color of
 *              vector and then rendering to each rectangle in the clip list.
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */
static  RND_FUNC      dash_rect[] = { /* fillstyle, shade */
	sh_fb_Dash_Vect,/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

	};

	RND_FUNC      dash_shape[] = { /* fillstyle, shade */
	sh_fb_Dash_Vect,/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

      };

/*
 * Area (polygon and curve-bounded region) dispatch table
 * sh_fb_Area_Shape	Fill area with color or texture and clip to a
 *			single rectangle
 * sh_fb_A2Ds		Fill area with color or texture, intersect with
 *			clip region (can be many rectangles)
 * sh_fb_A3DF		Flat shade area and clip to rectangle
 * sh_fb_A3DFs		Flat shade area and clip to complex region
 *			Flat shading is done by setting the color of the
 *			area and calling sh_fb_Area_Shape/sh_fb_A2Ds
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if shading is on.
 * In this case, the actual fill style is ignored.
 * This is a two level dispatch table. The first level of dispatching
 * is done in pathMac.h to select a polygon rendering routine based
 * on fill style and shading. The second level dispatching is done
 * right before the polygon is rendered to select a routine based
 * on the number of edges in the polygon.
 */
static	RND_FUNC	pgon_rect[] = { /* <# of edges - 3> 0 - 3 */
	sh_cg6_Area_Rect,	/* triangle */
	sh_cg6_Area_Rect,	/* quad */
	sh_cg6_Area_Rect,	/* general polygon */
	sh_cg6_Area_Rect,	/* general polygon */
};

static	RND_FUNC	pgon_shape[] = { /* <# of edges - 3> 0 - 3 */
	sh_fb_T2Ds,	/* triangle */
	sh_fb_Q2Ds,	/* quad */
	sh_fb_A2Ds,	/* general polygon */
	sh_fb_A2Ds,	/* general polygon */
};


static	RND_FUNC	*area_rect[] = { /* fill style, shade dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
	};

static	RND_FUNC	*area_shape[] = { /* fill style, shade dispatch */
	pgon_shape,		/* solid */
	pgon_shape,		/* texture */
	pgon_shape,		/* opaque stipple */
	pgon_shape,		/* stipple */
	};

static	RND_FUNC	stroke_fun[] = {
	DISPATCH_CAST(fill_shape),	   /* stroke clipped to rectangle */
	DISPATCH_CAST(vec_rect),
	sh_fb_render_curve_2d,
	NOT_VALID,
	sh_lg_curve_vec_disp,

	DISPATCH_CAST(fill_shape),	  /* stroke clipped to a shape */
	DISPATCH_CAST(vec_shape),
	sh_fb_render_curve_2d,
	NOT_VALID,
	sh_lg_curve_vec_disp,
 };

static	RND_FUNC	fill_fun[] = {
	DISPATCH_CAST(fill_shape),	  /* area clipped to rectangle */
	NOT_VALID,
	sh_fb_edge_curve_2d,
	DISPATCH_CAST(area_rect),
	sh_lg_curve_area_disp,

	DISPATCH_CAST(fill_shape),	  /* area clipped to shape */
	NOT_VALID,
	sh_fb_edge_curve_2d,
	DISPATCH_CAST(area_shape),
	sh_lg_curve_area_disp,
};

static	RND_FUNC	dash_fun[] = {
	DISPATCH_CAST(fill_shape),	   /* dash clipped to rectangle */
	DISPATCH_CAST(dash_rect),
	sh_fb_render_curve_2d,
	NOT_VALID,
	sh_lg_curve_vec_disp,

	DISPATCH_CAST(fill_shape),	  /* dash clipped to a shape */
	DISPATCH_CAST(dash_shape),
	sh_fb_render_curve_2d,
	NOT_VALID,
	sh_lg_curve_vec_disp,
 };

/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching, both are used just
 * for consistency with the generic frame buffer dispatching code.
 */
static	RND_FUNC	copy_fun[] = {
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	sh_cg6_CPRS_8pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID };

static	RND_FUNC	glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
	sh_cg6_FLGLs___,
	sh_cg6_TXGLs___,		
	sh_cg6_TXGLs___,		
	sh_cg6_STGLs___	};
#else	/* SH_NO_GLYPHS */
	NULL,
	NULL,		
	NULL,		
	NULL };
#endif	/* SH_NO_GLYPHS */

/*
 * TEC Version Path Traversal Functions
 */
extern	PATH_FUNC sh_lg_area_disp[];	/* area pipeline dispatch */
extern	PATH_FUNC sh_lg_vec_disp[];	/* thin vector pipeline dispatch */
extern	PATH_FUNC sh_lg_hol_disp[];	/* hollow vector pipeline dispatch */


static	PATH_FUNC      *path_fun[] = {
        sh_lg_vec_disp,		/* vector */
        sh_lg_area_disp,	/* area */
        sh_lg_hol_disp,		/* hollow */
	NULL,			/* padding for FBC alignment */

        };


/****
 *
 * sh_cg6_mmap(length, fd, virt_addr, phys_addr)
 * Memory maps the LEGO frame buffer into this processes address space.
 *
 ****/
Sgn8 *
sh_cg6_mmap(length, fd, virt_addr, phys_addr)
/*    --needs--			*/
	int	fd;
	Unsgn32	length;
	Sgn8	*virt_addr, *phys_addr;
{
/*    --calls--			*/
extern	Sgn8	*mmap();
/*    --uses--			*/
	Sgn32	pagesize, page_offset;
	Sgn8	*mmap_addr;

#ifdef SYSV
        pagesize = sysconf(_SC_PAGESIZE);
#else
        pagesize = getpagesize();
#endif	/* SYSV */

	length = roundup(length, pagesize);
	page_offset = (Unsgn32) phys_addr & (pagesize-1);
	phys_addr = (Sgn8 *) ((Unsgn32) phys_addr & ~(pagesize-1));

	if (phys_addr == (Sgn8 *)FBC_PHYS_ADDR)
	  {
	    if ((mmap_addr = mmap(virt_addr, length,
		PROT_READ | PROT_WRITE, MAP_PRIVATE | _MAP_NEW | MAP_FIXED,
		   fd, phys_addr)) != (Sgn8 *) -1)
			return ((Sgn8 *)(mmap_addr + page_offset));
#ifdef SH_USER
/*	else return ((Sgn8 *) -1); */
#endif /* SH_USER */
	  }


/*
 * For 4.0, calling mmap directly should always work
 */
	if ((mmap_addr = mmap(virt_addr, length, PROT_READ | PROT_WRITE,
	   MAP_SHARED | _MAP_NEW | MAP_FIXED, fd, phys_addr))
		== (Sgn8 *) -1)
	  {
/*
 * For 3.X release
 */
/*
 * mmap returns non-zero for error.
 * Should not test for < 0 as error condition.
 */
	   mmap_addr = virt_addr;
	   if (mmap(mmap_addr, length,
		PROT_READ | PROT_WRITE, MAP_SHARED, fd, phys_addr))
	          {
		     mmap_addr = NULL;
	      	     Fatal_Internal(SH_RAS_INIT_MMAP,
			"\nmmap_fb: Frame buffer mmap failed.");
		  }
	  }
	return ((Sgn8 *)(mmap_addr + page_offset));
}


/****
 *
 * sh_init_cg6(scr)
 * Initialize Lego CG6 SCREEN object.
 *
 * returns:
 *   SCREEN object on successful initialization, else NULL
 *
 ****/
SCREEN
sh_init_cg6(scr)
/*    --needs--			 */
FAST	SCREEN	scr;
{
local	Sgn8	*sh_cg6_mmap();
/*    --uses--			 */
local   CLASS_OPER ops_ras_cg6[];
local   CLASS_OPER ops_cmap[];
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;
extern	Sgn32	*sh_imm_tec;
extern  CLASS_OPER sh_Ops_Cursor_cg6[];
extern  CLASS_OPER sh_Ops_Ctx_cg6[];
extern	CLASS_OPER sh_Ops_Trans_cg6[];
extern	RND_FUNC sh_cg6_rtm_fun[];
local	PATH_FUNC *path_fun[];
	Unsgn8	*virt_addr;
	Unsgn32	pagesize;
	Unsgn32 dfb_size;
	Unsgn32	cur_thc_misc;
	struct	fbgattr	fbd_gattr;
	FHC_CONFIG sh_fhc_init;
	GX_INFO gx_info;
FAST	FBC_PTR	fbc;


static	CLASS_DEF class_cg6[CLASS_LAST] = {
	{ 0, NULL },
	{ 0, NULL },			/* SCREEN */
	{ CLASS_SRAS, ops_ras_cg6 },	/* RASTER */
	{ 0, ops_cmap },		/* CMAP */
	{ 0, sh_Ops_Cursor_cg6 },	/* CURSOR */
	{ 0, sh_Ops_Trans_cg6 },	/* TRANSFORM */
	{ 0, sh_Ops_Ctx_cg6 },		/* CONTEXT */
};

	if (!sh_class_type[SCR_DEV_CG6] &&
	    !NewType_Class(SCR_DEV_CG6, SCR_DEV_MEM8, class_cg6, 7))
          {
bad:	   close(scr->SCR_DEV_FD);
bad1:	   Destroy_Obj(scr);
	   return (NULL);	/* OOM OK */
	  }
/*
 * Resize the SCREEN object to LEGO SCREEN object
 */
	if ((Get_Obj(scr, OBJ_SIZE) < sizeof(struct class_LGSCR)) &&
	    !(scr = (SCREEN) Size_Obj(scr, sizeof(struct class_LGSCR))))
	   goto bad1;


	Set_Obj(scr, OBJ_CLASS_TYPE, SCR_DEV_CG6);
	scr->SCR_PHYS_DEV = SCR_DEV_CG6;
	scr->SCR_VIRT_DEV = SCR_DEV_CG6;

#if defined(SYSV) || defined(SH_USER)
#define lrba lego_regs_base_addr
#ifdef SYSV
        pagesize = sysconf(_SC_PAGESIZE);
#else	/* SYSV */
        pagesize = getpagesize();
#endif	/* SYSV */
	if (!(lego_regs_base_addr =
	    (Unsgn8 *) malloc(roundup(sizeof(LEGO_DAC), pagesize)
		              + roundup(sizeof(struct FBC), pagesize)
		              + roundup(sizeof(LEGO_FHC), pagesize)
			      + pagesize)
             )
           )
	        goto bad; /* OOM OK */
	lrba = (Unsgn8 *)((Unsgn32)lrba-(Unsgn32)lrba%pagesize
		          +pagesize);
#undef lrba
#else	/* SYSV || SH_USER */
        pagesize = getpagesize();
	if (!(lego_regs_base_addr =
	    (Unsgn8 *) valloc(roundup(sizeof(LEGO_DAC), pagesize)
		+ roundup(sizeof(struct FBC), pagesize)
		+ roundup(sizeof(LEGO_FHC), pagesize)) ))
	        goto bad; /* OOM OK */
#endif /*SYSV || SH_USER */

    /* Retrieve flag to determine which type of cg6 we're talking to.
     *  This is backward-compatible since dev_specific[3:8] are unused
     *  in old cg6 drivers.
     */
	if (ioctl(scr->SCR_DEV_FD, FBIOGATTR, &fbd_gattr) != -1)
	  {
	   SCR_type(scr) = fbd_gattr.sattr.dev_specific[3];
	  }

	scr->SCR_ACCESSABLE_WIDTH = scr->SCR_WIDTH;
	scr->SCR_ACCESSABLE_HEIGHT = scr->SCR_HEIGHT;
	scr->SCR_LINEBYTES = scr->SCR_WIDTH;
	scr->SCR_PATH_FUN = (PATH_FUNC *) path_fun;
	scr->SCR_TRANS_FUN = sh_cg6_rtm_fun;
	scr->SCR_STROKE_FUN = stroke_fun;
	scr->SCR_DASH_FUN = dash_fun;
	scr->SCR_FILL_FUN = fill_fun;
	scr->SCR_COPY_FUN = copy_fun;
	scr->SCR_GLYPH_FUN = glyph_fun;
	virt_addr = (Unsgn8 *)
	    ((Unsgn32) lego_regs_base_addr);
	((LGSCR)scr)->lg_dac = (DAC_PTR) sh_cg6_mmap(sizeof(LEGO_DAC),
	    scr->SCR_DEV_FD, virt_addr, DAC_PHYS_ADDR);

	virt_addr = (Unsgn8 *)
	    ((Unsgn32) lego_regs_base_addr
		+ roundup(sizeof(LEGO_DAC), pagesize));
	((LGSCR)scr)->lg_fbc = fbc = (FBC_PTR) sh_cg6_mmap(sizeof(struct FBC),
		scr->SCR_DEV_FD, virt_addr, FBC_PHYS_ADDR);
	if (fbc == (FBC_PTR) -1)
		goto bad; /* OOM OK */

	sh_imm_tec = (Sgn32 *) ((Unsgn8 *) fbc);
	virt_addr = (Unsgn8 *)
	    ((Unsgn32) lego_regs_base_addr
		+ roundup(sizeof(LEGO_DAC), pagesize)
		+ roundup(sizeof(struct FBC), pagesize));

	((LGSCR)scr)->lg_fhc = (FHC_PTR) sh_cg6_mmap(sizeof(LEGO_FHC),
	    scr->SCR_DEV_FD, virt_addr, FHC_PHYS_ADDR);

	if (SCR_FHC(scr) == (FHC_PTR) -1)
		goto bad;	/* OOM OK */


	((LGSCR)scr)->lg_thc =  (THC_PTR) ((Unsgn8 *) SCR_FHC(scr));

	FBC_WAIT_WHILE_BUSY (fbc);
	FBC_ST(fbc, fbc_MISC, DEF_FBC_MISC_REG); 

	if(SCR_type(scr) == LG_Jet)
	 {
	    sh_fhc_init.i = 0;
/* Set byte ordering is Big Endian for all current cg6's (LEGO & Jet). */
	    sh_fhc_init.s.l_fhc_config_byteordr = L_FHC_CONFIG_BYTEORDR_SPARC;

/* Set scanline width in FBC. */
	    switch (scr->SCR_WIDTH) 
	      {
	        case 1024: 
		sh_fhc_init.s.l_fhc_config_res = L_FHC_CONFIG_RES_1024;
	        break;

	    	case 1152:
	        sh_fhc_init.s.l_fhc_config_res = L_FHC_CONFIG_RES_1152;
	    	break;

	    	case 1280:
		sh_fhc_init.s.l_fhc_config_res = L_FHC_CONFIG_RES_1280;
	    	break;

	    	case 1600:
		sh_fhc_init.s.l_fhc_config_res = L_FHC_CONFIG_RES_1600;
	        break;
	     }

/* Set clipping TESTX,TESTY window. This is the best performing at this time.*/
	    sh_fhc_init.s.l_fhc_config_mod_tests = L_FHC_CONFIG_ON;
	    sh_fhc_init.s.l_fhc_config_testy = L_FHC_CONFIG_TEST_4096;
	    sh_fhc_init.s.l_fhc_config_testx = L_FHC_CONFIG_TEST_4096;

/* Jet's mode is ALWAYS mc680x0. */
	    sh_fhc_init.s.l_fhc_config_mode = L_FHC_CONFIG_MODE_mc680x0;
	    FHC_ST (SCR_FHC(scr), fhc_CONFIG, sh_fhc_init.i);

/* Defined in /usr/include/pixrect/cg6thc.h in SunOS4.0.3 */
#ifndef THC_HCMISC_CURSOR_RES
#define THC_HCMISC_CURSOR_RES 0x40
#endif
/* Jet's ALWAYS uses "by-8" multiplexing for the cursro. */
	    THC_SET(SCR_THC(scr), thc_MISC, THC_HCMISC_CURSOR_RES );
/*
 * Allocate and map-in Jet's video control status register.  This is
 *  where Jet enables cursor display.
 */

#if defined(SYSV) || defined(SH_USER)
#define lvba lego_video_base_addr
	lvba = (Unsgn8 *)malloc(pagesize+pagesize);
	lvba = (Unsgn8 *)((Unsgn32)lvba-(Unsgn32)lvba%pagesize
		          +pagesize);
#undef lvba
#else   /* SYSV || SH_USER */
	    lego_video_base_addr = (Unsgn8 *) valloc(pagesize);
#endif	/* SYSV || SH_USER */
	    SCR_cursor(scr) = (Unsgn32*) sh_cg6_mmap (pagesize,
	            scr->SCR_DEV_FD, lego_video_base_addr, VCSR_PHYS_ADDR);
	 }

	sh_fhc_init.i = FHC_RD (SCR_FHC(scr), fhc_CONFIG);

	SCR_fbc_version(scr) = (sh_fhc_init.i >> 20) & 0xF;	

	if (SCR_fbc_version(scr) >= 9)
	  {
	    /* test for TGX font register extension */
	    FBC_ST(fbc, fbc_MISC, (DEF_FBC_MISC_REG | (1 << 28))); 
	    cur_thc_misc = FBC_RD(SCR_FBC(scr), fbc_MISC);
	    cur_thc_misc >>= 28;
	    if (cur_thc_misc)	/* set flag indicating font extension exists */
		SCR_fbc_version(scr) |= 64;
	  }

	if(SCR_type(scr) == LG_Jet)
	    dfb_size = ((scr->SCR_WIDTH * scr->SCR_HEIGHT/
		 ((unsigned int) 0x100000)) + 1) * ((unsigned int) 0x100000);
	else
	    dfb_size = roundup((scr->SCR_WIDTH * scr->SCR_HEIGHT), pagesize);

/*
 * Check for offscreen memory and hardware double buffering support
 */

	if (ioctl(scr->SCR_DEV_FD, FBIOGXINFO, &gx_info) != -1)
	 {
#ifndef	SH_USER
	    cur_thc_misc = THC_RD(SCR_THC(scr), thc_MISC);
	    cur_thc_misc &= THC_DB_MODE0;
	    THC_ST(SCR_THC(scr), thc_MISC, cur_thc_misc);
#endif	/* SH_USER */
	    scr->SCR_ACCESSABLE_WIDTH = gx_info.accessable_width;
	    scr->SCR_ACCESSABLE_HEIGHT = gx_info.accessable_height;
	    scr->SCR_LINEBYTES = gx_info.line_bytes;
	    dfb_size = roundup((scr->SCR_ACCESSABLE_WIDTH *
			        scr->SCR_ACCESSABLE_HEIGHT), pagesize);
	    if (gx_info.hdb_capable)
	      {
		Unsgn32 temp;
		scr->SCR_HAS_HDB = 1;
		dfb_size = 0x800000;	/* yes, 8 Megs */
#ifndef	SH_USER
		/* force to display buffer 0 for Sunview backward compat. */
		if ((temp = THC_RD(SCR_THC(scr),fhc_CONFIG))&FHC_BUF_DISPLAYED)
		  {
		    temp &= ~FHC_BUF_DISPLAYED;
		    THC_ST(SCR_THC(scr), fhc_CONFIG, temp);
 		  }
#endif	/* SH_USER */
	      }
	  }

	if ((scr->SCR_RAS_START = (Unsgn8 *) sh_fb_mmap(dfb_size,
	    scr->SCR_DEV_FD, DFB_PHYS_ADDR)) == 0)
		goto bad;	/* OOM OK */

        LEGO_MV_INIT(fbc);
        LEGO_VDC_INIT(fbc);
        LEGO_CLIP_INIT(fbc);
	LEGO_VDC_DIS(fbc);
	fbc->fbc_CLIPCHECK = 0;

	ASSIGN_TRANS_PT(scr, fbc, LEGO_MV_RD_LOC);
/*
 * Load identity into MV, both XREND and IDENT.
 */
	SCR_mv_rend(scr) = LEGO_IDENT_LOC;
	TEC_ST(fbc, tec_MV_FORMAT, (L_MV_MTX_3X2 | LEGO_XREND_LOC));
	sh_lg_load_ident(scr, LEGO_XREND_LOC);
	sh_lg_load_ident(scr, LEGO_IDENT_LOC);
	SCR_trans_key(scr) = 0;
/*
 * Initialize raster cache if this board has significant offscreen memory
 */

/****UNCOMMENT TO TEST RASTER CACHING ON NORMAL LEGO*****/
/***************REMOVE FOR FINAL PRODUCT*****************/
/*	scr->SCR_HEIGHT = 512;  			*/
/********************************************************/

	((LGSCR)scr)->rache = NULL;

#ifndef SH_USER
	if (scr->SCR_ACCESSABLE_HEIGHT - scr->SCR_HEIGHT > (unsigned int) 64)	  {
	    if (sh_cg6_rache_init(scr))
	      {
		if (!sh_rache_scr0)
		  {
		    sh_rache_scr0 = scr;
		    sh_cg6_rache_enable(scr);
		  }
		else if (!sh_rache_scr1)
		  {
		    sh_rache_scr1 = scr;
		    sh_cg6_rache_enable(scr);
		  }
		else
		  {
		    sh_cg6_rache_enable(scr);
		  }
	      }
	  }
#else /* SH_USER */
	if (scr->SCR_ACCESSABLE_HEIGHT - scr->SCR_HEIGHT > 64)
	  {
	    if (!sh_rache_scr0)
	      {
		sh_rache_scr0 = scr;
	      }
	    else if (!sh_rache_scr1)
	      {
		sh_rache_scr1 = scr;
	      }
	  }
#endif /* SH_USER */

	((LGSCR)scr)->SCR_DB_RAS_COUNT = 0;

	THC_SET(SCR_THC(scr), thc_MISC, THC_VIDEO_ENABLE);

	return (SCREEN) scr;
}


/****
 *
 * Destroy_Raster(ras)
 * Destroy device specific raster related stuff.
 *
 ****/
static void
destroy_raster(ras)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to destroy */
{
#ifndef	SH_USER
	if (ras->RAS_CACHED) sh_cg6_rache_dealloc(ras, NULL);
#endif	/* SH_USER */
	if (Get_Raster(ras, RAS_SHARED_RETAINED))
	    Set_Raster(ras, RAS_SHARED_RETAINED, 0);
	if (Get_Raster(ras, RAS_SHARED_PIXMAP))
	    Set_Raster(ras, RAS_SHARED_PIXMAP, 0);
	if (ras->RAS_DOUBLE_BUFFERED)
	    Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);
#ifdef	SH_USER
	ras->RAS_CACHED = 0;
#endif	/* SH_USER */
}


/****
 *
 * Get_Raster(ras, attr)
 * Get device specific raster attribute.
 *
 * Set_Raster(ras, attr, val)
 * Set device specific raster attribute.
 *
 * Raster Attributes are:
 *   RAS_WIN_FD
 *   RAS_WIN_GRAB
 *   RAS_VSYNC		wait for vertical blank
 *   RAS_SCR_HAS_HDB	raster screen has hardware double buffer support
 *   RAS_SCR_DB_RAS_COUNT raster screen double buffered raster count
 *   RAS_SCR_VISIBLE_BUFFER raster screen currently visible video buffer
 * 
 *
 ****/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{

	switch (attr)
       {
        case RAS_WIN_FD:
	return (Get_Screen(ras->ras_screen, SCR_WIN_FD));

/*
 * wait for fbc idle before syncing
 */
	case RAS_VSYNC:
	FBC_WAIT_WHILE_BUSY (SCR_FBC(ras->ras_screen));
	FBC_WAIT_FOR_VBLANK (SCR_FBC(ras->ras_screen));
	return (0);

	case RAS_SCR_HAS_HDB:
	return(ras->ras_screen->SCR_HAS_HDB);

	case RAS_SCR_DB_RAS_COUNT:
	return(ras->ras_screen->SCR_DB_RAS_COUNT);

	case RAS_SCR_VISIBLE_BUFFER:
	if (THC_RD(SCR_THC(ras->ras_screen), fhc_CONFIG) & FHC_BUF_DISPLAYED)
	    return(1);
	else return(0);

        case RAS_ANTI_ALIAS:
         return ras->RAS_ANTI_ALIAS;
 
        case RAS_ANTI_ALIAS_SCALE:
         return RAS_AA_SCALE;

	case RAS_DGA_AVAILABLE:
	  return RAS_DGA_AVAIL ;
 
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
/*    --uses--			 */
extern	SCREEN	sh_Scr_Virt[];	/* screen raster table */
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;

	if (ras == sh_imm_ras)
	  sh_imm_status = 0;	/* force immediate mode to install context */
	switch (attr)
       {
	case RAS_PLANE_ENABLE:
	ras->RAS_PLANE_ENABLE = val;
	break;
/*
 * RAS_EXTERN_CURSOR External cursor position updating.
 */
	case RAS_EXTERN_CURSOR:
	Set_Screen(ras->ras_screen, SCR_EXTERN_CURSOR, val);
	break;
/*
 * RAS_EXTERN_DB External double buffer mode.
 */
	case RAS_EXTERN_DB:
	sh_qd_init_hdb_mode1(ras, val);
	break;
/*
 * Set raster origin.
 * Translate raster clip shape to new position.
 * Clears ras_clip_area_set to indicate raster clip shape has changed
 */
        case RAS_ORG:
	ras->RAS_ORG = *((COORD_2D *) val);
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	if (ras->RAS_DB_SIBLING)
	   {
	    ras->RAS_DB_SIBLING->RAS_ORG = *((COORD_2D *) val);
	    ras->RAS_DB_SIBLING->ras_clip_area_set = 0;
	    ras->RAS_DB_SIBLING->ras_clip_key = GET_KEY();
	   }
	break;
/*
 * Set raster clip area.
 * Recompute raster clip shape. Save the key of the clip path
 * in the raster so we can later determine if the raster clip
 * path changes.
 * both a shape and a path can be used to describe the area.
 */
	case RAS_CLIP_AREA:
	{SHAPE temp = &(ras->RAS_CLIP_AREA);
	ras->ras_clip_key = GET_KEY();
	if (val)
	   {
	    if (Get_Obj(val, OBJ_BASE) == CLASS_PATH)
	      Path_Shape( temp, val, ras->RAS_AREA_STYLE);
	    else
	      Copy_Shape((SHAPE)val, temp, 0, 0);
	    ras->ras_clip_area_set = 1;
	    if (ras->RAS_DB_SIBLING)
	      {
		Copy_Shape(temp, &(ras->RAS_DB_SIBLING->RAS_CLIP_AREA), 0, 0);
		ras->RAS_DB_SIBLING->ras_clip_area_set = 1;
		ras->RAS_DB_SIBLING->ras_clip_key = ras->ras_clip_key;
	   }
	   }
	   else
	   {
	    Destroy_Shape_Data(temp);
	    ras->ras_clip_area_set = 0;
	    if (ras->RAS_DB_SIBLING)
	      {
		Destroy_Shape_Data(&(ras->RAS_DB_SIBLING->RAS_CLIP_AREA));
		ras->RAS_DB_SIBLING->ras_clip_area_set = 0;
		ras->RAS_DB_SIBLING->ras_clip_key = ras->ras_clip_key;
	   }
	   }
	break;
	}
/*
 * RAS_ANTI_ALIAS
 * Set antialiasing switch
 */
	case RAS_ANTI_ALIAS:
	ras->RAS_ANTI_ALIAS = val ? RAS_ANTI_ALIAS_ON : RAS_ANTI_ALIAS_OFF;
	break;
/*
 * RAS_CURSOR_OVERLAP
 * Set flag indicating cursor overlaps raster
 */
	case RAS_CURSOR_OVERLAP:
	ras->RAS_CURSOR_OVERLAP = val;
	break;

/*
 * RAS_SMOOTH_SCROLL
 * Set smooth scrolling switch
 */
	case RAS_SMOOTH_SCROLL:
	ras->RAS_SMOOTH_SCROLL = val ?
	  	RAS_SMOOTH_SCROLL_ON : RAS_SMOOTH_SCROLL_OFF;
	break;
/*
 * RAS_CACHE_CONTROL
 * Set raster cache control flag
 */
	case RAS_CACHE_CONTROL:
	sh_rache_control(ras, val);
	break;

/*
 * RAS_CACHE_SCR_RAS
 * Prefered raster caching screen if raster gets recached in offscreen memory
 */
	case RAS_CACHE_SCR_RAS:
	if (val)
	  {
            Assign_Obj(&(ras->rache_screen), ((RASTER)val)->ras_screen);
	  }
	else
	    Assign_Obj(&(ras->rache_screen), NULL);
	break;

/*
 * RAS_CACHED
 * Try to cache this raster in offscreen memory
 */
	case RAS_CACHED:
	if ((!ras->ras_parent) && (ras->ras_depth_index == RAS_DEPTH_8) &&
	    (!ras->RAS_CACHED))
	  {
	    if (val && (val != RAS_CACHED_ON))
	      {
		SCREEN scr = ((RASTER)val)->ras_screen;
		if (Get_Screen(scr, SCR_RACHE_ENABLED))
		    if (sh_cg6_rache_alloc(ras, scr, val))
		        break;
	      }
	    else
	      {
		if (ras->rache_screen && 
		    Get_Screen(ras->rache_screen, SCR_RACHE_ENABLED))
		  {
		    if (sh_cg6_rache_alloc(ras, ras->rache_screen, NULL))
			break;
		  }
		if (sh_rache_scr0 &&
		    Get_Screen(sh_rache_scr0, SCR_RACHE_ENABLED))
		  {
		    if (sh_cg6_rache_alloc(ras, sh_rache_scr0, NULL))
			break;
		  }
		if (sh_rache_scr1 &&
		    Get_Screen(sh_rache_scr1, SCR_RACHE_ENABLED))
		  {
		    if (sh_cg6_rache_alloc(ras, sh_rache_scr1, NULL))
			break;
		  }
	      }
	  }
	break;

/*
 * RAS_CACHE_REQUESTED
 * Set raster cache request flag
 */
	case RAS_CACHE_REQUESTED:
	ras->RAS_CACHE_REQUESTED = val ?
	  	RAS_CACHE_REQUESTED_ON : RAS_CACHE_REQUESTED_OFF;
	if ((ras->RAS_CACHE_REQUESTED) && (!ras->ras_parent) &&
	    (!ras->RAS_CACHED))
	  {
	    if (ras->rache_screen && 
		Get_Screen(ras->rache_screen, SCR_RACHE_ENABLED))
	      {
		if (sh_cg6_rache_alloc(ras, ras->rache_screen, NULL))
		    break;
	      }
	    if (sh_rache_scr0 && Get_Screen(sh_rache_scr0, SCR_RACHE_ENABLED))
	      {
		if (sh_cg6_rache_alloc(ras, sh_rache_scr0, NULL))
	            break;
	      }
	    if (sh_rache_scr1 && Get_Screen(sh_rache_scr1, SCR_RACHE_ENABLED))
	      {
		if (sh_cg6_rache_alloc(ras, sh_rache_scr1, NULL))
	            break;
	      }
	  }
	break;
/*
 * RAS_DOUBLE_BUFFERED
 * Set double buffered flag
 */
	case RAS_DOUBLE_BUFFERED:
       {
	Unsgn32	oldval = ras->RAS_DOUBLE_BUFFERED;
	RASTER	sibling;
#ifndef	wg_check_grab		/* TODO: get rid of these */
	extern	Unsgn32	*sh_wg_dummy;
#endif	/* wg_check_grab */

	if ((!Get_Raster(ras, RAS_CACHED)) &&
	    Get_Screen(ras->ras_screen, SCR_HAS_HDB))
	  {
	    ras->RAS_DOUBLE_BUFFERED = val ?
		    RAS_DOUBLE_BUFFERED_ON : RAS_DOUBLE_BUFFERED_OFF;
#ifndef	wg_check_grab		/* TODO: get rid of these */
	    if (ras->ras_lock == sh_wg_dummy) /* not a window grabbed raster */
#else
	    if (!wg_check_grab(ras))	/* not a window grabbed raster */
#endif	/* wg_check_grab */
	      {
		if (ras->RAS_DOUBLE_BUFFERED && (!oldval))
		  {
		    ras->ras_screen->SCR_DB_RAS_COUNT += 1;
		    if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 1)
			sh_qd_change_hdb_mode(ras, QD_DB_STATE1);
		    else if (Get_Screen(ras->ras_screen,SCR_DB_RAS_COUNT) == 2)
			sh_qd_change_hdb_mode(ras, QD_DB_STATE2);

		    if (ras->RAS_BUFFER == 0)
			ras->RAS_DATA =
			    Get_Screen(ras->ras_screen, SCR_RAS_START)
			        + LSC_BUF0_OFFSET;
		    else
			ras->RAS_DATA =
			    Get_Screen(ras->ras_screen, SCR_RAS_START)
			        + LSC_BUF1_OFFSET;

		  }
		if ((!ras->RAS_DOUBLE_BUFFERED) && oldval)
		  {
		    ras->ras_screen->SCR_DB_RAS_COUNT -= 1;
		    ras->RAS_DATA = Get_Screen(ras->ras_screen, SCR_RAS_START);
		    if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 1)
			sh_qd_change_hdb_mode(ras, QD_DB_STATE3);
		    if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0)
			sh_qd_change_hdb_mode(ras, QD_DB_STATE4);
		    if (sibling = ras->RAS_DB_SIBLING)
		      {
			if (sibling->RAS_DOUBLE_BUFFERED)
			    Set_Raster(sibling, RAS_DOUBLE_BUFFERED, 
				       RAS_DOUBLE_BUFFERED_OFF);
			if (sibling->RAS_DB_SIBLING)
			    Assign_Obj(&(sibling->RAS_DB_SIBLING), NULL);
			if (ras->RAS_DB_SIBLING)
			    Assign_Obj(&(ras->RAS_DB_SIBLING), NULL);
		      }
		  }
	      }
	    else	/* window grabbed raster */
	      {
		if (ras->RAS_DOUBLE_BUFFERED && (!oldval))
		  {
		    ras->ras_screen->SCR_DB_RAS_COUNT += 2;
#ifndef	SH_USER	   
		    if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 2)
		      {
			sh_qd_change_hdb_mode(ras, QD_DB_STATE1);
			sh_qd_change_hdb_mode(ras, QD_DB_STATE2);
		      }
#endif	/* SH_USER */
		    if (ras->RAS_BUFFER == 0)
			ras->RAS_DATA =
			    Get_Screen(ras->ras_screen, SCR_RAS_START)
			        + LSC_BUF0_OFFSET;
		    else
			ras->RAS_DATA =
			    Get_Screen(ras->ras_screen, SCR_RAS_START)
			        + LSC_BUF1_OFFSET;

		  }
		if ((!ras->RAS_DOUBLE_BUFFERED) && oldval)
		  {
		    ras->ras_screen->SCR_DB_RAS_COUNT -= 2;
		    ras->RAS_DATA = Get_Screen(ras->ras_screen, SCR_RAS_START);
#ifndef	SH_USER	   
		    if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0)
		      {
			sh_qd_change_hdb_mode(ras, QD_DB_STATE3);
			sh_qd_change_hdb_mode(ras, QD_DB_STATE4);
		      }
#endif	/* SH_USER */
		  }
	      }
	  }
       }
	break;
/*
 * RAS_BUFFER_READ/WRITE
 * Set which buffer to read/write for X11 access to DGA double buffered rasters
 */
	case RAS_BUFFER_READ:
	case RAS_BUFFER_WRITE:
	
	Set_Raster(ras, RAS_BUFFER, val);
	break;

/*
 * RAS_BUFFER
 * Set which buffer for a double buffered raster
 */
	case RAS_BUFFER:

	if ((!Get_Raster(ras, RAS_CACHED)) && 
	      Get_Screen(ras->ras_screen, SCR_HAS_HDB))
	  {
	    ras->RAS_BUFFER = val ? 1 : 0;
	    if (Get_Raster(ras, RAS_DOUBLE_BUFFERED))
	      {
	        if (ras->RAS_BUFFER == 0)
		    ras->RAS_DATA = Get_Screen(ras->ras_screen, SCR_RAS_START)
			+ LSC_BUF0_OFFSET;
		else
		    ras->RAS_DATA = Get_Screen(ras->ras_screen, SCR_RAS_START)
			+ LSC_BUF1_OFFSET;
		    
	      }
	  }
	break;

/*
 * RAS_SHARED_RETAINED
 * Create or destroy shared data for a retained raster
 */
	case RAS_SHARED_RETAINED:
#ifdef	WINDOWGRABBER
	if (val)
	  {
	    if (Get_Raster(ras, RAS_SHARED_RETAINED))
		break;
#ifndef	NO_RACHE
	    Set_Raster(ras, RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
#endif	/* NO_RACHE */
	    if (sh_wg_init_shared_retained(ras, val))
	      {
	        ras->RAS_SHARED_RETAINED = 1;
	        ras->RAS_SHARED = 1;
	      }
	  }
	else
	  {
	    if (!Get_Raster(ras, RAS_SHARED_RETAINED))
		break;
	    sh_wg_destroy_shared_retained(ras);
	    ras->RAS_SHARED_RETAINED = 0;
	    ras->RAS_SHARED = 0;
	  }
#endif	/* WINDOWGRABBER */
	break;

/*
 * RAS_SHARED_RETAINED_SCR_RAS
 * Set screen raster associated with shared retained raster
 */
	case RAS_SHARED_RETAINED_SCR_RAS:
#ifdef	WINDOWGRABBER
	    sh_wg_set_shared_retained_screen_ras(ras, val);
#endif	/* WINDOWGRABBER */
	break;

/*
 * RAS_SHARED_PIXMAP
 * Create or destroy shared data for a pixmap raster
 */
	case RAS_SHARED_PIXMAP:
#ifdef	WINDOWGRABBER
	if (val)
	  {
	    if (Get_Raster(ras, RAS_SHARED_PIXMAP))
		break;
#ifndef	NO_RACHE
	    Set_Raster(ras, RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
#endif	/* NO_RACHE */
	    if (sh_wg_init_shared_pixmap(ras, val))
	      {
	        ras->RAS_SHARED_PIXMAP = 1;
	        ras->RAS_SHARED = 1;
	      }
	  }
	else
	  {
	    if (!Get_Raster(ras, RAS_SHARED_PIXMAP))
		break;
	    sh_wg_destroy_shared_pixmap(ras);
	    ras->RAS_SHARED_PIXMAP = 0;
	    ras->RAS_SHARED = 0;
	  }
#endif	/* WINDOWGRABBER */
	break;

/*
 * RAS_DB_SIBLING
 * Set reference to hardware double buffered sibling raster
 */
	case RAS_DB_SIBLING:

	if (Get_Screen(ras->ras_screen, SCR_HAS_HDB))
	  Assign_Obj(&(ras->RAS_DB_SIBLING), (OBJID) val);
	break;

/*
 * RAS_WIDTH	X component of RAS_DIM
 * RAS_HEIGHT	Y component of RAS_DIM
 * RAS_ZDIM	Z component of RAS_DIM
 * RAS_DIM
 * Set dimensions of memory raster
 * If the raster is changed, raster memory is reallocated and the
 * old raster image becomes invalid. 
 * Clear current raster shape (RAS_CLIP_AREA)
 */
	case RAS_DIM:
       {
	unsigned char *new_mem;
	Unsgn32	size;
	Unsgn16 linebytes;

	if ((ras->RAS_DIM.x == ((COORD_2D *) val)->x) &&
	    (ras->RAS_DIM.y == ((COORD_2D *) val)->y))
	   break;

	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	if ((ras->RAS_CACHED) && (ras->RAS_TYPE != RAS_CHILD))
	  {
	    sh_cg6_rache_realloc(ras, sh_Scr_Virt[SCR_DEV_MEM8], 
		((COORD_2D *) val)->x, ((COORD_2D *) val)->y);
	    break;
	  }
	ras->RAS_DIM = *((COORD_2D *) val);
	if (ras->RAS_DB_SIBLING)
	   {
	    ras->RAS_DB_SIBLING->RAS_DIM = *((COORD_2D *) val);
	    ras->RAS_DB_SIBLING->ras_clip_area_set = 0;
	    ras->RAS_DB_SIBLING->ras_clip_key = GET_KEY();
	   }
	break;
       }
/*
 * RAS_AREA_STYLE
 * Set raster area style
 */
	case RAS_AREA_STYLE:
	ras->RAS_AREA_STYLE = (CTX_area_style) val;
	break;

#ifdef WGAUXDEV
      case RAS_SERVER_ONLY:
        CheckAuxDevs(ras, val);
        break;
#endif  WGAUXDEV

	default:
	return;
       }
}




/****
 *
 * color_ras(ras, col)
 * Store color in device
 *
 ****/
static void
color_ras(ras, col)
/*    --needs--			 */
	RASTER ras;
	COLOR	*col;		/* color (device dependent format) */
{
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, col);
	FBC_ST_FCOLOR(SCR_FBC(ras->ras_screen), FB_col);
}


/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on CG6 raster.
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

/* MAXS is somewhat arbitary, take 7000 just in case for antialiasing, 1600*4 */
#define MAXL (2^14)
#define MAXS 7000

static void
shape_ras(ras, shape, ctx, opt, count, xoffset, yoffset)
/*    --needs--		 */
FAST	RASTER	ras;		/* raster */
	SHAPE	shape;		/* path to display */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Unsgn32	opt;		/* options */
	Unsgn32	count;		/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
extern	Unsgn32	sh_fbc_fcol_rop[];
extern	SHAPE	sh_shape_display_temp;
static	int	save_opt;
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);
FAST	ENTRY	x, y;
	static	Static_Obj(temp_shape, static struct class_SHAPE);

	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	if (!(opt & SHAPE_REPEAT))		/* do validation? */
	  {
	   if (!(opt & SHAPE_NOCLIP))
	     {
		if (!Clip_Raster(ras, ctx))		/* validate clip */
		  {
		   save_opt = -1;
		   goto exit;
		  }
	     }
	   save_opt = opt;
	   if (!(save_opt & SHAPE_NOCLIP))
	      if (Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT))
	         save_opt |= SHAPE_RECT_CLIP;
	   if (!Get_Shape(&(ras->ras_clip_shape), SHAPE_EMPTY))
	       CHK_CURSOR_DEV(ras, ras->ras_clip_shape.SHAPE_YMIN,
		 	           ras->ras_clip_shape.SHAPE_YMAX,
		 	           ras->ras_clip_shape.SHAPE_XMIN,
		 	           ras->ras_clip_shape.SHAPE_XMAX);
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	   FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	   FBC_WAIT_WHILE_BUSY(fbc);
      	   FBC_ST_RASOFFX(fbc, 0);
      	   FBC_ST_RASOFFY(fbc, 0);
	   FBC_SELECT_BUFFER(fbc, ras);
 	   FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	   FBC_ST_FCOLOR(fbc, FB_col);
	   FBC_ST_ROP(fbc, FBC_ROP_REG_NO_OVERLAP |
		sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	   if (FB_fill_style = ctx->CTX_FILL_STYLE)
	     {
              FB_fill_style &= CTX_FILL_STIPPLED;
	      FB_fill_raster = ctx->CTX_FILL_RASTER;
	      FB_fill_origin = ctx->CTX_FILL_ORG;
	      FB_rop = ctx->CTX_ROP;
	      FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	      FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	      if (sh_lg_fill_chk(ras, FB_attrs, 1))
		  FB_fill_style = CTX_FILL_SOLID;
	     }
	   FB_rnd_shape = ((RND_FUNC **)((ras->ras_shape_clip * RND_OPERS) +
		Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		    [RND_Shape][FB_fill_style];
	  }

	if (!(save_opt & SHAPE_NOCLIP))
	   if (Get_Shape(&(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;

	switch (save_opt)
	  {
	   case 0:
	   case SHAPE_REPEAT:
	   case SHAPE_RECT_CLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   Intersect_Shape(&(ras->ras_clip_shape), shape,sh_shape_display_temp);
	   if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
	      RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_NOCLIP:
	   case SHAPE_REPEAT | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   RenderShape(ras, FB_attrs, shape);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP:
	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP | SHAPE_NOCLIP:	   
	  {
	   FAST Sgn32 i = count;
	   FAST Sgn16 *rect_list = (Sgn16 *)shape;

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   if (FB_fill_style != CTX_FILL_SOLID)
	     {
	        FAST Sgn16 ulx, uly, lrx, lry;
		FAST SHAPE clip = &(ras->ras_clip_shape);
		Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		do 
		  {
		    ulx = x + *rect_list++;
		    uly = y + *rect_list++;
		    lrx = ulx + *((Unsgn16 *)(rect_list++));
		    lry = uly + *((Unsgn16 *)(rect_list++));
		    if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		    if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		    if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		    if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		    if ((lrx > ulx) && (lry > uly))
		      { 
		        Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		        RenderShape(ras, FB_attrs, &temp_shape);
		      }
		  }
		while (--i > 0);
	     }   
	   else
	     {
		    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
		    FAST Sgn32 *rectp = (Sgn32 *)&fbc->fbc_IRECTABSX;
		    FAST Sgn32 status;
		    FAST Unsgn32 w, h;
		         Sgn16 rbx = ras->ras_base.x;
		         Sgn16 rby = ras->ras_base.y;

		FBC_ST_RASOFFXY(fbc, x - rbx, y - rby);
		FBC_ST(fbc, fbc_CLIPMINY,ras->ras_clip_shape.SHAPE_YMIN-rby);
		FBC_ST(fbc, fbc_CLIPMAXY,ras->ras_clip_shape.SHAPE_YMAX-1-rby);
		FBC_ST(fbc, fbc_CLIPMINX,ras->ras_clip_shape.SHAPE_XMIN-rbx);
		FBC_ST(fbc, fbc_CLIPMAXX,ras->ras_clip_shape.SHAPE_XMAX-1-rbx);

		--i;
		do 
		  {
		    do
		      {
			y = rect_list[1];
			x = rect_list[0];
			rectp[1] = y;
			rectp[0] = x;
			h = (Unsgn32) *( (Unsgn16 *)(rect_list+3));
			w = (Unsgn32) *( (Unsgn16 *)(rect_list+2));
			rectp[5] = h;
			rectp[4] = w;
			status = *statp;
			--i;
			rect_list += 4;
		      } while ((status | i) >= 0);
		    while (status & FBC_DRAW_STATUS_FULL)
			status = *statp;
		    /* exception occured */

		    if (status < 0)
		      {
			if (x < -MAXL)
			  {
			    w += x;
			    x = 0;
			  }
			if (y < -MAXL)
			  {
			    h += y;
			    y = 0;
			  }
			if (w > MAXL)
			  {
			    if (x < 0)
			      {
				w += x;
				x = 0;
			      }
			    if (w > MAXS) w = MAXS;
			  }
			if (h > MAXL)
			  {
			    if (y < 0)
			      {
				h += y;
				y = 0;
			      }
			    if (h > MAXS) h = MAXS;
			  }
			rectp[1] = y;
			rectp[0] = x;
			rectp[5] = h;
			rectp[4] = w;
			status = *statp;
			while (status & FBC_DRAW_STATUS_FULL)
			    status = *statp;
		      }
		  } while (i >= 0);
	      }
	  }
	   break;

	   case SHAPE_RECTLIST:
	   case SHAPE_RECTLIST | SHAPE_NOCLIP:	   
	  {
	   FAST Sgn32 i = count;
	   FAST Sgn16 *rect_list = (Sgn16 *)shape;

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   if (FB_fill_style != CTX_FILL_SOLID)
	     {
	        FAST Sgn16 ulx, uly, lrx, lry;
		FAST SHAPE clip = &(ras->ras_clip_shape);
		Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		do 
		  {
		    ulx = x + *rect_list++;
		    uly = y + *rect_list++;
		    lrx = ulx + *((Unsgn16 *)(rect_list++));
		    lry = uly + *((Unsgn16 *)(rect_list++));
		    if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		    if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		    if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		    if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		    if ((lrx > ulx) && (lry > uly))
		      { 
		        Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		        Intersect_Shape(clip, &temp_shape,
						sh_shape_display_temp);
		        if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
		    	    RenderShape(ras, FB_attrs, sh_shape_display_temp);
		      }
		  }
		while (--i > 0);
	     }   
	   else
	     {
		FAST ENTRY *sptr;
		FAST Sgn32 status;
		FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
		FAST Sgn32 *rectp = (Sgn32 *)&fbc->fbc_IRECTABSX;
		FAST Unsgn16	w, h;
	             Sgn16 rbx = ras->ras_base.x;
		     Sgn16 rby = ras->ras_base.y;
	        
		FBC_ST_RASOFFXY(fbc, x - rbx, y - rby);
		do
		  {
		    y = rect_list[1];
		    x = rect_list[0];
		    rectp[1] = y;
		    rectp[0] = x;
		    h = *( (Unsgn16 *)(rect_list+3));
		    w = *( (Unsgn16 *)(rect_list+2));
		    rectp[5] = h;
		    rectp[4] = w;
		    rect_list += 4;
        	    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		    while (*sptr != Y_EOL)
	  	      {
	   		FBC_ST(fbc,fbc_CLIPMINY, *sptr++ - rby);
	   		FBC_ST(fbc,fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   		while (*sptr != X_EOL)
	     		  {
	      		    FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      		    FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
			    while	/* LSC bug fix */
			      (FBC_RD(fbc, fbc_STATUS) & FBC_DRAW_STATUS_FULL);
      		    	    if ((status = *statp) < 0){
         			while (status & FBC_DRAW_STATUS_FULL)
            			   status = *statp;
				if (status < 0) {
				    x = *(rect_list-4);
				    y = *(rect_list-3);
				    w = *( (Unsgn16 *)(rect_list-2));
				    h = *( (Unsgn16 *)(rect_list-1));
				    if (x < -MAXL) {
					w += x;
					x = 0;
				    }
				    if (y < -MAXL){
					h += y;
					y = 0;
				    }
				    if (w > (unsigned int) MAXL){
					if (x < 0){
					    w += x;
					    x = 0;
					}
					if (w > MAXS) w = MAXS;
				    }
				    if (h > (unsigned int) MAXL){
					if (y < 0){
					    h += y;
					    y = 0;
				    	}
					if (h > MAXS) h = MAXS;
				    }
				    rectp[1] = y;
				    rectp[0] = x;
				    rectp[5] = h;
				    rectp[4] = w;
				    status = *statp;
				    while (status & FBC_DRAW_STATUS_FULL)
					status = *statp;
				}
			    }
	      		    if (status & FBC_DRAW_VISIBLE) goto nxtrect;
	     		  }    
	   		sptr++;
		      }
nxtrect:	    ;
		  }
		while (--i > 0);
	     }
	  }
	   break;

	   case SHAPE_RECT_CLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_DEVICE:
	  {
	   FAST SHAPE clip = &(ras->ras_clip_shape);

           if (!Get_Shape(shape, SHAPE_RECT) || 
	       (shape->SHAPE_XMIN < clip->SHAPE_XMIN) ||
	       (shape->SHAPE_YMIN < clip->SHAPE_YMIN) ||
	       (shape->SHAPE_XMAX > clip->SHAPE_XMAX) ||
	       (shape->SHAPE_YMAX > clip->SHAPE_YMAX))
	      goto devclip;
	  }

	   case SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   RenderShape(ras, FB_attrs, shape);
	   break;

	   case SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_DEVICE:
devclip:
	   Intersect_Shape(&(ras->ras_clip_shape),shape,sh_shape_display_temp);
	   if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
	      RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   break;

	  }
exit:	wg_unlock(ras);
	Unlock_Cursor;
}


/****
 *
 * Vectors_Raster(ras, ctx, vect_list, count, type, xoffset, yoffset);
 * Display_Vectors(ctx, vect_list, count, type, xoffset, yoffset);
 *
 * Display untransformed vectors on CG6 raster.  
 * 
 * vect_list is a list of signed 16 bit x,y pairs.
 * count is the total number of vertices or segments.
 * types are: 0 = absolute polyline with first vertex assumed to be abs. move.
 *	      1 = relative polyline with first vertex assumed to be abs. move.
 *	      2 = absolute line segments (move, draw, move, draw, ...).
 *	      3 = absolute rectangles (x, y, width, height, ...).
 * xoffset and yoffset are per vector offsets to adjust for X11 window borders.
 *
 ****/

static void
vectors_ras(ras, ctx, vect_list, count, type, xoffset, yoffset)
/*    --needs--		 */
FAST	RASTER	ras;		/* raster */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Sgn16	*vect_list;	/* vector list */
	Unsgn32	count;		/* total number of vertices or segments */
	Unsgn32	type;		/* type of vector list */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
extern  Unsgn32	sh_fbc_fcol_rop[];
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);
FAST	Sgn32	i, status;
FAST	ENTRY	*sptr;
	Unsgn32	low_level_dashing, too_complex = 0;
	RND_FUNC *rnd_func;

	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	if (!Clip_Raster(ras, ctx)) goto exit;	/* validate clip */

	low_level_dashing = ctx->CTX_LINE_STYLE;

	if ((type == 3) && (!Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT)))
	    too_complex = 1;

	FB_fill_style = ctx->CTX_FILL_STYLE;

	if ((ctx->CTX_LINE_SIZE > 0) || too_complex ||
	    (low_level_dashing && FB_fill_style))	/* use paths */	
	  {
	    FAST Sgn32	x, y;
	    FAST Sgn32 xoff = xoffset;
	    FAST Sgn32 yoff = yoffset;
	    FAST Sgn32  fx, fy, lx, ly;

	    i = count;
	    switch (type)
	      {
		case 0:			/* absolute polyline */
		fx = x = *vect_list++ + xoff;
		fy = y = *vect_list++ + yoff;
	        Draw_I2D(ctx, PT_MOVE, x, y);
		--i;
		do
		  {
		    x = *vect_list++ + xoff;
		    y = *vect_list++ + yoff;
	            Draw_I2D(ctx, PT_LINE, x, y);
		  }
		while (--i > 0);
		/* Check if the first and last point are the same */
		  if (fx == x && fy == y)
		    CloseSubpath(ctx);
	        break;

		case 1:			/* relative polyline */
		fx = lx = x = *vect_list++ + xoff;
		fy = ly = y = *vect_list++ + yoff;
	        Draw_I2D(ctx, PT_MOVE, x, y);
		--i;
		do
		  {
		    lx += x = *vect_list++;
		    ly += y = *vect_list++;
	            Draw_I2D(ctx, PT_LINEREL, x, y);
		  }
		while (--i > 0);
		/* Check if the first and last point are the same */
		if ( fx == lx && fy == ly)
		   CloseSubpath(ctx);
	        break;

		case 2:			/* absolute line segments */
		do
		  {
		    x = *vect_list++ + xoff;
		    y = *vect_list++ + yoff;
	            Draw_I2D(ctx, PT_MOVE, x, y);
		    x = *vect_list++ + xoff;
		    y = *vect_list++ + yoff;
	            Draw_I2D(ctx, PT_LINE, x, y);
		  }
		while (--i > 0);
		break;

		case 3:			/* absolute rectangles */
		{
		int ox = Get_Raster(ras, RAS_XORG);
		int oy = Get_Raster(ras, RAS_YORG);
		int linesize = roundfr(Get_Context(ctx, CTX_LINE_SIZE_FRACT)) * 2;
		do
		  {
		    x = *vect_list++ + xoff;
		    y = *vect_list++ + yoff;
		    lx = x + *((Unsgn16 *)(vect_list++));
		    ly = y + *((Unsgn16 *)(vect_list++));

		    /* deal with 16 bit overflow */
		    if ((lx + ox + linesize) > MAXS)
			lx = MAXS - ox - linesize;
		    if ((ly + oy + linesize) > MAXS)
			ly = MAXS - oy - linesize;

	            Draw_I2D(ctx, PT_MOVE, x, y);
	            Draw_I2D(ctx, PT_LINE, lx , y);
	            Draw_I2D(ctx, PT_LINE, lx, ly);
	            Draw_I2D(ctx, PT_LINE, x, ly);
		    Close(ctx);
		  }
		while (--i > 0);
		}
	      }
	    Set_Context(ctx, CTX_SHADE, CTX_SHADE_HOLLOW);
	    Display_Context(ctx, CTX_RENDER_FLUSH);
	    Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
	    goto exit;
	  }

	rnd_func = (ras->ras_shape_clip * RND_OPERS) +
		Get_Screen(ras->ras_screen, SCR_STROKE_FUN);

	if (low_level_dashing)
	  {
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    rnd_func = (ras->ras_shape_clip * RND_OPERS) +
		Get_Screen(ras->ras_screen, SCR_DASH_FUN);
	    FB_dash_pat = (fract *)Get_Context(ctx, CTX_LINE_PATTERN);
	    FB_dash_pat = (fract *)Get_Pat(FB_dash_pat, PAT_DATA);
	  }

	CHK_CURSOR_FLAG(ras);
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
        FB_xorg = fracti(ras->RAS_ORG.x);
	FB_yorg = fracti(ras->RAS_ORG.y);
        FB_xoff = ras->RAS_ORG.x - ras->ras_base.x;
	FB_yoff = ras->RAS_ORG.y - ras->ras_base.y;
	FBC_WAIT_WHILE_BUSY(fbc);
	FBC_SELECT_BUFFER(fbc, ras);
	FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, FB_col);
	FB_area_style = ctx->CTX_AREA_STYLE;
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FB_ctx = ctx;

	FBC_ST_ROP(fbc, FBC_ROP_REG_OVERLAP |
		sh_fbc_fcol_rop [(Unsgn32) ctx->CTX_ROP]);
	FB_rnd_line = ((RND_FUNC **) rnd_func)
		[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];

	if (FB_fill_style)
	  {
	    FB_fill_raster = ctx->CTX_FILL_RASTER;
	    FB_fill_origin = ctx->CTX_FILL_ORG;
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    if (sh_lg_fill_chk(ras, FB_attrs, 0))
	      {
	        FB_fill_style = CTX_FILL_SOLID;
	        FB_rnd_line = ((RND_FUNC **) rnd_func)
		  [RND_Line][(Unsgn32) CTX_FILL_SOLID];
	      }
	  }

	FB_rnd_shape = ((RND_FUNC **) rnd_func) [RND_Shape][FB_fill_style];

/*
 * fill style still set only if must use software
 */
	if (FB_fill_style || low_level_dashing)
	  {
	    FAST Sgn32 x, y, lx, ly;
	    FAST Sgn32 xoff = xoffset + ras->RAS_ORG.x;
	    FAST Sgn32 yoff = yoffset + ras->RAS_ORG.y;
	    POINT_B2D  p;

	    i = count;
	    switch (type)
	      {
		case 0:			/* absolute polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		--i;
		do
		  {
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		  }
		while (--i > 0);
		break;

		case 1:			/* relative polyline */
		FB_pen.x = fracti(*vect_list++ + xoff);
		FB_pen.y = fracti(*vect_list++ + yoff);
		--i;
		do
		  {
		    p.x = FB_pen.x + fracti(*vect_list++);
		    p.y = FB_pen.y + fracti(*vect_list++);
		    RenderLine(ras, &p);
		    FB_pen.x = p.x;
		    FB_pen.y = p.y;
		  }
		while (--i > 0);
		break;

		case 2:			/* absolute line segments */
		do
		  {
		    FB_pen.x = fracti(*vect_list++ + xoff);
		    FB_pen.y = fracti(*vect_list++ + yoff);
		    p.x = fracti(*vect_list++ + xoff);
		    p.y = fracti(*vect_list++ + yoff);
		    RenderLine(ras, &p);
		  }
		while (--i > 0);
	      	break;

		case 3:			/* absolute rectangles */
		{
		int linesize=roundfr(Get_Context(ctx, CTX_LINE_SIZE_FRACT))*2;
		do
		  {
		    x = *vect_list++ + xoff;
		    y = *vect_list++ + yoff;
		    lx = x + *((Unsgn16 *)(vect_list++));
		    ly = y + *((Unsgn16 *)(vect_list++));

		    /* deal with 16 bit overflow */
		    if ((lx + linesize) > MAXS)
			lx = MAXS - linesize;
		    if ((ly + linesize) > MAXS)
			ly = MAXS - linesize;

		    /* we need to do the comparison first before changing
		     * it to a fract */
		    x = fracti(x); y = fracti(y);
		    lx = fracti(lx); ly = fracti(ly);
		    
		    FB_pen.x = x;
		    FB_pen.y = y;
		    p.x = lx;
		    p.y = y;
		    RenderLine(ras, &p);
		    FB_pen.x = lx;
		    FB_pen.y = y;
		    p.x = lx;
		    p.y = ly;
		    RenderLine(ras, &p);
		    FB_pen.x = lx;
		    FB_pen.y = ly;
		    p.x = x;
		    p.y = ly;
		    RenderLine(ras, &p);
		    FB_pen.x = x;
		    FB_pen.y = ly;
		    p.x = x;
		    p.y = y;
		    RenderLine(ras, &p);
		  }
		while (--i > 0);
		}
	      }
	    goto exit;
	  }
/*
 * if we get here, then lego can do it in hardware
 */
      	FBC_ST_RASOFFXY(fbc, (FB_xoff + xoffset),
			     (FB_yoff + yoffset));

	if (Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT))
	  {					/* single rectangle clip */
	    	 Sgn16 rbx = ras->ras_base.x;
		 Sgn16 rby = ras->ras_base.y;

	    FBC_ST(fbc, fbc_CLIPMINY,ras->ras_clip_shape.SHAPE_YMIN - rby);
	    FBC_ST(fbc, fbc_CLIPMAXY,ras->ras_clip_shape.SHAPE_YMAX - 1 - rby);
	    FBC_ST(fbc, fbc_CLIPMINX,ras->ras_clip_shape.SHAPE_XMIN - rbx);
	    FBC_ST(fbc, fbc_CLIPMAXX,ras->ras_clip_shape.SHAPE_XMAX - 1 - rbx);
	    i = count;
	    switch(type)
	      {
		case 0:			/* absolute polyline */
		{/*2 at a time vectors works only for non dest dependent ROPs*/
/*		if ((i >= 3) && (ctx->CTX_ROP == CTX_ROP_DRAW) &&
		    (((int)vect_list & 3L) == 0) &&
		    (SCR_fbc_version(ras->ras_screen) >= 9))
		  {
		    FAST Sgn32 x0, y0, x1, y1, status;
		    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
		    FAST Sgn32 *pointp = (Sgn32 *)&(fbc->fbc_IPOINTABSX);

		    y0 =  *(vect_list+1);
		    x0 =  *vect_list;
		    y1 =  *(vect_list+3);
		    x1 =  *(vect_list+2);
		    pointp[1] = y0;
		    pointp[0] = x0;
		    y0 = *(vect_list+5);
		    x0 = *(vect_list+4);
		    i -= 2;
		    vect_list += 6;
		    do
		      {
			do
			  {
			    pointp[17] = y1;
			    pointp[16] = x1;
			    pointp[49] = y0;
			    pointp[48] = x0;
			    y1 =  *(vect_list+1);
			    x1 =  *(vect_list);
			    y0 = *(vect_list+3);
			    x0 = *(vect_list+2);
			    vect_list += 4;
			    i -= 2;
			    status = *statp;
			  } while ((status | i) >= 0);
			while (status & FBC_DRAW_STATUS_FULL) status = *statp;
			if (status < 0)
			  {
			    vect_list -= 10;
			    y0 =  *(vect_list+1);
			    x0 =  *vect_list;
			    y1 =  *(vect_list+3);
			    x1 =  *(vect_list+2);
			    pointp[1] = y0;
			    pointp[0] = x0;
			    pointp[17] = y1;
			    pointp[16] = x1;
			    status = *statp;
			    while (status & FBC_DRAW_STATUS_FULL)
				status = *statp;
			    if (status < 0)
			      {
				Sgn32 xoff = xoffset + FB_xoff;
				Sgn32 yoff = yoffset + FB_yoff;
				Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
				POINT_B2D  p;

				FB_pen.x = fracti(x0 + xoff);
				FB_pen.y = fracti(y0 + yoff);
				p.x = fracti(x1 + xoff);
				p.y = fracti(y1 + yoff);
				FBC_WAIT_WHILE_BUSY(fbc);
				/* disable overlap *
				FBC_ST(fbc, fbc_RASTEROP,
				    ((saverop & 0xFCFFFFFF) | 0x02000000));
				sh_fb_L2Ds(ras, &p);
				FBC_ST(fbc, fbc_RASTEROP, saverop);
				FBC_ST_RASOFFXY(fbc, xoff, yoff);
			        FBC_RESET_CLIP(fbc, ras, rbx, rby);
			      }
			    y0 = *(vect_list+5);
			    x0 = *(vect_list+4);
			    y1 = *(vect_list+7);
			    x1 = *(vect_list+6);
			    pointp[1] = y0;
			    pointp[0] = x0;
			    pointp[17] = y1;
			    pointp[16] = x1;
			    status = *statp;
			    while (status & FBC_DRAW_STATUS_FULL)
				status = *statp;
			    if (status < 0)
			      {
				Sgn32 xoff = xoffset + FB_xoff;
				Sgn32 yoff = yoffset + FB_yoff;
				Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
				POINT_B2D  p;

				FB_pen.x = fracti(x0 + xoff);
				FB_pen.y = fracti(y0 + yoff);
				p.x = fracti(x1 + xoff);
				p.y = fracti(y1 + yoff);
				FBC_WAIT_WHILE_BUSY(fbc);
				/* disable overlap *
				FBC_ST(fbc, fbc_RASTEROP,
				    ((saverop & 0xFCFFFFFF) | 0x02000000));
				sh_fb_L2Ds(ras, &p);
				FBC_ST(fbc, fbc_RASTEROP, saverop);
				FBC_ST_RASOFFXY(fbc, xoff, yoff);
			        FBC_RESET_CLIP(fbc, ras, rbx, rby);
			      }
		    	    vect_list += 6;
			    y0 = *(vect_list-1);
			    x0 = *(vect_list-2);
			    pointp[1] = y0;
			    pointp[0] = x0;
			    y1 =  *(vect_list+1);
			    x1 =  *(vect_list);
			    y0 = *(vect_list+3);
			    x0 = *(vect_list+2);
		            vect_list += 4;
			  }
		      }
		    while (i >= 0);

		    if ((count & 1) == 0) /* handle even count case *
		      {
			pointp[17] = y1;
			pointp[16] = x1;
			status = *statp;
			while (status & FBC_DRAW_STATUS_FULL) status = *statp;
			if (status < 0)
			  {
			    Sgn32 xoff = xoffset + FB_xoff;
			    Sgn32 yoff = yoffset + FB_yoff;
			    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			    POINT_B2D  p;

			    y0 = *(vect_list-1);
			    x0 = *(vect_list-2);
			    FB_pen.x = fracti(x0 + xoff);
			    FB_pen.y = fracti(y0 + yoff);
			    p.x = fracti(x1 + xoff);
			    p.y = fracti(y1 + yoff);
			    FBC_WAIT_WHILE_BUSY(fbc);
			    /* disable overlap *
			    FBC_ST(fbc, fbc_RASTEROP,
				((saverop & 0xFCFFFFFF) | 0x02000000));
			    sh_fb_L2Ds(ras, &p);
			    FBC_ST(fbc, fbc_RASTEROP, saverop);
			    FBC_ST_RASOFFXY(fbc, xoff, yoff);
			    FBC_RESET_CLIP(fbc, ras, rbx, rby);
			  }
		      }
		  }
		else
*/		  {			
		    FAST Sgn32 x, y, status;
		    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
		    FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);

		    y =  *(vect_list+1);
		    x =  *vect_list;
		    i -= 2;
		    linep[1] = y;
		    vect_list += 2;
		    linep[0] = x;
		    do
		      {
			do
			  {
			    y = *(vect_list+1);
			    i--;
			    x = *vect_list;
			    vect_list += 2;
			    linep[1] = y;
			    linep[0] = x;
			    status = *statp;
			  } while ((status | i) >= 0);
			while (status & FBC_DRAW_STATUS_FULL) status = *statp;
			if (status < 0)
			  {
			    Sgn32 xoff = xoffset + FB_xoff;
			    Sgn32 yoff = yoffset + FB_yoff;
			    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			    POINT_B2D  p;

			    FB_pen.x = fracti(*(vect_list-4) + xoff);
			    FB_pen.y = fracti(*(vect_list-3) + yoff);
			    p.x = fracti(*(vect_list-2) + xoff);
			    p.y = fracti(*(vect_list-1) + yoff);
			    /* disable overlap */
			    FBC_WAIT_WHILE_BUSY(fbc);
			    FBC_ST(fbc, fbc_RASTEROP,
				((saverop & 0xFCFFFFFF) | 0x02000000));
			    sh_fb_L2Ds(ras, &p);
			    FBC_ST(fbc, fbc_RASTEROP, saverop);
			    FBC_ST_RASOFFXY(fbc, xoff, yoff);
			    FBC_RESET_CLIP(fbc, ras, rbx, rby);
			    linep[1] = *(vect_list-1);
			    linep[0] = *(vect_list-2);			
			  }
		      }
		    while (i >= 0);
		  }
		}
		break;

		case 1:			/* relative polyline */
		{
	    	FAST Sgn32 x, y, status;
	    	FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    	FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);
		y =  *(vect_list+1);
		x =  *vect_list;
		linep[1] = y;
		i -= 2;
		linep[0] = x;
		vect_list += 2;
		linep = (Sgn32 *)&fbc->fbc_ILINERELX;
		do
		  {
		    do
		      {
			y = *(vect_list+1);
			x = *vect_list;
			linep[1] = y;
			linep[0] = x;
			status = *statp;
			vect_list += 2;
			i--;
		      } while ((status | i) >= 0);
         	    while (status & FBC_DRAW_STATUS_FULL) status = *statp;
		    /* It is too much of a performance hit to maintain the */
		    /* raster pen so if an exception occurs here,just ignore */
		    /* this vector. */
		  }
		while (i >= 0);
		}
		break;

		case 2:			/* absolute line segments */
		{
	    	FAST Sgn32 x, y, status;
	    	FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    	FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);
		if (ctx->CTX_ROP == CTX_ROP_DRAW)
		  {
		    FAST Sgn32 x1 = -32768;
		    FAST Sgn32 y1 = -32768;
		    --i;
		    do
		      {
			do
			  {
			    y =  *(vect_list+1);
			    x =  *vect_list;
			    if ((y != y1) || (x != x1)) 
			      {
				linep[1] = y;
				linep[0] = x;
			      }
			    y1 = *(vect_list+3);
			    x1 = *(vect_list+2);
			    linep[1] = y1;
			    linep[0] = x1;
			    status = *statp;
			    vect_list += 4;
			    i--;
			  } while ((status | i) >= 0);
			while (status & FBC_DRAW_STATUS_FULL) status = *statp;
			if (status < 0)
			  {
			    Sgn32 xoff = xoffset + FB_xoff;
			    Sgn32 yoff = yoffset + FB_yoff;
			    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			    POINT_B2D  p;

			    FB_pen.x = fracti(*(vect_list-4) + xoff);
			    FB_pen.y = fracti(*(vect_list-3) + yoff);
			    p.x = fracti(*(vect_list-2) + xoff);
			    p.y = fracti(*(vect_list-1) + yoff);
			    FBC_WAIT_WHILE_BUSY(fbc);
			    FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
			    sh_fb_L2Ds(ras, &p);
			    FBC_ST(fbc, fbc_RASTEROP, saverop);
			    FBC_ST_RASOFFXY(fbc, xoff, yoff);
			    FBC_RESET_CLIP(fbc, ras, rbx, rby);
			    x1 = -32768;
			    y1 = -32768;
			  }
		      }
		    while (i >= 0);
		  }
		else
		  {
		    --i;
		    do
		      {
			do
			  {
			    y =  *(vect_list+1);
			    x =  *vect_list;
			    linep[1] = y;
			    linep[0] = x;
			    vect_list += 2;
			    y = *(vect_list+1);
			    x = *vect_list;
			    linep[1] = y;
			    linep[0] = x;
			    status = *statp;
			    vect_list += 2;
			    i--;
			  } while ((status | i) >= 0);
			while (status & FBC_DRAW_STATUS_FULL) status = *statp;
			if (status < 0)
			  {
			    Sgn32 xoff = xoffset + FB_xoff;
			    Sgn32 yoff = yoffset + FB_yoff;
			    Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
			    POINT_B2D  p;

			    FB_pen.x = fracti(*(vect_list-4) + xoff);
			    FB_pen.y = fracti(*(vect_list-3) + yoff);
			    p.x = fracti(*(vect_list-2) + xoff);
			    p.y = fracti(*(vect_list-1) + yoff);
			    FBC_WAIT_WHILE_BUSY(fbc);
			    FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
			    sh_fb_L2Ds(ras, &p);
			    FBC_ST(fbc, fbc_RASTEROP, saverop);
			    FBC_ST_RASOFFXY(fbc, xoff, yoff);
			    FBC_RESET_CLIP(fbc, ras, rbx, rby);
			  }
		      }
		    while (i >= 0);
		  }
		}
		break;

		case 3:			/* absolute rectangles */
		  {

	    	    FAST Sgn32 x, y, status;
		    FAST Sgn32 x1, y1;
	    	    FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
	    	    FAST Sgn32 *linep = (Sgn32 *)&(fbc->fbc_ILINEABSX);
		    FAST Sgn32 *pointp = (Sgn32 *)&(fbc->fbc_IPOINTABSX);
		    FAST Sgn32 *quadp = (Sgn32 *)&(fbc->fbc_IQUADABSX);
			 Sgn32 xoff = xoffset + FB_xoff;
			 Sgn32 yoff = yoffset + FB_yoff;

		    --i;
		    if (ctx->CTX_ROP == CTX_ROP_DRAW)
		      {
			do
			  {
			    y =  *(vect_list+1);
			    x =  *vect_list;
			    pointp[1] = y;
			    pointp[0] = x;
			    y1 = *((Unsgn16 *) (vect_list+3));
			    x1 = *((Unsgn16 *) (vect_list+2));
			    if ((y1 > 0) || (x1 > 0))
			      {
				x1 += x;
				y1 += y;
				linep[0] = x1;
				quadp[1] = y1;
				quadp[0] = x1;			
				status = *statp;
				if (status < 0)
				  {
				    while (status & FBC_DRAW_STATUS_FULL)
					status = *statp;
				    if (status < 0)
				      {
					Unsgn32 saverop =
						FBC_RD(fbc,fbc_RASTEROP);
					POINT_B2D  p;
					int linesize =
						roundfr(Get_Context(ctx, 
						CTX_LINE_SIZE_FRACT)) * 2;

		    			/* deal with 16 bit overflow */
		    			if ((x1 + xoff + linesize) > MAXS)
						x1 = MAXS - xoff - linesize;
		    			if ((y1 + yoff + linesize) > MAXS)
						y1 = MAXS - yoff - linesize;
					
					FB_pen.x = fracti(x + xoff);
					FB_pen.y = fracti(y + yoff);
					p.x = fracti(x1 + xoff);
					p.y = fracti(y + yoff);
					FBC_WAIT_WHILE_BUSY(fbc);
					FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
					sh_fb_L2Ds(ras, &p);
					FB_pen.x = fracti(x1 + xoff);
					FB_pen.y = fracti(y + yoff);
					p.x = fracti(x1 + xoff);
					p.y = fracti(y1 + yoff);
					sh_fb_L2Ds(ras, &p);
					FBC_ST(fbc, fbc_RASTEROP, saverop);
					FBC_ST_RASOFFXY(fbc, xoff, yoff);
					FBC_RESET_CLIP(fbc, ras, rbx, rby);
					linep[1] = y1;
					linep[0] = x1;
				      }
				  }
				linep[1] = y1;
				linep[0] = x;
				quadp[1] = y;
				status = *statp;
				if (status < 0)
				  {
				    while (status & FBC_DRAW_STATUS_FULL)
					status = *statp;
				    if (status < 0)
				      {
					Unsgn32	saverop =
						    FBC_RD(fbc, fbc_RASTEROP);
					POINT_B2D  p;
					int linesize =
						roundfr(Get_Context(ctx, 
						CTX_LINE_SIZE_FRACT)) * 2;

		    			/* deal with 16 bit overflow */
		    			if ((x1 + xoff + linesize) > MAXS)
						x1 = MAXS - xoff - linesize;
		    			if ((y1 + yoff + linesize) > MAXS)
						y1 = MAXS - yoff - linesize;

					FB_pen.x = fracti(x1 + xoff);
					FB_pen.y = fracti(y1 + yoff);
					p.x = fracti(x + xoff);
					p.y = fracti(y1 + yoff);
					FBC_WAIT_WHILE_BUSY(fbc);
					FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
					sh_fb_L2Ds(ras, &p);
					FB_pen.x = fracti(x + xoff);
					FB_pen.y = fracti(y1 + yoff);
					p.x = fracti(x + xoff);
					p.y = fracti(y + yoff);
					sh_fb_L2Ds(ras, &p);
					FBC_ST(fbc, fbc_RASTEROP, saverop);
					FBC_ST_RASOFFXY(fbc, xoff, yoff);
					FBC_RESET_CLIP(fbc, ras, rbx, rby);
					linep[1] = y;
					linep[0] = x;
				      }
				  }
			      }
			    else
			      {
				status = *statp;
				if (status < 0)
				  {
				    while (status & FBC_DRAW_STATUS_FULL)
					status = *statp;
				  }
			      }
			    vect_list += 4;
			    i--;
			  } while (i >= 0);
		      }
		    else
		      {
			do
			  {
			    y =  *(vect_list+1);
			    x =  *vect_list;
			    pointp[1] = y;
			    pointp[0] = x;
			    y1 = y + *((Unsgn16 *) (vect_list+3));
			    x1 = x + *((Unsgn16 *) (vect_list+2));
			    linep[0] = x1;
			    quadp[1] = y1;
			    quadp[0] = x1;			
			    status = *statp;
			    if (status < 0)
			      {
				while (status & FBC_DRAW_STATUS_FULL)
				    status = *statp;
				if (status < 0)
				  {
				    Unsgn32 saverop = FBC_RD(fbc,fbc_RASTEROP);
				    POINT_B2D  p;
				    int linesize =
					roundfr(Get_Context(ctx, 
					CTX_LINE_SIZE_FRACT)) * 2;

		    		    /* deal with 16 bit overflow */
		    		    if ((x1 + xoff + linesize) > MAXS)
					x1 = MAXS - xoff - linesize;
		    		    if ((y1 + yoff + linesize) > MAXS)
					y1 = MAXS - yoff - linesize;

				    FB_pen.x = fracti(x + xoff);
				    FB_pen.y = fracti(y + yoff);
				    p.x = fracti(x1 + xoff);
				    p.y = fracti(y + yoff);
				    FBC_WAIT_WHILE_BUSY(fbc);
				    FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
				    sh_fb_L2Ds(ras, &p);
				    FB_pen.x = fracti(x1 + xoff);
				    FB_pen.y = fracti(y + yoff);
				    p.x = fracti(x1 + xoff);
				    p.y = fracti(y1 + yoff);
				    sh_fb_L2Ds(ras, &p);
				    FBC_ST(fbc, fbc_RASTEROP, saverop);
				    FBC_ST_RASOFFXY(fbc, xoff, yoff);
				    FBC_RESET_CLIP(fbc, ras, rbx, rby);
				    linep[1] = y1;
				    linep[0] = x1;
				  }
			      }
			    linep[1] = y1;
			    linep[0] = x;
			    quadp[1] = y;
			    status = *statp;
			    if (status < 0)
			      {
				while (status & FBC_DRAW_STATUS_FULL)
				    status = *statp;
				if (status < 0)
				  {
				    Unsgn32	saverop =
						FBC_RD(fbc, fbc_RASTEROP);
				    POINT_B2D  p;
				    int linesize =
					roundfr(Get_Context(ctx, 
					CTX_LINE_SIZE_FRACT)) * 2;

		    		    /* deal with 16 bit overflow */
		    		    if ((x1 + xoff + linesize) > MAXS)
					x1 = MAXS - xoff - linesize;
		    		    if ((y1 + yoff + linesize) > MAXS)
					y1 = MAXS - yoff - linesize;

				    FB_pen.x = fracti(x1 + xoff);
				    FB_pen.y = fracti(y1 + yoff);
				    p.x = fracti(x + xoff);
				    p.y = fracti(y1 + yoff);
				    FBC_WAIT_WHILE_BUSY(fbc);
				    FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
				    sh_fb_L2Ds(ras, &p);
				    FB_pen.x = fracti(x + xoff);
				    FB_pen.y = fracti(y1 + yoff);
				    p.x = fracti(x + xoff);
				    p.y = fracti(y + yoff);
				    sh_fb_L2Ds(ras, &p);
				    FBC_ST(fbc, fbc_RASTEROP, saverop);
				    FBC_ST_RASOFFXY(fbc, xoff, yoff);
				    FBC_RESET_CLIP(fbc, ras, rbx, rby);
				    linep[1] = y;
				    linep[0] = x;
				  }
			      }
			    vect_list += 4;
			    i--;
			  } while (i >= 0);
		      }
		  }
	      }
	  }
	else 	/* complex clip */
	  {
	    Sgn16 rbx = ras->ras_base.x;
	    Sgn16 rby = ras->ras_base.y;
	    i = count;
	    switch(type)
	      {
		case 0:			/* absolute polyline */
		FBC_ST(fbc, fbc_ILINEABSY, *(vect_list+1));
		FBC_ST(fbc, fbc_ILINEABSX, *vect_list);
		vect_list += 2;
		--i;
		do
		  {
		    FBC_ST(fbc, fbc_ILINEABSY, *(vect_list+1));
		    FBC_ST(fbc, fbc_ILINEABSX, *vect_list);
		    vect_list += 2;
        	    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		    while (*sptr != Y_EOL)
	  	      {
	   		FBC_ST(fbc, fbc_CLIPMINY, *sptr++ - rby);
	   		FBC_ST(fbc, fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   		while (*sptr != X_EOL)
	     		  {
	      		    FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      		    FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
      		    	    if ((status = FBC_RD((fbc), fbc_DRAWSTATUS)) < 0)
        	      	      {
         			while (status & FBC_DRAW_STATUS_FULL)
            			status = FBC_RD((fbc), fbc_DRAWSTATUS);
		      	      }
			    if (status < 0)
			      {
				Sgn32 xoff = xoffset + FB_xoff;
				Sgn32 yoff = yoffset + FB_yoff;
				Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
				POINT_B2D  p;

				FB_pen.x = fracti(*(vect_list-4) + xoff);
				FB_pen.y = fracti(*(vect_list-3) + yoff);
				p.x = fracti(*(vect_list-2) + xoff);
				p.y = fracti(*(vect_list-1) + yoff);
				FBC_WAIT_WHILE_BUSY(fbc);
				FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
				sh_fb_L2Ds(ras, &p);
				FBC_ST(fbc, fbc_RASTEROP, saverop);
      				FBC_ST_RASOFFXY(fbc, xoff, yoff);
		    		FBC_ST(fbc, fbc_ILINEABSY, *(vect_list-1));
		    		FBC_ST(fbc, fbc_ILINEABSX, *(vect_list-2));
				goto nxtabsline;
			      }
	      		    if (status & FBC_DRAW_VISIBLE) goto nxtabsline;
	     		  }    
	   		sptr++;
		      }
nxtabsline:	    ;
		  }
		while (--i > 0);
		break;

		case 1:			/* relative polyline */
		FBC_ST(fbc, fbc_ILINEABSY, *(vect_list+1));
		FBC_ST(fbc, fbc_ILINEABSX, *vect_list);
		vect_list += 2;
		--i;
		do
		  {
		    FBC_ST(fbc, fbc_ILINERELY, *(vect_list+1));
		    FBC_ST(fbc, fbc_ILINERELX, *vect_list);
		    vect_list += 2;
        	    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		    while (*sptr != Y_EOL)
	  	      {
	   		FBC_ST(fbc, fbc_CLIPMINY, *sptr++ - rby);
	   		FBC_ST(fbc, fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   		while (*sptr != X_EOL)
	     		  {
	      		    FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      		    FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
      		    	    if ((status = FBC_RD((fbc), fbc_DRAWSTATUS)) < 0)
        	      	      {
         			while (status & FBC_DRAW_STATUS_FULL)
            			status = FBC_RD((fbc), fbc_DRAWSTATUS);
		      	      }
		    /* It is too much of a performance hit to maintain the */
		    /* raster pen so if an exception occurs here,just ignore */
		    /* this vector. */
	      		    if (status & FBC_DRAW_VISIBLE) goto nxtrelline;
	     		  }    
	   		sptr++;
		      }
nxtrelline:	    ;
		  }
		while (--i > 0);
		break;

		case 2:			 /* absolute line segments */
		do
		  {
		    FBC_ST(fbc, fbc_ILINEABSY, *(vect_list+1));
		    FBC_ST(fbc, fbc_ILINEABSX, *vect_list);
		    vect_list += 2;
		    FBC_ST(fbc, fbc_ILINEABSY, *(vect_list+1));
		    FBC_ST(fbc, fbc_ILINEABSX, *vect_list);
		    vect_list += 2;
        	    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		    while (*sptr != Y_EOL)
	  	      {
	   		FBC_ST(fbc, fbc_CLIPMINY, *sptr++ - rby);
	   		FBC_ST(fbc, fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   		while (*sptr != X_EOL)
	     		  {
	      		    FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      		    FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
      		    	    if ((status = FBC_RD((fbc), fbc_DRAWSTATUS)) < 0)
        	      	      {
         			while (status & FBC_DRAW_STATUS_FULL)
            			status = FBC_RD((fbc), fbc_DRAWSTATUS);
		      	      }
			    if (status < 0)
			      {
				Sgn32 xoff = xoffset + FB_xoff;
				Sgn32 yoff = yoffset + FB_yoff;
				Unsgn32	saverop = FBC_RD(fbc, fbc_RASTEROP);
				POINT_B2D  p;

				FB_pen.x = fracti(*(vect_list-4) + xoff);
				FB_pen.y = fracti(*(vect_list-3) + yoff);
				p.x = fracti(*(vect_list-2) + xoff);
				p.y = fracti(*(vect_list-1) + yoff);
				FBC_WAIT_WHILE_BUSY(fbc);
				FBC_ST(fbc, fbc_RASTEROP,
					((saverop & 0xFCFFFFFF) | 0x02000000));
				sh_fb_L2Ds(ras, &p);
				FBC_ST(fbc, fbc_RASTEROP, saverop);
      				FBC_ST_RASOFFXY(fbc, xoff, yoff);
				goto nxtseg;
			      }
	      		    if (status & FBC_DRAW_VISIBLE) goto nxtseg;
	     		  }    
	   		sptr++;
		      }
nxtseg:		    ;
		  }
		while (--i > 0);
	     }
	  }
exit:	wg_unlock(ras);
	Unlock_Cursor;
}



/****
 *
 * Points_Raster(ctx, points, npoints, xoffset, yoffset)
 *
 *
 ****/
static void
points_ras(ctx, points, npoints, xoffset, yoffset)
/*    --needs--		 */
FAST 	CONTEXT ctx;
FAST	Sgn16	*points;
FAST	Sgn32	npoints;
	Sgn32	xoffset, yoffset;	/* border width */
{
extern	Unsgn32	sh_fbc_fcol_rop[];
extern	Unsgn32	sh_fbc_18_stipple_rop[];
extern	SHAPE	sh_shape_display_temp;
FAST 	RASTER 	ras = Get_Context(ctx, CTX_RASTER);
	SHAPE	shape;		/* path to display */
FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);
FAST	ENTRY	x, y;
	static	Static_Obj(temp_shape, static struct class_SHAPE);

	Lock_Cursor;
	wg_lock(ras);				/* lock if grabbed window */
	if (!Clip_Raster(ras, ctx)) goto exit;
	if (Get_Shape(&(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;

	CHK_CURSOR_DEV(ras, ras->ras_clip_shape.SHAPE_YMIN,
			    ras->ras_clip_shape.SHAPE_YMAX,
			    ras->ras_clip_shape.SHAPE_XMIN,
			    ras->ras_clip_shape.SHAPE_XMAX);

	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FBC_WAIT_WHILE_BUSY(fbc);
      	FBC_ST_RASOFFX(fbc, 0);
      	FBC_ST_RASOFFY(fbc, 0);
	FBC_SELECT_BUFFER(fbc, ras);
 	FBC_ST_PLANE_MASK(fbc, ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, FB_col);
	FBC_ST_ROP(fbc, FBC_ROP_REG_OVERLAP |
		sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	if (FB_fill_style = ctx->CTX_FILL_STYLE)
	  {
            FB_fill_style &= CTX_FILL_STIPPLED;
	    FB_fill_raster = ctx->CTX_FILL_RASTER;
	    FB_fill_origin = ctx->CTX_FILL_ORG;
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    if (sh_lg_fill_chk(ras, FB_attrs, 0))
		FB_fill_style = CTX_FILL_SOLID;
	  }

	FB_rnd_shape = ((RND_FUNC **)((ras->ras_shape_clip * RND_OPERS) +
	    Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
		[RND_Shape][FB_fill_style];

	if (Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT))
	  {
	   FAST Sgn32 i = npoints;

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   if (FB_fill_style != CTX_FILL_SOLID)
	     {
	        FAST Sgn16 ulx, uly, lrx, lry;
		FAST SHAPE clip = &(ras->ras_clip_shape);
		Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		do 
		  {
		    ulx = x + points[0];
		    uly = y + points[1];
		    lrx = ulx + 1;
		    lry = uly + 1;
		    points += 2;
		    if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		    if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		    if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		    if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		    if ((lrx > ulx) && (lry > uly))
		      { 
		        Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		        RenderShape(ras, FB_attrs, &temp_shape);
		      }
		  }
		while (--i > 0);
	     }   
	   else
	     {
		FAST Sgn32 *pointp = (Sgn32 *)&fbc->fbc_IPOINTABSX;
		FAST Unsgn32 *fontp = (Unsgn32 *)&fbc->fbc_FONT;
		FAST Sgn16 *nxt_pnt = (Sgn16 *)points;
		FAST Sgn32 this_x, this_y;
	        FAST Sgn32 prev_x, prev_y;

	             Sgn16 rbx = ras->ras_base.x;
		     Sgn16 rby = ras->ras_base.y;

		FBC_ST_RASOFFXY(fbc, x - rbx, y - rby);
		FBC_ST(fbc, fbc_CLIPMINY,ras->ras_clip_shape.SHAPE_YMIN-rby);
		FBC_ST(fbc, fbc_CLIPMAXY,ras->ras_clip_shape.SHAPE_YMAX-1-rby);
		FBC_ST(fbc, fbc_CLIPMINX,ras->ras_clip_shape.SHAPE_XMIN-rbx);
		FBC_ST(fbc, fbc_CLIPMAXX,ras->ras_clip_shape.SHAPE_XMAX-1-rbx);

		FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR1);
		FBC_ST_ROP (fbc, sh_fbc_18_stipple_rop [
            	    (Unsgn32) ctx->CTX_ROP] | FBC_ROP_REG_OVERLAP);
        	FBC_SELECT_BUFFER(fbc, ras);
		FBC_ST (fbc, fbc_AUTOINCY, 0);
		FBC_ST (fbc, fbc_AUTOINCX, 0);

		prev_x = -32768;
		prev_y = -32768;

		while (i >= 8)
		  {
		    i -= 8;
		    this_y = nxt_pnt[1];
		    this_x = nxt_pnt[0];	
		    if (this_y != prev_y)
		        pointp[1] = this_y;
		    if (this_x != prev_x)
		        pointp[0] = this_x;
		    prev_y = nxt_pnt[3];
		    *fontp = 0x80000000;
		    prev_x = nxt_pnt[2];	
		    if (this_y != prev_y)
		        pointp[1] = prev_y;
		    if (this_x != prev_x)
		        pointp[0] = prev_x;
		    this_y = nxt_pnt[5];
		    *fontp = 0x80000000;
		    this_x = nxt_pnt[4];	
		    if (this_y != prev_y)
		        pointp[1] = this_y;
		    if (this_x != prev_x)
		        pointp[0] = this_x;
		    prev_y = nxt_pnt[7];
		    *fontp = 0x80000000;
		    prev_x = nxt_pnt[6];	
		    if (this_y != prev_y)
		        pointp[1] = prev_y;
		    if (this_x != prev_x)
		        pointp[0] = prev_x;
		    this_y = nxt_pnt[9];
		    *fontp = 0x80000000;
		    this_x = nxt_pnt[8];	
		    if (this_y != prev_y)
		        pointp[1] = this_y;
		    if (this_x != prev_x)
		        pointp[0] = this_x;
		    prev_y = nxt_pnt[11];
		    *fontp = 0x80000000;
		    prev_x = nxt_pnt[10];	
		    if (this_y != prev_y)
		        pointp[1] = prev_y;
		    if (this_x != prev_x)
		        pointp[0] = prev_x;
		    this_y = nxt_pnt[13];
		    *fontp = 0x80000000;
		    this_x = nxt_pnt[12];	
		    if (this_y != prev_y)
		        pointp[1] = this_y;
		    if (this_x != prev_x)
		        pointp[0] = this_x;
		    prev_y = nxt_pnt[15];
		    *fontp = 0x80000000;
		    prev_x = nxt_pnt[14];	
		    if (this_y != prev_y)
		        pointp[1] = prev_y;
		    if (this_x != prev_x)
		        pointp[0] = prev_x;
		    *fontp = 0x80000000;
		    nxt_pnt += 16;
		  }

		while (--i >= 0)
		  {
		    this_x = nxt_pnt[0];
		    this_y = nxt_pnt[1];
		    pointp[1] = this_y;
		    pointp[0] = this_x;
		    nxt_pnt += 2;
		    *fontp = 0x80000000;

		  }
	     }
	  }
	else
	  {
	   FAST Sgn32 i = npoints;

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   if (FB_fill_style != CTX_FILL_SOLID)
	     {
	        FAST Sgn16 ulx, uly, lrx, lry;
		FAST SHAPE clip = &(ras->ras_clip_shape);
		Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		do 
		  {
		    ulx = x + points[0];
		    uly = y + points[1];
		    lrx = ulx + 1;
		    lry = uly + 1;
		    points += 2;
		    if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		    if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		    if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		    if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		    if ((lrx > ulx) && (lry > uly))
		      { 
		        Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		        Intersect_Shape(clip, &temp_shape,
						sh_shape_display_temp);
		        if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
		    	    RenderShape(ras, FB_attrs, sh_shape_display_temp);
		      }
		  }
		while (--i > 0);
	     }   
	   else
	     {
		FAST ENTRY *sptr;
		FAST Sgn32 status;
		FAST Sgn32 *statp = &fbc->fbc_DRAWSTATUS;
		FAST Sgn32 *pointp = (Sgn32 *)&fbc->fbc_IPOINTABSX;
	             Sgn16 rbx = ras->ras_base.x;
		     Sgn16 rby = ras->ras_base.y;
	        
		FBC_ST_RASOFFXY(fbc, x - rbx, y - rby);
		do
		  {
		    y = points[1];
		    x = points[0];
		    pointp[1] = y;
		    pointp[0] = x;
		    points += 2;
        	    sptr = Get_Shape(&(ras->ras_clip_shape), shape_data);
		    while (*sptr != Y_EOL)
	  	      {
	   		FBC_ST(fbc,fbc_CLIPMINY, *sptr++ - rby);
	   		FBC_ST(fbc,fbc_CLIPMAXY, *(sptr++) - 1 - rby);
	   		while (*sptr != X_EOL)
	     		  {
	      		    FBC_ST(fbc, fbc_CLIPMINX, *sptr++ - rbx);
	      		    FBC_ST(fbc, fbc_CLIPMAXX, *(sptr++) - 1 - rbx);
      		    	    if ((status = *statp) < 0)
         			while (status & FBC_DRAW_STATUS_FULL)
            			   status = *statp;
	      		    if (status & FBC_DRAW_VISIBLE) goto nxtrect;
	     		  }    
	   		sptr++;
		      }
nxtrect:	    ;
		  }
		while (--i > 0);
	     }
	  }
exit:	wg_unlock(ras);
	Unlock_Cursor;
}






/****
 *
 * clear_ras(ctx)
 * Clears a LEGO raster.
 *
 ****/
static void
clear_ras(ras, ctx)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	CONTEXT ctx;
{
FAST	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
extern	Unsgn32	sh_fbc_fcol_rop[];

	Lock_Cursor;
	wg_lock(ras);
	if (Shape_Raster(ras))
	  {
	   FB_rop = CTX_ROP_DRAW;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FBC_WAIT_WHILE_BUSY(fbc);
	   FBC_SELECT_BUFFER(fbc, ras);
	   FBC_ST_PLANE_MASK(fbc, FB_plane_enable);
	   FBC_ST_FCOLOR(fbc, FB_col);
	   FBC_ST_ROP(fbc,
		FBC_ROP_REG_NO_OVERLAP | sh_fbc_fcol_rop[(Unsgn32)FB_rop]);
	   FB_rnd_shape =
	   	((RND_FUNC **) Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][0];
	   RenderShape(ras, FB_attrs, &(ras->RAS_CLIP_AREA));
	  }
	wg_unlock(ras);
	Unlock_Cursor;
}





/*****  
 *
 * Image_Raster() macro called by 'imagecanvas'.
 *
 *****/
static RASTER
image_ras(raso, rasi, ctx, odepth, gctransform, cvtransform,
                   mapi, mapo, imagekind, transfers, fillRaster,
                   red_inverse, green_inverse, blue_inverse, grey_inverse)
    RASTER      raso;
    RASTER      rasi;
    CONTEXT ctx;
    TRANSFORM   gctransform,			/* dst trans */
                cvtransform;			/* src trans */
    char  	*mapi,
               *mapo;
    int         imagekind;
    char 	*transfers;
    RASTER      fillRaster;
    char red_inverse[],
         green_inverse[],
         blue_inverse[],
         grey_inverse[];
{
    int  anti = 0;
    extern TRANSFORM sh_trans_temp;
	Lock_Cursor;
	wg_lock(raso);				/* lock if grabbed window */
	CHK_CURSOR_DEV(raso, raso->ras_clip_shape.SHAPE_YMIN,
			    raso->ras_clip_shape.SHAPE_YMAX,
			    raso->ras_clip_shape.SHAPE_XMIN,
			    raso->ras_clip_shape.SHAPE_XMAX);
	if (gctransform == 0)
	  {
	    wg_unlock(raso);
	    Unlock_Cursor;
	    return 0;
	  }
	if ((raso->RAS_ANTI_ALIAS == RAS_ANTI_ALIAS_ON) &&
	    (rasi->RAS_DEPTH == 1))
	  {
	    /* input->output */
	    Invert_Transform(sh_trans_temp, cvtransform);
	    Mul_Transform(sh_trans_temp, sh_trans_temp, gctransform);
	    if ( (sh_trans_temp->TRANS_TYPE) & TRANS_SCALE) 
	      {
		   FAST MTX_FLT *m = (MTX_FLT *)sh_trans_temp->trans_data;
		   if ( (fabs((*m)[0][0] - 0.25) <= EPS) &&
			(fabs((*m)[1][1] - 0.25) <= EPS))
		      {
		       anti = 1;
			ctx->CTX_RASTER_PEN.x = fractf((*m)[3][0]);
			ctx->CTX_RASTER_PEN.y = fractf((*m)[3][1]);
		      }
	      }
	     if (anti){
		RASTER savr = ctx->CTX_RASTER;

		ctx->CTX_RASTER = raso;
		FB_aa = 1;
		Display_Raster(rasi, ctx, 0);
		FB_aa = 0;
		ctx->CTX_RASTER = savr;
		wg_unlock(raso);
		Unlock_Cursor;
		return 0;
	     }
	  }
	wg_unlock(raso);
	Unlock_Cursor;
	FBC_WAIT_WHILE_BUSY(SCR_FBC(raso->ras_screen));
	return (RASTER) sh_fb_Image_Raster(raso, rasi, ctx, odepth, gctransform,
		   cvtransform, mapi, mapo, imagekind, transfers, fillRaster,
                   red_inverse, green_inverse, blue_inverse, grey_inverse);
}





/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes context clip shape has been completely precalculated
 * so that no further intersection is necessary with source raster.
 *
 ****/
static void
display_ras(srcras, ctx, shape)
/*    --needs--			 */
FAST	RASTER srcras;
FAST	CONTEXT ctx;
	SHAPE	shape;
{
/*    --uses--			 */
extern	SHAPE	sh_shape_temp, sh_shape_temp1;
FAST	RASTER	dstras = ctx->CTX_RASTER;
	SHAPE	tshape, srcshape, t1;
FAST	Sgn32	x, y;

	Lock_Cursor;
	wg_lock(dstras);
	if (Clip_Raster(dstras, ctx))
	  {
	    wg_lock(srcras);
	    FB_col = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	    FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
	    FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y);
	    if (FB_aa)
	    {
		FB_pen.x = frmul(FB_pen.x, fracti(RAS_AA_SCALE));
		FB_pen.y = frmul(FB_pen.y, fracti(RAS_AA_SCALE));
	    }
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
	      {
		tshape = &(dstras->ras_clip_shape);
		if (FB_aa)
		  {
		   Copy_Shape(&(dstras->ras_clip_shape), sh_shape_temp, 0, 0);
		   tshape = Scale_Shape(sh_shape_temp, RAS_AA_SCALE, RAS_AA_SCALE);
		  }
	      }
	    else
	      {
	        if (!shape)
	          {
	           if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
			    Get_Raster(srcras, RAS_WIDTH), 
			    Get_Raster(srcras, RAS_HEIGHT))))
		    {
		      wg_unlock(srcras);
		      wg_unlock(dstras);
		      Unlock_Cursor;
		      return;
		    }
		   if (FB_aa)
		    {
		     t1 = Copy_Shape(&(dstras->ras_clip_shape), 0, 0, 0);
		     t1 = Scale_Shape(t1, RAS_AA_SCALE, RAS_AA_SCALE);
	             tshape = Intersect_Shape(srcshape, t1, sh_shape_temp1);
		     Destroy_Shape(t1);
		    }else
	             tshape = Intersect_Shape(srcshape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	          }
	        else
	          {
	           Translate_Shape(shape, x, y);
		   if (FB_aa)
		    {
		     t1 = Copy_Shape(&(dstras->ras_clip_shape), 0, 0, 0);
		     t1 = Scale_Shape(t1, RAS_AA_SCALE, RAS_AA_SCALE);
	             tshape = Intersect_Shape(shape, t1, sh_shape_temp1);
		     Destroy_Shape(t1);
		    }
		    else
	            tshape = Intersect_Shape(shape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	           Translate_Shape(shape, -x, -y);
	          }
	      }
	    if (!tshape || Get_Shape(tshape, SHAPE_EMPTY))
	      {
		wg_unlock(srcras);
		wg_unlock(dstras);
		Unlock_Cursor;
		return;
	      }
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip paths.
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
	    if (FB_aa)
	      {
		clear_intersect_area(dstras, ctx, tshape);
		dstras->RAS_ORG.x = dstras->RAS_ORG.x << RAS_AA_SHIFT;
		dstras->RAS_ORG.y = dstras->RAS_ORG.y << RAS_AA_SHIFT;
		dstras->RAS_DIM.x = dstras->RAS_DIM.x << RAS_AA_SHIFT;
		dstras->RAS_DIM.y = dstras->RAS_DIM.y << RAS_AA_SHIFT;
	      }

	    if ((srcras->ras_screen != dstras->ras_screen) &&
		(srcras->ras_screen->SCR_PHYS_DEV >= SCR_DEV_CG6))
		Dispatch_Raster(srcras, 0, -1);

	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);

	    if (FB_aa)
	      {
		dstras->RAS_ORG.x = dstras->RAS_ORG.x >> RAS_AA_SHIFT;
		dstras->RAS_ORG.y = dstras->RAS_ORG.y >> RAS_AA_SHIFT;
		dstras->RAS_DIM.x = dstras->RAS_DIM.x >> RAS_AA_SHIFT;
		dstras->RAS_DIM.y = dstras->RAS_DIM.y >> RAS_AA_SHIFT;
	      }
	    wg_unlock(srcras);
	  }
	wg_unlock(dstras);
	Unlock_Cursor;
}


static
clear_intersect_area(ras, ctx, shape)
FAST	RASTER ras;
	CONTEXT ctx;
	SHAPE shape;
{
	ENTRY	*sptr;
	FAST int	x_min, x_max, y_min, y_max;
extern	Unsgn32	sh_fbc_fcol_rop[];
	FAST    FBC_PTR fbc = SCR_FBC(ras->ras_screen);


	FBC_WAIT_WHILE_BUSY(fbc);
	FBC_SELECT_BUFFER(fbc, ras);
	FBC_ST_FCOLOR(fbc, 0);		/* antialiase base pixel */
	FBC_ST_PLANE_MASK(fbc, ((Unsgn32) ctx->CTX_PLANE_ENABLE));
	FBC_ST_ROP(fbc, FBC_ROP_REG_NO_OVERLAP |sh_fbc_fcol_rop[CTX_ROP_DRAW]);

	Begin_Color_Shape_Macros(ras);

	sptr = Get_Shape(shape, shape_data);

/*
 *      Note that fbc is in non overlap mode so rightmost pixel
 *      and bottom most scanline of each shape element is not
 *      rendered by convention.
 */
        while ( (y_min = (*sptr++)) != Y_EOL)
          {
	    y_min >>= RAS_AA_SHIFT;
            y_max = (*sptr++) >> RAS_AA_SHIFT;
            x_min = (*sptr++) >> RAS_AA_SHIFT;
            x_max = (*sptr++) >> RAS_AA_SHIFT;

            Shape_Fill_Rect (x_min, y_min, x_max, y_max);
            while ((x_min = *sptr++) != X_EOL)
              {
		x_min >>= RAS_AA_SHIFT;
                x_max = (*sptr++) >> RAS_AA_SHIFT;
                Shape_Fill_Nxt_Rect (x_min, x_max);
              }
          }

	End_Color_Shape_Macros(ras);
}



/****
 *
 * Dispatch_Raster(ras, attrs, func)
 * Depth 8 raster dispatching.
 * The function is chosen from the device-specific dispatch tables.
 * Functions are:
 *
 *      RND_Shape	fill shape with color or texture
 *	RND_copy	copy raster
 *	RND_Glyph	draw glyph list
 *
 * attributes:
 *   fill_style = fill style
 *   disp = further dispatch bits based on rop and plane enable
 *   col = device dependent foreground color
 *   bcol = device dependent background color
 *   rop = raster-op
 *   plane_enable = plane enable bits
 *
 *   FB_rnd_xxx = rendering function pointers
 *
 ****/
static void
dispatch_ras(ras, attrs, func)
/*    --needs--			 */
	RASTER 	ras;
FAST	FBATTR	*attrs;
	Sgn32	func;		/* which function to set up */
{
	switch (func)
	  {
	   case RND_Shape:
	   FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape] [attrs->fill_style];
	   return;

	   case RND_Copy:
	   FB_rnd_copy = *((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_COPY_FUN))
		[attrs->disp];
	   return;

	   case RND_Glyph:
	   FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))[attrs->fill_style];
	   return;

	   default:
	   if(Get_Screen(ras->ras_screen, SCR_HAS_HDB) &&
	      (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 0))
		ras->RAS_DATA = ras->ras_screen->SCR_RAS_START;
	   FBC_WAIT_WHILE_BUSY (SCR_FBC(ras->ras_screen));
	  }
}


/****
 *
 * Write_Raster(ras, data, type)
 * Write the user's image data into the specified raster.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
write_ras(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;		/* RASTER object */
FAST    void		*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
        RASTER  	temp_ras;
        Unsgn8	 	*save_ptr;
        COORD_2D   	*dim;
	POINT_B2D	org;
	Unsgn32		width;

        if (!data) return;
	Lock_Cursor;
	wg_lock(ras);
	if (Shape_Raster(ras))
	  {
	    FB_col = 1;
	    FB_bcol = 0;
	    FB_rop = CTX_ROP_DRAW;
	    FB_plane_enable = 255;
	    FB_disp = 0;
#ifndef	ADD_OOM_CHECKS
            temp_ras = Create_Raster(RAS_MEMORY, NULL);
#else
            if (!(temp_ras = Create_Raster(RAS_MEMORY, NULL))) return(NULL);
#endif	ADD_OOM_CHECKS
	    Set_Raster(temp_ras, RAS_DEPTH, 8);
	    if (ras->ras_depth_index != RAS_DEPTH_8)
	      {
		Destroy_Obj(temp_ras);
	   	Error_Internal(SH_RAS_UNS_COMB,
		    "Write_Raster: Unsupported raster depth combination.");
		wg_unlock(ras);
		Unlock_Cursor;
		return;
	      }
	    Set_Raster(temp_ras, RAS_DIM,
                        dim = (COORD_2D *)Get_Raster(ras, RAS_DIM));
	    Point_B2D(&org, fracti(Get_Raster(ras, RAS_XORG)),
	    		    fracti(Get_Raster(ras, RAS_YORG)));
            save_ptr = temp_ras->RAS_DATA;
            temp_ras->RAS_DATA = data;
	    width = dim->x;
	    temp_ras->RAS_LINEBYTES = ((type & RAS_ALIGN_8) ?  width :
				((type & RAS_ALIGN_16) ? (width + 1) & ~1 :
                                (width + 3) & ~3));
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[0];
	    RenderCopy(ras, FB_attrs, &(ras->RAS_CLIP_AREA), temp_ras, &org);
            temp_ras->RAS_DATA = save_ptr;
            Destroy_Obj(temp_ras);
	  }
	wg_unlock(ras);
	Unlock_Cursor;
#ifdef	ADD_OOM_CHECKS
	return(1);
#endif	ADD_OOM_CHECKS
}


/****
 *
 * Store_Raster(ras, ctx)
 * Store screen area of context into raster.
 *
 ****/
static void
store_ras(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;
{
extern	SHAPE	sh_shape_temp;
FAST	RASTER	srcras;
FAST	Sgn32	x, y;
	SHAPE	shape, srcshape;

	Lock_Cursor;
	wg_lock(ctx->CTX_RASTER);
	if (Clip_Raster(ctx->CTX_RASTER, ctx) && Shape_Raster(ras))
	  {
	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = 255;
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    srcras = Get_Context(ctx, CTX_RASTER);
	    shape = &(ras->RAS_CLIP_AREA);
	    x = ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    y = ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
            FB_pen.x = x = fracti(ras->RAS_ORG.x) - x;
            FB_pen.y = y = fracti(ras->RAS_ORG.y) - y;
	    x = floorfr(x);
	    y = floorfr(y);
	    srcshape = &(srcras->ras_clip_shape);
	    Translate_Shape(srcshape, x, y);
	    shape = Intersect_Shape(srcshape, shape, sh_shape_temp);
	    Translate_Shape(srcshape, -x, -y);
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip paths
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
	    RenderCopy(ras, FB_attrs, shape, srcras, &FB_pen);
	  }
	wg_unlock(ctx->CTX_RASTER);
	Unlock_Cursor;
}


#ifndef	SH_NO_GLYPHS

/****
 *
 * Poly_Glyph(ras, ctx, gr, n, opt, org, dim)
 * Display glyph list within a context.
 *
 ****/
static void
glyph_ras(ras, ctx, gr, n, org, dim, opt)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;		/* context to display in */
	GLYPH_REF *gr;		/* glyph reference list */
	Unsgn16	n;		/* number of glyph references */
FAST	POINT_B2D *org;		/* upper left corner of bounding box */
FAST	POINT_B2D *dim;		/* pixel dimensions of bounding box */
	Unsgn32	opt;		/* optimization flags */
{
/*    --uses--			 */
extern	SHAPE	sh_shape_temp, sh_shape_temp2;
FAST	Sgn32	x, y;
	POINT_B2D o, d;
	SHAPE	clip = NULL;

	if (!n) return;
	Lock_Cursor;
	wg_lock(ras);

	if (!Clip_Raster(ras, ctx))
	  {
	   wg_unlock(ras);
	   Unlock_Cursor;
  	   return;
	  }
	FB_ctx = ctx;
/*
 * if cursor needs removed, do it
 */
	x = org->x + fracti(ras->RAS_ORG.x);
	y = org->y + fracti(ras->RAS_ORG.y);

	CHK_CURSOR_RAS(ras, y, y + dim->y, x, x + dim->x);

/*
 * if X11 image text, first clear bounding box to background color
 */
	if (opt & GLYPH_OPT_CLEAR)
	  {
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Point_B2D(&o, x + lfloorfr(((POINT_B2D *)org)->x),
			 y + lfloorfr(((POINT_B2D *)org)->y));
	   Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));

	   FB_fill_style = (int) CTX_FILL_SOLID;
	   FB_disp = 0;
	   FB_rop = CTX_ROP_DRAW;
	   FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_rnd_shape =
	   	((RND_FUNC **) Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];

#ifdef __STDC__
           switch ((int)Inside_Shape(&(ras->ras_clip_shape), &o, &d))
#else
           switch (Inside_Shape(&(ras->ras_clip_shape), &o, &d))
#endif
	     {
	      case SHAPE_INSIDE:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if (!Get_Shape(sh_shape_temp, SHAPE_EMPTY))
		 RenderShape(ras, FB_attrs, sh_shape_temp);
	      break;

	      case SHAPE_TOUCH:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      clip = Intersect_Shape(&(ras->ras_clip_shape), sh_shape_temp,
					sh_shape_temp2);
	      if (clip && !Get_Shape(clip, SHAPE_EMPTY))
		 RenderShape(ras, FB_attrs, clip);
	      break;

	      case SHAPE_OUTSIDE:
	      wg_unlock(ras);
	      Unlock_Cursor;
	      return;
	     }
	  }

	FB_fill_style = ctx->CTX_FILL_STYLE;
	FB_fill_raster = ctx->CTX_FILL_RASTER;
	FB_fill_origin = ctx->CTX_FILL_ORG;
	FB_disp = ctx->ctx_draw_disp & (FB_DRAW_PLANES | FB_ROP_FIELD);
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))[FB_fill_style];
	RenderGlyph(ras, FB_attrs, gr,n,org,dim,opt,clip);
	wg_unlock(ras);
	Unlock_Cursor;
}
#endif	/* SH_NO_GLYPHS */

/****
 *
 * Clip_Raster(ras, ctx) 
 * Calculate raster/context clip.
 *
 * returns:
 *   raster/context clip shape
 *
 * notes:
 * This routine is the same as the generic one except that
 * it computes the ras_complex_clip bit based on whether the
 * CG6 autoload pipelines can be used to render into this clip
 * or not. We make the arbitrary distinction that the autoload
 * pipelines (which render the entire path to each clip rectangle
 * repeatedly) are a better choice for under 10 rectangles.
 * The general pipelines (which render the individual primitive
 * to each rectangle in the clip list) are faster for more than 10.
 *
 ****/
static SHAPE
clip_ras(ras, ctx)
/*    --needs--			 */
FAST	RASTER	ras;		/* input raster */
	CONTEXT	ctx;
{
FAST	ENTRY	*sptr;
FAST	SHAPE	clip;
FAST	int	n;

        clip = Call_Class(SCR_DEV_MEM8, CLASS_RAS, RAS_OP_Clip)(ras, ctx);
	ras->ras_complex_clip = 0;
	if (!clip || Get_Shape(clip, SHAPE_EMPTY)) return (NULL);
	if (Get_Shape(clip, SHAPE_RECT)) return (clip);
	sptr = Get_Shape(clip, shape_data);
	n = 0;
	while (*sptr != Y_EOL)			/* more Y data? */
	  {
	   sptr += 2;				/* skip Y's */
	   while (*sptr++ != X_EOL)		/* more X data? */
             {
	      ++sptr;				/* skip X's */
	      ++n;				/* count this rectangle */
             }
	  }
	if (n > 10) ras->ras_complex_clip = 1;	/* shape is complex */
	return (clip);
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
extern	void	sh_lg_Path_Raster();
extern	void	sh_fbc_Path_Raster();

static	CLASS_OPER  ops_ras_cg6[RAS_OPERS] = {
(CLASS_OPER)	destroy_raster,		/* destroy */
		NULL,			/* init */
(CLASS_OPER)	get_raster,
(CLASS_OPER)	set_raster,
		NULL,			/* print */
		NULL,			/* read */
(CLASS_OPER)	write_ras,		/* write */
(CLASS_OPER)	display_ras,		/* display */
(CLASS_OPER)	store_ras,		/* store */
		NULL,			/* attach */
(CLASS_OPER)	sh_lg_Path_Raster,
(CLASS_OPER)	color_ras,
(CLASS_OPER)	clear_ras,
(CLASS_OPER)	dispatch_ras,
#ifndef	SH_NO_GLYPHS
(CLASS_OPER)	glyph_ras,
#else	/* SH_NO_GLYPHS */
		NULL,			/* glyph */
#endif	/* SH_NO_GLYPHS */
(CLASS_OPER)	image_ras,		/* image */
(CLASS_OPER)	points_ras,
(CLASS_OPER)	clip_ras,
(CLASS_OPER)	shape_ras,
(CLASS_OPER)	vectors_ras,
	        NULL,			/* copy */
(CLASS_OPER)	grab_raster,		/* op_grab */
};

/****
 *
 * install_cmap(cmap)
 * Install CG6 color map. For COL_INDEX, the color map data is in
 * the cmap_data field. For COL_RGB, the color map is in static
 * array sh_red_map, sh_blue_map, sh_green_map
 *
 * returns:
 *   non-zero if color map was installed, 0 otherwise
 *
 ****/
static
install_cmap(cmap)
FAST	CMAP	cmap;
{
static  char	*cmapname[] = {
	NULL, "shapes1", "shapes2", "shapes3", "shapes4",
	"shapes5", "shapes6", "shapes7", "shapes8" };
FAST	Unsgn16	size, real_size;
FAST	Unsgn8	*r, *g, *b;
FAST	DAC_PTR	dac;
FAST    FBC_PTR fbc;
FAST	SCREEN	scr;
	char	*name;
	struct	fbcmap		sh_fbcmap;
#ifndef NO_SUNVIEW
	struct	cmschange	cmschange;
#endif
	int	rtrnval;

	scr = cmap->cmap_screen;
	dac = SCR_DAC(scr);
	fbc = SCR_FBC(scr);
	  {
	   size = cmap->CMAP_SIZE;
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
#endif	/* NO_SUNVIEW */
	  {
/*
 * wait for fbc idle before syncing and installing dac cmap
 * set address of 1st dac lut entry to be installed
 */
	   FBC_WAIT_WHILE_BUSY (fbc);
	   FBC_WAIT_FOR_VBLANK (fbc);

/*
 * Jet's colormap RAMDAC is different:
 *	1) access is via 32-bit data transfers, 2) with packed "xbgr" color.
 */
	   if (SCR_type(scr) == LG_Jet) {
		Unsgn32 *Jet_dac = (Unsgn32 *)dac;
		while (size--)
		  {
		    (*Jet_dac++) = *r++ | (*g++)<<8 | (*b++)<<16 ;
		  }
	   }
	   else {
		DAC_ST(dac, dac_ADDR, 0);
/*
 * load cmap data into dac lut. loading the blue value 
 * auto-increments the dac address register by 1.
 */
		while (size--)
		  {
		   DAC_ST(dac, dac_PALETTE, *r++);
		   DAC_ST(dac, dac_PALETTE, *g++);
		   DAC_ST(dac, dac_PALETTE, *b++);
		  }
	     }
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
	   if (cmschange.cc_cms.cms_name[0] == 0)
	      strcpy(cmschange.cc_cms.cms_name, name);
	   cmschange.cc_cms.cms_addr = 0;
	   cmschange.cc_cms.cms_size = real_size;
	   cmschange.cc_map.cm_red = r;
	   cmschange.cc_map.cm_green = g;
	   cmschange.cc_map.cm_blue = b;
	   sh_adjustcmapseg (&cmschange);
	   rtrnval = ioctl(Get_Screen(scr, SCR_WIN_FD),
		WINSETCMS, &cmschange);
	  }
#endif	/* NO_SUNVIEW */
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
(CLASS_OPER)	install_cmap,
};

