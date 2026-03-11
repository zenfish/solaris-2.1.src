#ident "@(#)gtRas.c 1.80 92/05/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT 

/*
 * RASTER and SCREEN class operations for
 * GT multiple plane group (1, 8, and 32 bit) raster frame buffer.
 */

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
#include "sh_CT.h"
#include "sh_PAT.h"
#include "sh_CURSOR.h"
#include "sh_glyph.h"
#include "di/fb_render.h"
#include "di/sh_WID.h"
#include "di/mpg.h"
#include "gt.h"
#include "gtRas.h"
#ifdef SYSV
#include <sys/fbio.h>
#else
#include "fbio.h"	/* TODO: This will change to <sun/fbio.h> */
#endif
#include "gt_lut.h"
#include "gt_fcs.h"


#include "ras_mac.h"

#include <sys/ioctl.h>
#include <sys/fcntl.h>
#include <sys/mman.h>
#include <memory.h>


#ifdef GT_SIM
#define CG9_SCR_WIDTH		(1152)
#define CG9_SCR_HEIGHT		(900)
#define CG9_SCR_LINEBYTES_32	(CG9_SCR_WIDTH*4)
#define CG9_SCR_LINEBYTES_1	(((int)(CG9_SCR_WIDTH + 15) >> 3) & ~1)

#ifndef GT_SIMULATE_CURSOR
#define GT_USE_MEM1_CURSOR
#endif /* GT_SIMULATE_CURSOR */


#ifdef GT_SMALL_SCREEN
/* optionally shrink the screen to speed things up on simulator*/
#ifndef SCREEN_HEIGHT_FACTOR
#define SCREEN_HEIGHT_FACTOR 4
#endif
#ifndef SCREEN_WIDTH_FACTOR
#define SCREEN_WIDTH_FACTOR 4
#endif
#endif /* GT_SMALL_SCREEN */

#endif	/* GT_SIM */


/* Dispatch TABLE Definitions  from here to END_OF_DISPATCH_TABLES, below  */

#define NOT_VALID               ((RND_FUNC) NULL)
#define DISPATCH_CAST(a)        ((RND_FUNC) a)

/*
 *	PIPE_PRIMITIVE		DISPATCH
 *
 *	stroke_shape		table[fillstyle,rop,pe]
 *	stroke_line		function
 *	stroke_curve		function
 *	invalid
 *	pipe_curve		curve pipeline
 *
 *	fill_shape 		table[fillstyle,rop,pe]
 *	fill_line		NULL
 *	invalid
 *	fill_pgon		table[fillstyle,shade][# edges - 3]
 *	pipe_curve		curve pipeline
 *
 *	raster_copy		table[rop,pe]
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
 *
 * A Fillstyle+ROP+PE table is dispatched with:
 *	fill style, ROP and plane enable
 *	use ctx_draw_disp, masking off appropriate bits
 */



#ifdef GT_SIM
/* must use special versions of vector code with simulator */
#define sh_fb_Dash_Vect sh_gt_Vect	/* no dashed vectors   */
#endif

/* GT specific rendering functions */
extern	void	sh_gt_FLRSs_pg(); 	/* fill raster	*/
extern	void	sh_gt_TXRSsx_pg();     /* texture raster */
extern	void	sh_gt_Vect();		/* thin, solid vector    */
extern	void	sh_gt_CPRS__pg();	/* copy raster 	*/

#ifndef	SH_NO_GLYPHS
extern	void	sh_gt_FLGLs___();	/* filled glyphs   */
extern  void	sh_gt_TXGLs___();
extern	void	sh_gt_STGLs___();
#endif	/* SH_NO_GLYPHS */


/* Generic Shapes rendering functions */
extern	void	sh_fb_Area_Shape();	/* area clipped to rectangle     */
extern	void	sh_fb_Quad_Shape();	/* quad clipped to rectangle     */
extern	void	sh_fb_Triangle_Shape();	/* triangle clipped to rectangle */
extern	void	sh_fb_A2Ds();		/* area clipped to shape */
extern	void	sh_fb_Q2Ds();		/* quad clipped to shape */
extern	void	sh_fb_T2Ds();		/* triangle clipped to shape     */
extern	void	sh_fb_curve_disp();	/* curve dispatch setup  */
extern  void	sh_fb_render_curve_2d(); /* stroked curve rendering      */
extern	void	sh_fb_Dash_Vect();	/* thin, dashed vector   */
extern	void	sh_fb_L2Ds();		/* thin, textured vector */



/*
 * Dispatch Tables
 */

/*
 * Solid vector dispatch table
 * sh_gt_Vect   solid, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_L2Ds   Textured, opaque stippled or stippled thin vectors
 *              vector shape made and filled with texture
 * sh_fb_L3DQ   solid, thin, depth-cued vectors rendered individually
 *              to each rectangle. Depth-cueing done by setting color of
 *              vector and then calling sh_gt_Vect (does not depth-cue
 *              at each pixel (sh_386_fb_L3DQ is 386i version)
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */


static	RND_FUNC	vec[] = {	/* fillstyle, shade */
	sh_gt_Vect,	/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

};

/*
 * Dashed vector dispatch table
 * sh_fb_Dash_Vect   dashed, thin vectors rendered individually to each
 *              rectangle in the clip shape
 * sh_fb_D2Ds   Textured, opaque stippled or stippled dashed vectors
 *              vector shape made and filled with texture
 * CTX_FILL_STYLE will have CTX_FILL_SHADE bit set if depth-cueing is on.
 * In this case, the actual fill style is ignored.
 */
static	RND_FUNC	dash[] = {	/* fillstyle, shade */
	sh_fb_Dash_Vect,/* solid */
	sh_fb_L2Ds,	/* textured */
	sh_fb_L2Ds,	/* opaque stippled */
	sh_fb_L2Ds,	/* stippled */

};


/*
/*
 * fill_shape: fill a shape with color or texture
 * This table really only depends on fill style for dispatching
 * (all combinations of ROP,PE are the same). It is in this format
 * to be consistent with other fill_shape tables so that depth-independent
 * code can dispatch them the same.
 * sh_gt_FLRSs_pg	Fill shape with solid color, generic ROP
 * sh_gt_TXRSsx_pg	Fill shape with texture or stipple
 * For gt ROPS,PE are done in H/W so all functions are the same
 */

static	RND_FUNC	fill_shape[] = { /* fillstyle, rop, pe */
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	sh_gt_FLRSs_pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	sh_gt_TXRSsx_pg,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID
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
	sh_fb_Triangle_Shape,	/* triangle */
	sh_fb_Quad_Shape,	/* quad */
	sh_fb_Area_Shape,	/* general polygon */
	sh_fb_Area_Shape,	/* general polygon */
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

static RND_FUNC	sh_gt_fill_fun[] = {
	DISPATCH_CAST(fill_shape),
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_rect),	/* area clipped to rectangle */
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),
	NOT_VALID,
	NOT_VALID,
	DISPATCH_CAST(area_shape),	/* area clipped to shape */
	sh_fb_curve_disp };

static RND_FUNC	sh_gt_stroke_fun[] = {
	DISPATCH_CAST(fill_shape),	 /* stroke clipped to rectangle */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	 /* stroke clipped to a shape */
	DISPATCH_CAST(vec),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

static RND_FUNC	sh_gt_dash_fun[] = {
	DISPATCH_CAST(fill_shape),	 /* dash clipped to rectangle */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp,

	DISPATCH_CAST(fill_shape),	 /* dash clipped to a shape */
	DISPATCH_CAST(dash),
	DISPATCH_CAST(sh_fb_render_curve_2d),
	NOT_VALID,
	sh_fb_curve_disp };

/*
 * copy_fun: copy a raster
 * This table depends on ROP and PE for dispatching, both are used just
 * for consistency with the generic frame buffer dispatching code.
 */
static RND_FUNC	sh_gt_copy_fun[] = {
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		sh_gt_CPRS__pg,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID,
		NOT_VALID };

static	RND_FUNC	sh_gt_glyph_fun[] = {
#ifndef	SH_NO_GLYPHS
	sh_gt_FLGLs___,
	sh_gt_TXGLs___,		
	sh_gt_TXGLs___,		
	sh_gt_STGLs___	};
#else	/* SH_NO_GLYPHS */
	NULL,
	NULL,		
	NULL,		
	NULL };
#endif	/* SH_NO_GLYPHS */


/* END_OF_DISPATCH_TABLES	*/


/****
 * gt_sc_error(scr, fd, er_num)
 * Error occured during screen create
 ****/

static SCREEN gt_sc_error(scr, fd, er_num)
	FAST SCREEN scr;	
	int fd, er_num;
{
#ifdef DEBUG
	fprintf(stderr, "gt screen create error: %d\n", er_num);
#endif
	close(scr->SCR_DEV_FD);
	Destroy_Obj(scr);
	return(NULL);
}


#ifdef GT_USE_MEM1_CURSOR

/****
 *
 * init_gt_mem1_screen()
 *
 ****/
static SCREEN
init_gt_mem1_screen(scr, scr_type, gt)
	FAST SCREEN	scr;		/* INP SCREEN object to initialize */
	int	 	scr_type; 
	GT_device	*gt;
{
	scr->SCR_MAX_PLANE_MASK = 1;
	scr->SCR_VINDEX = NO_VISUAL_INFO;
	scr->SCR_DEPTH = 1;
	scr->scr_depth_index = RAS_DEPTH_1;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_STROKE_FUN;
	scr->SCR_DASH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_DASH_FUN;
	scr->SCR_FILL_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_FILL_FUN;
	scr->SCR_COPY_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_COPY_FUN;
	scr->SCR_GLYPH_FUN = sh_Scr_Virt[SCR_DEV_MEM1]->SCR_GLYPH_FUN;
	scr->SCR_CMAP_SIZE = 2;

#ifdef GT_SIM
	{
	    /* simulation with CG9 cursor plane */

	    /*    --calls--                  */
	    extern  unsigned char *sh_fb_mmap(); /* memory map framebuffer */

	    /*    --uses--                   */
	    Unsgn32 bytes, pagesize;
	    int	offset;

	    scr->SCR_LINEBYTES = CG9_SCR_LINEBYTES_1;
	    pagesize = getpagesize();
	    bytes = roundup(scr->SCR_LINEBYTES * CG9_SCR_HEIGHT, pagesize);

	    offset = (scr_type == CURS_SCR) ? 0 : bytes;

	    if (!(scr->SCR_RAS_START = 
			    sh_fb_mmap(bytes, scr->SCR_DEV_FD, offset)))
		return(gt_sc_error(scr, scr->SCR_DEV_FD, 1));

	    /* clear cursor or cursor enable planes */

	    memset(scr->SCR_RAS_START, 0, bytes);
	}
#else
	/* real gt device */
        scr->SCR_LINEBYTES = GT_SCR_LINEBYTES_1;
 
        if(scr_type == CURS_SCR)
           scr->SCR_RAS_START = (Unsgn8 *)((int)gt + GT_FB_CD_VOFFSET);
        else
           scr->SCR_RAS_START = (Unsgn8 *)((int)gt + GT_FB_CE_VOFFSET);
#endif /* GT_SIM */

	return(scr);
   }

#endif /* GT_USE_MEM1_CURSOR */



/****
 *
 * init_gt_byte_mode_screen()
 *
 ****/
static SCREEN
init_gt_byte_mode_screen(scr, gt)
	FAST SCREEN	scr;		/* INP SCREEN object to initialize */
	GT_device	*gt;
{
	scr->SCR_MAX_PLANE_MASK = 255;
	scr->SCR_DEPTH = 8;
	scr->SCR_VINDEX = VIS_8_BIT;
	scr->scr_depth_index = RAS_DEPTH_8;
	scr->SCR_PATH_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN = sh_Scr_Virt[SCR_DEV_MEM8]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN = sh_gt_stroke_fun;
	scr->SCR_DASH_FUN = sh_gt_dash_fun; 
	scr->SCR_FILL_FUN = sh_gt_fill_fun;
	scr->SCR_COPY_FUN = sh_gt_copy_fun;
	scr->SCR_GLYPH_FUN = sh_gt_glyph_fun;
	scr->SCR_LINEBYTES = GT_SCR_LINEBYTES_8; 
	scr->SCR_RAS_START = (Unsgn8 *) ((int)gt + GT_FB_BACCESS_VOFFSET);
	scr->SCR_CMAP_SIZE = 256;

	return(scr);
}



/****
 *
 * init_gt_pixel_mode_screen(scr, scr_type, gt)
 *
 ****/
static SCREEN
init_gt_pixel_mode_screen(scr, scr_type, gt)
	FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
	int	scr_type;		/* type of SCREEN object */ 
	GT_device	*gt;
{
	int i;
	Unsgn32 bytes, ofs, pagesize, mask;
	struct gt_scr_private* scr_priv;

	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

	switch(scr_type) {

	case CURS_SCR:
	    scr->SCR_VINDEX = NO_VISUAL_INFO;
	    scr->SCR_MAX_PLANE_MASK = HKPP_WINDOW_CD_MASK;
	    break;

	case CURS_E_SCR:
	    scr->SCR_VINDEX = NO_VISUAL_INFO;
	    scr->SCR_MAX_PLANE_MASK = HKPP_WINDOW_CE_MASK;
	    break;

	case SOFT_WID_SCR:
	    scr->SCR_VINDEX = NO_VISUAL_INFO;
	    mask = 1 << (HKPP_WINDOW_WID_SHIFT + scr_priv->gt_nbits_hard_wid); 
	    scr->SCR_MAX_PLANE_MASK = 0;

	    for (i=scr_priv->gt_nbits_hard_wid; i < GT_NBITS_WID; i++) {
		scr->SCR_MAX_PLANE_MASK |= mask;
	        mask = mask << 1; 
	    }

	    /* This wid screen also used to clear cursor enable plane */

	    scr->SCR_MAX_PLANE_MASK |= HKPP_WINDOW_CE_MASK;
	    break;

	case HARD_WID_SCR:
	    scr->SCR_VINDEX = NO_VISUAL_INFO;
	    mask = 1 << HKPP_WINDOW_WID_SHIFT; 
	    scr->SCR_MAX_PLANE_MASK = 0;

	    for (i=0; i < scr_priv->gt_nbits_hard_wid; i++) {
		scr->SCR_MAX_PLANE_MASK |= mask;
	        mask = mask << 1; 
	    }
	    break;

	case FCS_SCR:
	    scr->SCR_VINDEX = NO_VISUAL_INFO;
	    scr->SCR_MAX_PLANE_MASK = HKPP_WINDOW_FC_MASK; 
	    break;

	case IMAGE_SCR:
	    scr->SCR_VINDEX = VIS_24_BIT;
	    scr->SCR_MAX_PLANE_MASK = HKPP_RED_MASK |
				      HKPP_GREEN_MASK |
				      HKPP_BLUE_MASK;
	    break;


	case PIXEL_MODE_SCR_A: 
	    scr->SCR_VINDEX = VIS_32_BIT_A;
	    scr->SCR_MAX_PLANE_MASK = HKPP_RED_MASK |
				      HKPP_GREEN_MASK |
				      HKPP_BLUE_MASK |
				      HKPP_ALPHA_MASK;
	    break;

	case PIXEL_MODE_SCR_B: 
	    scr->SCR_VINDEX = VIS_32_BIT_B;
	    scr->SCR_MAX_PLANE_MASK = HKPP_RED_MASK |
				      HKPP_GREEN_MASK |
				      HKPP_BLUE_MASK |
				      HKPP_ALPHA_MASK;
	    break;

	default:
#ifdef DEBUG
	    fprintf( stderr, 
		     "init_gt_pixel_mode_screen, scr_type=%d\n", scr_type );
#endif
	    break;
	}

	scr->SCR_DEPTH = 32;
	scr->scr_depth_index = RAS_DEPTH_32;

	scr->SCR_PATH_FUN   = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN  = sh_Scr_Virt[SCR_DEV_MEM32]->SCR_TRANS_FUN;
	scr->SCR_FILL_FUN   = sh_gt_fill_fun;
	scr->SCR_STROKE_FUN = sh_gt_stroke_fun;
	scr->SCR_DASH_FUN   = sh_gt_dash_fun;
	scr->SCR_COPY_FUN   = sh_gt_copy_fun;
	scr->SCR_GLYPH_FUN  = sh_gt_glyph_fun;
	scr->SCR_CMAP_SIZE  = 256;
	scr->SCR_LINEBYTES  = GT_SCR_LINEBYTES_32; 
	scr->SCR_RAS_START  = (Unsgn8 *) ((int)gt + GT_FB_VOFFSET);

	return(scr);
}

static int
gt_create_indexed_cmaps(scr)
    SCREEN scr;
{
    int 	i;
    int		num_cmaps;
    int		hw_cmap;
    CMAP	temp_cmaps[GT_NUM_INDEXED_CLUTS];
    struct gt_scr_private* scr_priv;

    scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

    if (!scr->SCR_CMAPS) {

	for (i=0; i<GT_NUM_INDEXED_CLUTS; i++) {
	    hw_cmap = gt_clut_alloc(scr);
	    if (hw_cmap < 0) {
		num_cmaps = i;
		break;
	    }
	    temp_cmaps[i] = Create_Cmap(scr, COL_INDEX, scr->SCR_CMAP_SIZE);
	    temp_cmaps[i]->cmap_hwindex = hw_cmap;
	    temp_cmaps[i]->cmap_hwcount = 0;
	}
	scr->SCR_NUM_HWCMAPS = num_cmaps;
	scr->SCR_VISUAL_INFO->vinfo[VIS_8_BIT].number_hwcmaps = num_cmaps;

	scr->SCR_CMAPS = (CMAP *) palloc(NULL,sizeof(CMAP)*num_cmaps);
        if (!scr->SCR_CMAPS) return(NULL);
	for (i=0; i < num_cmaps; i++)
	  scr->SCR_CMAPS[i] = temp_cmaps[i];

	if (num_cmaps == 1) {
	    if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO ) {
	       scr_priv->wid_8_soft = Create_Wid(scr, GT_SOFT_8_PG_MONO, 1);
	       scr_priv->wid_8_hard = Create_Wid(scr, GT_HARD_8_PG_MONO, 1);
	    } else {
	       scr_priv->wid_8_soft = Create_Wid(scr, GT_SOFT_8_PG, 1);
	       scr_priv->wid_8_hard = Create_Wid(scr, GT_HARD_8_PG, 1);
	    }
	}
    }
    return(1);
}


/* Initializes a screen object of a given type */
static SCREEN
gt_init_screen(scr, screen_number, gt)
	SCREEN  scr;
	int	screen_number;
	GT_device	*gt;
{
	scr->SCR_NUM_HWCMAPS = 1;	

	switch (screen_number) {
	case CURS_SCR:
#ifdef GT_USE_MEM1_CURSOR
	    if (!init_gt_mem1_screen(scr, CURS_SCR, gt))
		return(gt_sc_error(scr, scr->SCR_DEV_FD, 2));
#else
	    if ( !init_gt_pixel_mode_screen(scr, CURS_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 2));
#endif /* GT_USE_MEM1_CURSOR */
	    break;

	case CURS_E_SCR:
#ifdef GT_USE_MEM1_CURSOR
	    if ( !init_gt_mem1_screen(scr, CURS_E_SCR, gt) )
		return(gt_sc_error(scr, scr->SCR_DEV_FD, 3));
#else 
	    if ( !init_gt_pixel_mode_screen(scr, CURS_E_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 3));
#endif /* GT_USE_MEM1_CURSOR */
	    break;

	case BYTE_MODE_SCR:
	    if ( !init_gt_byte_mode_screen(scr, gt) ||
		 !gt_create_indexed_cmaps(scr))
		 return(gt_sc_error(scr, scr->SCR_DEV_FD, 4));

	    break;

	case SOFT_WID_SCR:
	    if ( !init_gt_pixel_mode_screen(scr, SOFT_WID_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 5));
	    break;

	case HARD_WID_SCR:
	    if ( !init_gt_pixel_mode_screen(scr, HARD_WID_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 6));
	    break;

	case FCS_SCR:
	    if ( !init_gt_pixel_mode_screen(scr, FCS_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 7));
	    break;

	case IMAGE_SCR:
	    if ( !init_gt_pixel_mode_screen(scr, IMAGE_SCR, gt) )
	         return(gt_sc_error(scr, scr->SCR_DEV_FD, 8));
	    break;

	case PIXEL_MODE_SCR_A:
	    if ( !init_gt_pixel_mode_screen(scr, PIXEL_MODE_SCR_A, gt) )
		return(gt_sc_error(scr, scr->SCR_DEV_FD, 9));
    	    break;

	case PIXEL_MODE_SCR_B:
	    if ( !init_gt_pixel_mode_screen(scr, PIXEL_MODE_SCR_B, gt) )
		return(gt_sc_error(scr, scr->SCR_DEV_FD, 10));
    	    break;

	default:
#ifdef DEBUG
	    fprintf(stderr, "gtRas, unknown pg %d:\n", screen_number);
#endif
	    break;
	}

	/*
	 ** once we create a screen for a plane group, we want it
	 ** to stay around.  Otherwise, transient screens would come
	 ** and go during cscript-level MPG operations, which would
	 ** be wasteful.
	 */

	Set_Obj(scr, OBJ_FLAGS, OBJ_NOKILL);

	gt_device_init(scr);

	return(scr);
}

/****
 *
 * sh_gt_mmap(length, fd, offset)
 * Memory maps the frame buffer into this processes address space.
 *
 ****/
static GT_device * 
sh_gt_mmap(length, fd, offset)
/*    --needs--			 */
	int	fd;
	Unsgn32	length, offset;
{
/*    --calls--			 */
extern	char *mmap();

	GT_device *mmap_addr;

	if ((mmap_addr = (GT_device *) 
		mmap((char *) 0, length, PROT_READ | PROT_WRITE,
		MAP_PRIVATE | _MAP_NEW, fd, offset)) == (GT_device *) -1) {
	     mmap_addr = NULL;
	     Fatal_Internal(SH_RAS_INIT_MMAP,
		  "\nmmap_fb: GT Frame buffer mmap failed.");
	}

	return (mmap_addr);
}


/****
 *
 * sh_init_gt(scr)
 * Initialize GT device information
 * 1. Create GT Raster class (if necessary)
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
sh_init_gt(scr)
	FAST	SCREEN	scr;		/* INP SCREEN object to initialize */
{
	local  CLASS_OPER gt_ops_raster[];
	local  CLASS_OPER gt_ops_cmap[];
	local  CLASS_OPER gt_ops_screen[];
	extern CLASS_OPER gt_ops_ct[];
	extern CLASS_OPER gt_ops_wid[];
	extern CLASS_OPER gt_ops_cursor[];

	/*    --uses--			 */
	struct gt_scr_private* scr_priv;
	Unsgn32	bytes, ofs;
	GT_device	*gt;
	int i, rdata, fd, rval, temp;
	char *str;

	static	CLASS_DEF class_gt[CLASS_LAST] = {
	    { 0, NULL },
	    { 0, gt_ops_screen},		/* SCREEN */
	    { CLASS_SRAS, gt_ops_raster },	/* RASTER */
	    { 0, gt_ops_cmap },		/* CMAP */
	    { 0, gt_ops_cursor },		/* CURSOR */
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
	    { 0, gt_ops_ct },		/* CT */
	    { 0, NULL },
	    { 0, gt_ops_wid },		/* WID */
	};

	/* 
	 * scrsize_mm should not be hardwired.  
	 * Ultimately this info should be obtained via an ioctl.
	 */

	static struct visual_info gt_vi = {
	    {0, 0},			/* scrsize_pix */
	    {370, 287},			/* scrsize_mm  */
	    {0,0},			/* cursor_best_size */
	    {0,0},			/* stipple_best_size */
	    {0,0},			/* tile_best_size */
	    NULL,			/* colorname_path */
	    DEFAULT_VIS, 		/* preferred visual */
	    SUNVIEW_INPUT_ONLY,		/* sv_support_level */
	    NUM_VISUALS			/* nrv */
	};

	static struct per_visual_info static_vi[NUM_VISUALS] = {
	    {  GT_NUM_INDEXED_CLUTS,		/* number_hwcmaps */
	       8,				/* visual_depth */
	       8,				/* bits_per_pixel */
	       1,				/* dynamic*/
	       0,				/* direct */
	       0, 0, 0,				/* Masks */
	       0, 0, 0,				/* Offsets */
	       8,				/* bits per rgb */
	       256,				/* colormap entries */
	       8,				/* nplanes */
	       8,				/* number of buffers */
	       1,				/* Allowable default */
	       1,				/* Exported */
	       0,				/* All-Planes Member */
	     },

	    {  1,				/* number_hwcmaps */
	       24,				/* visual_depth */
	       32,				/* bits_per_pixel */
	       1,				/* dynamic*/
	       1,  				/* direct */
	       HKPP_RED_MASK, 
	       HKPP_GREEN_MASK, 
	       HKPP_BLUE_MASK,    		/* Masks */
	       HKPP_RED_SHIFT, 
	       HKPP_GREEN_SHIFT, 
	       HKPP_BLUE_SHIFT, 		/* Offsets */
	       8,				/* bits per rgb */
	       256,				/* colormap entries */
	       8,				/* nplanes */
	       2,				/* number of buffers */
	       1,				/* Allowable default */
	       1,				/* Exported */
	       0,				/* All-Planes Member */
	     },

	    /*
	     ** Note: Hawk takes advantage of the fact that it can draw
	     ** to image and overlay memory planes at the same time using
	     ** the following 2 visuals (one for buffer A and buffer B).
      	     */

	    {  1,				/* number_hwcmaps */
	       32,				/* visual_depth */
	       32,				/* bits_per_pixel */
	       0,				/* dynamic*/
	       0,				/* direct */
	       0,0,0,				/* Masks */
	       0,0,0,				/* Offsets */
	       8,				/* bits per rgb */
	       2,				/* colormap entries */
	       8,				/* nplanes */
	       1,				/* number of buffers */
	       0,				/* Allowable default */
	       0,				/* Exported */
	       1,				/* All-Planes Member */
	     },

	    {  1,				/* number_hwcmaps */
	       32,				/* visual_depth */
	       32,				/* bits_per_pixel */
	       0,				/* dynamic*/
	       0,				/* direct */
	       0,0,0,				/* Masks */
	       0,0,0,				/* Offsets */
	       8,				/* bits per rgb */
	       2,				/* colormap entries */
	       8,				/* nplanes */
	       1,				/* number of buffers */
	       0,				/* Allowable default */
	       0,				/* Exported */
	       1,				/* All-Planes Member */
	     }
	};
	VISUAL_INFO vi;

	fd = scr->SCR_DEV_FD;

#ifndef	SH_USER
	if (ioctl(fd, FB_SETSERVER) == -1) {
	    Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			"\nsh_init_gt: unable to register server.");
	    Destroy_Obj(scr);
	    return (NULL);
	}
#endif	/* SH_USER */

#ifndef	ADD_OOM_CHECKS
	vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info));
#else
	if (!(vi = (VISUAL_INFO) palloc(NULL,sizeof(struct visual_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	*vi = gt_vi;

	vi->scrsize_pix.width = scr->SCR_WIDTH;
	vi->scrsize_pix.height = scr->SCR_HEIGHT;;

#ifndef	ADD_OOM_CHECKS
	vi->vinfo = (PER_VISUAL_INFO)
	  palloc(NULL,sizeof(struct per_visual_info) * NUM_VISUALS);
#else
	if (!(vi->vinfo = (PER_VISUAL_INFO)
	  palloc(NULL,sizeof(struct per_visual_info) * NUM_VISUALS)))
	  return(NULL);
#endif	ADD_OOM_CHECKS
	memset(vi->vinfo, 0, sizeof(struct per_visual_info) * NUM_VISUALS);
	xnewscopy(vi->vinfo,static_vi,
	       sizeof(struct per_visual_info) * NUM_VISUALS);


	
	/* If the GT type is not there yet, create it */

	if (!sh_class_type[SCR_DEV_GT] &&
	    !NewType_Class(SCR_DEV_GT, SCR_DEV_MEM32, class_gt, 22)) {
	     return(gt_sc_error(scr, fd, 11));
	}


	/* initialize common screen data */

	scr->SCR_VISUAL_INFO = vi;

#ifndef	ADD_OOM_CHECKS
	scr->SCR_PRIVATE = (char*) palloc(NULL,sizeof(struct gt_scr_private));
	scr->SCR_PSCREENS = (SCREEN*)palloc(NULL,GT_NUM_SCREENS*sizeof(SCREEN));
#else
	if (!(scr->SCR_PRIVATE = (char*) palloc(NULL,sizeof(struct gt_scr_private)))) return(NULL);
	if (!(scr->SCR_PSCREENS = (SCREEN*)palloc(NULL,GT_NUM_SCREENS*sizeof(SCREEN)))) return(NULL);
#endif	ADD_OOM_CHECKS

	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;
	memset(scr_priv,0,sizeof(struct gt_scr_private));

	if (ioctl(fd, FB_GETMONITOR, &rdata) == -1) {
#ifdef DEBUG
	    fprintf(stderr, "gtRas: unable to determine monitor type\n");
#endif
	    rdata = GT_MONITOR_TYPE_STANDARD;
	}
	scr_priv->monitor = rdata;


	/* Get partitioning information for hardware WID and soft WID.*/

	if (str = (char *) getenv("XNEWS_WID_PLANES")) {
	    scr_priv->gt_nbits_hard_wid = GT_NBITS_WID - atoi(str);
	}
	else {
#ifdef GT_SIM
	    scr_priv->gt_nbits_hard_wid = GT_NBITS_HARD_WID;
#else
	/* 
	 * Real GT, get the current wid plane partioning.  
	 * Note: paramater to ioctl must be an integer pointer. 
	 */
	rval = ioctl(fd, FB_GETWPART, &temp);
#ifdef DEBUG
	if (rval < 0) {
	    fprintf(stderr, "sh_init_gt: GETWPART failed\n");
	    temp= GT_NBITS_HARD_WID;
	}
#endif /* DEBUG */
	scr_priv->gt_nbits_hard_wid = temp;
#endif /* ~ GT_SIM */
	}

	/* 
	 * Validate the partioning inforamation. 
	 *     Min hard wid bits = 1
	 *     Min soft wid bits = 2
	 */

	if (scr_priv->gt_nbits_hard_wid <= 1) {
	    scr_priv->gt_nbits_hard_wid = 1;
	}
	else if (scr_priv->gt_nbits_hard_wid > GT_NBITS_WID-2) {
	    scr_priv->gt_nbits_hard_wid = GT_NBITS_WID-2;
	}

	scr_priv->gt_num_hard_wid = 1 << scr_priv->gt_nbits_hard_wid;
	scr_priv->gt_num_soft_wid = 
	    1 << (GT_NBITS_WID - scr_priv->gt_nbits_hard_wid);

#ifdef GT_SIM
	/* 
	 * Using GT simulator, allocate window ID tables for its use. 
	 */

        gt_wid_soft_table = wid_init(scr_priv->gt_num_soft_wid);
        gt_wid_hard_table = wid_init(scr_priv->gt_num_hard_wid);

	/*
	 * Note, soft wid's start at "1", so the "wid_alloc" call
	 * below just throws out a the "0" wid. 
	 */

	wid_alloc(gt_wid_soft_table, 1, 0);

#else
	/* 
	 * Real GT, Partition the wid plane.  
	 * Note: paramater to ioctl must be an integer pointer. 
	 */
	temp = scr_priv->gt_nbits_hard_wid;
	rval = ioctl(fd, FB_SETWPART, &temp);

	if (rval < 0) {
#ifdef DEBUG
	    fprintf(stderr, "gt_init_mpg_tables: SETWPART failed\n");
#endif
	} else if (scr_priv->gt_nbits_hard_wid == 5) { 

	    /* WID partioning is 5-5, allow SunView compat mode */

	    vi->sv_support_level = SUNVIEW_INPUT_AND_APPS;
	}
#endif /* ~GT_SIM */



	for (i=0; i<GT_NUM_SCREENS; i++)
	    scr->SCR_PSCREENS[i] = NULL;

	scr->SCR_PSCREENS[gt_pg_to_screen[DEFAULT_PG]] = scr;

	scr->SCR_PHYS_DEV = SCR_DEV_GT;
	scr->SCR_VIRT_DEV = SCR_DEV_GT;

#ifdef GT_SIM
	gt = NULL;	/* simulator addressing assumes gt is mapped at 0 */
#else
	gt = sh_gt_mmap(GT_DPORT_MMAPSIZE, fd, GT_DPORT_VBASE);
	if (gt == NULL)
	    return (NULL);
#endif
	/* 
	 * We have to set this here because a later call to 
	 * Create_Cmap needs it set to do the init_cmap 
	 */
	Set_Obj(scr, OBJ_CLASS_TYPE, SCR_DEV_GT);

	gt_init_screen(scr, gt_pg_to_screen[DEFAULT_PG], gt);

	return(scr);
}

#ifdef OBSOLETE
/****
 *
 * sh_gt_open(name, scr)
 * Open GT screen raster, called if FRAMEBUFFER name is passed to the server.
 *
 * returns:
 *   initialzed Screen object
 *   or NULL if could not open
 *
 * NOTE: This function is obsolete.
 * It was only needed to support Shapes running on the GT simulator.
 * It was called from dd/init.c
 * It is left here to show how the cgnine device was used.
 * To reenable the simulator again this function will have to be reworked
 *
 ****/

SCREEN 
sh_gt_open(name, scr)
	char	*name;
	FAST	SCREEN	scr;
{
	/*    --calls--			 */
	extern	SCREEN	sh_init_gt();	/* initialize GT screen object */

	/*    --uses--			 */
	int fd;
	struct fbtype fbd_type;

#ifdef GT_SIM
	if ((fd = open("/dev/cgnine0", O_RDWR, 0)) < 0) {
	    Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			"\nsh_gt_open: Unable to open device.");
	    Destroy_Obj(scr);
	    return (NULL);
	}
#else
	if ((fd = open(name, O_RDWR, 0)) < 0) {
	    Fatal_Internal(SH_RAS_FB_OPEN_DEV,
			"\nsh_gt_open: Unable to open device.");
	    Destroy_Obj(scr);
	    return (NULL);
	}

#endif


	if (ioctl(fd, FBIOGTYPE, &fbd_type) == -1) {
	    Fatal_Internal(SH_RAS_FB_OPEN_ATTR,
			"\nsh_gt_open: Problem determining FBIOGTYPE.");
	    return(gt_sc_error(scr, fd, 12));
	}


        scr->SCR_DEV_FD = fd;

#ifndef GT_SIM
        scr->SCR_HEIGHT = fbd_type.fb_height;
        scr->SCR_WIDTH = fbd_type.fb_width;
#else
#ifdef GT_SMALL_SCREEN
        scr->SCR_HEIGHT = fbd_type.fb_height/SCREEN_HEIGHT_FACTOR;
        scr->SCR_WIDTH = fbd_type.fb_width/SCREEN_WIDTH_FACTOR;
#else
        scr->SCR_HEIGHT = fbd_type.fb_height;
        scr->SCR_WIDTH = fbd_type.fb_width;
#endif	/* GT_SMALL_SCREEN */
#endif	/* GT_SIM */

        scr->SCR_DEPTH = fbd_type.fb_depth;

	return (sh_init_gt(scr));
}
#endif /* OBSOLETE */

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
	struct gt_mpg_info *mpg_priv;
	struct mpg_info *mpgi, *old_mpg_info;
	struct gt_scr_private *scr_priv;
	MPG mpg;
	CT ct;
	void *cv;
	int i, fd, rval, rdata, old_buf;
	WID wid;
	char fcs[GT_NUM_FCS];
	WXINFO* infop;
	extern struct mpg_info *mpg_info_copy();

	switch (attr) {
	case RAS_PLNGRP:
	    {
		SCREEN      oldscr, newscr;
		int i;


		/* If already right plane group, return now */

		mpg = Get_Raster(ras, RAS_MPG);
		if (mpg->plane_group == value) return;


	        /* attach the new screen */

		oldscr = ras->ras_screen;
		newscr = oldscr->SCR_PSCREENS[gt_pg_to_screen[value]] ;
		ras->ras_screen = newscr;


		/* Complete the switch */

		ras->RAS_CMAP = 
		    newscr->SCR_CMAPS[(newscr->SCR_DEPTH == 8 && mpg->ct) ?
						      mpg->ct->CT_HW_CMAP : 0];
		ras->RAS_DEPTH = newscr->SCR_DEPTH;
		ras->RAS_LINEBYTES = newscr->SCR_LINEBYTES;      
		ras->RAS_DATA = newscr->SCR_RAS_START;
		ras->ras_depth_index = newscr->scr_depth_index;

		mpg->plane_group = value;  
		mpg->phys_planegroups = gt_pg_to_phys_planes[value];

		/*
		 * The only plane group which overlaps the cursor on
		 * the GT is the SOFT_WID_PG.  This info used for cursor
		 * collision checking.
		 */

		ras->RAS_CURSOR_OVERLAP = (value == SOFT_WID_PG);
	    }
	    break;


	/* Set the raster's visual index, and update related structures. */

	case RAS_VISUAL_INDEX: /* prefered call, has symmetric "get_raster" */  
	case RAS_VISUAL_INFO:  /* non-symetric call, but still in use. */
	    {
		extern MPG gt_init_mpg();
		VISUAL_INFO vi;
		unsigned max_count;

		mpg = Get_Raster(ras, RAS_MPG);
		scr_priv = (struct gt_scr_private*) 
					ras->ras_screen->SCR_PRIVATE;

		if (!mpg) {
		    /* mpg structure does not exist, make one. */

		    if ( !scr_priv->wid_24_hard && !scr_priv->wid_24_soft )
			gt_init_mpg_tables( ras->ras_screen ); 

                    mpg = gt_init_mpg(ras);
		}


		vi = Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);
	    	mpg_priv = (struct gt_mpg_info *) mpg->private;

		if (value >= 0 && value < (int)vi->nvinfo) {
		    mpg->visual_index = value;

		    /* Ensure buffer count is within range for new visual */

		    max_count = (unsigned) Get_Raster(ras, RAS_BUFFER_INFO); 

		    if (mpg->buffer_count > max_count) { 
			mpg->buffer_count = max_count;
		        mpg->read_buffer = 0;
		        mpg->write_buffer = 0;
		        mpg->display_buffer = 0;
		    }

		    /* Assign new "mpg_info" structure */

		    gt_assign_mpg_info(ras);


		    /* Set to drawing plane group and associated screen */

		    mpg->plane_group = NO_PG;
		    mpgi = (struct mpg_info *) mpg->mpg_info;
		    Set_Raster(ras,RAS_PLNGRP, mpgi->mpg_drawing_planegroup);
		}
	    }
	    break;


	case RAS_HARDWARE_CLIP:
	    mpg = Get_Raster(ras, RAS_MPG);
	    mpg_priv = (struct gt_mpg_info *) mpg->private;

	    /*
	     * If the correct value of RAS_HARDWARE_CLIP is 
	     * already set, return now. 
	     */

	    if (mpg_priv->hw_clip == value)
		return;


	    mpg_priv->hw_clip = value;


	    /* 
	     * If this raster has a unique WID, we're done.  
	     * Nothing else should be altered.
	     */

	    if (Get_Wid(mpg->wid,WID_UNIQUE))
		break;


	    /*
	     * Re-assign visual info to update mpg_info and related
	     * values for new setting of RAS_HARDWARE_CLIP.  
	     *
	     * If the current plane group changes, the server "mpg" code
	     * will force a redraw in the new plane group after the 
	     * return of this "set_raster" call.  
	     */

	    ct = mpg->ct;

	    if (ct)
		cv = Unbind_Raster_Ct(ct,ras);
	    else
		cv = NULL;

	    mpg->flavor = (value ? VIS_HARD : VIS_SOFT);
	    Set_Raster(ras, RAS_VISUAL_INDEX, mpg->visual_index);

	    if (ct) Bind_Raster_Ct(ct,ras,cv);


	    /* 
	     * If Color Translation object existed in old state but not
	     * the new, likely have run out of WID's. 
	     */

	    if (ct && !mpg->ct) {

	        /* CT bind failed, return to previous state */

	        mpg_priv->hw_clip = !value;
		mpg->flavor = (mpg_priv->hw_clip ? VIS_HARD : VIS_SOFT);
	        Set_Raster(ras, RAS_VISUAL_INDEX, mpg->visual_index);
	        Bind_Raster_Ct(ct,ras,cv);
	    }

	    break;


	case RAS_Z_BUFFER:
	    mpg = Get_Raster(ras, RAS_MPG);
	    mpg_priv = (struct gt_mpg_info *) mpg->private;


	    /*
	     * If the correct value of RAS_Z_BUFFER is 
	     * already set, return now. 
	     */

	     if (mpg_priv->z_buf == value)
		return;


	    /* 
	     * If this raster doesn't have a unique mpg_info structure,
	     * create one now.
	     */

	    old_mpg_info = (struct mpg_info*) mpg->mpg_info;

	    if ( !mpg_priv->unique_mpg_info &&
		 !(mpg->mpg_info = (char *)mpg_info_copy(mpg->mpg_info))) {

		mpg->mpg_info = (char *) old_mpg_info;
		    break;
	    }



	    /* Add or Delete the Z-buffer */

	    scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;

	    if (value) {
		if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO) {
		    rval = mpg_insert_planegroup( 
				mpg->mpg_info, 
				ZBUF_PG_MONO, 
				MPG_CLIPPING, 
				gt_pg_to_phys_planes[ZBUF_PG_MONO],
				MPG_NOP, 0
			   );
		}
		else {
		    rval = mpg_insert_planegroup(
				mpg->mpg_info, 
				ZBUF_PG, 
				MPG_CLIPPING, 
				0, 
				MPG_NOP, 0
			   );
		}
	    }
	    else {
		if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO) {
		    rval = mpg_delete_planegroup(
				mpg->mpg_info, 
				ZBUF_PG_MONO, 
				gt_pg_to_phys_planes[ZBUF_PG_MONO]
			   ); 
		}
		else {
		    rval = mpg_delete_planegroup(
				mpg->mpg_info, 
				ZBUF_PG, 
				0
			   );
		}
	    }

	    if (rval == -1) {
		if (old_mpg_info != (struct mpg_info*) mpg->mpg_info) {
		       mpg_info_free(mpg->mpg_info);
		       mpg->mpg_info = (char *) old_mpg_info;
		}

		break;
	    }


	    /* Store new Z-buffer date */ 

	    mpg_priv->z_buf = value;
	    mpg_priv->unique_mpg_info = TRUE;

	    break;


	case RAS_STEREO:
	    mpg = Get_Raster(ras, RAS_MPG);
	    mpg_priv = (struct gt_mpg_info *) mpg->private;
	    scr_priv = (struct gt_scr_private *) ras->ras_screen->SCR_PRIVATE;

	    /*
	     * Allow request on stereo monitors only
	     */

	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO )
	        mpg_priv->stereo = value;

	    break;


	case RAS_ALLOC_WIDS:
	    mpg = Get_Raster(ras, RAS_MPG);


	    if (value >= 0 && ( !Get_Wid(mpg->wid,WID_UNIQUE) || 
		    		 Get_Wid(mpg->wid,WID_NUMBER) != value )) {

	        /* 
	         * Free wid(s).  Destroy_Wid checks object ref count and only
	         * completes the free if Wid is not in use elsewhere.
    	         */

	        ct = mpg->ct;
	        if (ct)
		    cv = Unbind_Raster_Ct(ct,ras);
	        else
		    cv = NULL;

	        Destroy_Wid(mpg->wid);
	        mpg->wid = wid = 0;


	        /* Get requested wids */ 

	        if (value > 0) {	

		    mpgi = (struct mpg_info *) mpg->mpg_info;

		    wid = Create_Wid(ras->ras_screen,
				     mpgi->mpg_drawing_planegroup, value );

		    if ( !wid && (value == 1) && ct) {
		        /* 
		         * No more wid's available so Let's get one back from
		         * the ct's. Unfortunately, this is non-trivial for
		         * more than one contiguous wid, so we limit it to
		         * getting one wid.
		         */

		        if (Force_Overload_Ct(ct))
			    wid = Create_Wid(ras->ras_screen,
					mpgi->mpg_drawing_planegroup, value);
		    }

		    if (wid) {

		        /* 
		         * Straight assignment, not Assign_Obj, since this is
		         * a newly created object 
		         */

		        mpg->wid = wid;
		        Set_Wid(mpg->wid,WID_UNIQUE,TRUE);

		        /* Initialize wid wlut entry values. */

		        gt_init_wlut_entry(ras, wid);
		    }
	        }


	        if (value == 0 || !wid) {
		    /* 
		     * Unique wid's were freed, 
		     * Reset VISUAL_INDEX to pickup shared wid's and 
		     * correct mpg_info. 
		     */

		    Set_Raster(ras, RAS_VISUAL_INDEX, mpg->visual_index);
	        }

	        if (ct) Bind_Raster_Ct(ct,ras,cv);
	    }

	    /* 
	     * If Window Grabber shared memory exists, 
	     * record the wid information there. 
	     */ 

#ifndef	SH_USER

	    infop = GT_WX_INFO(ras);;

	    if (infop) {
		infop->w_number_wids = Get_Wid(mpg->wid, WID_NUMBER);
		infop->w_start_wid = Get_Wid(mpg->wid, WID_VALUE);
		infop->w_wid = infop->w_start_wid;
	    }

#endif	/* SH_USER */
	    break;


	case RAS_ALLOC_FCS:

	    /* Allocate a Fast Clear plane Set(s) */

	    if (value < 0 || value > GT_NUM_FCS)
		break;


	    /* Free any existing fcs allocation */

	    mpg = Get_Raster(ras, RAS_MPG);
	    mpg_priv = (struct gt_mpg_info *) mpg->private;

	    infop = GT_WX_INFO(ras);

	    if (mpg_priv->number_fcs > 0) {
	        gt_fcs_free(ras);

#ifndef	SH_USER
	        if (infop) {
	            for (i=0; i<GT_NUM_FCS; i++) {
	                infop->wx_dbuf.device.hawk.gt_fcs[i] = -1;
		    }

		    infop->wx_dbuf.device.hawk.gt_nfcs = 0;
	        }
#endif	/* SH_USER */
	        /* fcs was freed, update mpg info */

	        gt_assign_mpg_info(ras);
	    }


	    /* Get unique fcs(s) */ 

	    if ( ! gt_fcs_alloc(
			Get_Screen(ras->ras_screen,SCR_DEV_FD), value, fcs ) ) 
		break;


	    /*
	     * Store the new fcs information 
	     */

	    for (i=0; i<GT_NUM_FCS; i++) {
	    	mpg_priv->fcs[i] = fcs[i];
#ifndef	SH_USER
	    	if (infop) {
		    if (fcs[i] == HKPP_FCS_DISABLE)
			infop->wx_dbuf.device.hawk.gt_fcs[i] = -1;
		    else
			infop->wx_dbuf.device.hawk.gt_fcs[i] = fcs[i];
		}
#endif	/* SH_USER */
	    }

#ifndef	SH_USER
	    if (infop) 
		infop->wx_dbuf.device.hawk.gt_nfcs = value;
#endif	/* SH_USER */

	    mpg_priv->number_fcs = value;


	    /* fcs plane groups were added, update mpg_info */

	    gt_assign_mpg_info(ras);

	    break;


	case RAS_BUFFER_DISPLAY:
	    mpg = Get_Raster(ras, RAS_MPG);


	    /* if allready correct value, return now */

	    if (value == mpg->display_buffer)
		return;

	    if ( Get_Wid(mpg->wid,WID_UNIQUE) && value >= 0 && 
		     (unsigned) value < mpg->buffer_count ) { 

		if (gt_select_buffer(ras->ras_screen, mpg, value)) {
		    mpg->display_buffer = value;
		    if (ras->RAS_DB_SIBLING) {
		        RASTER	r = ras->RAS_DB_SIBLING;
		    	do {
			    mpg = Get_Raster(r, RAS_MPG);
			    mpg->display_buffer = value;
			    r = r->RAS_DB_SIBLING;
			    assert(r != NULL);
		        } while (r != ras);
		    }  
		}
	    }
	    break;


	case RAS_BUFFER_COUNT:
	    mpg = Get_Raster(ras, RAS_MPG);
	    scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;

	    if ( value>0 && value <= (int) Get_Raster(ras, RAS_BUFFER_INFO)) { 
		/* 
		 * Multiple buffering requires an unique window ID.
		 * If this raster doesn't have one, get one now.
		 */

		if ( value > 1 && !(Get_Wid(mpg->wid,WID_UNIQUE)) )  
		    Set_Raster(ras, RAS_ALLOC_WIDS, 1);

		if (Get_Wid(mpg->wid,WID_UNIQUE))
		    mpg->buffer_count = value;


		/* Update mpg info to match new buffer count */

		gt_assign_mpg_info(ras);
	    }
	    break;


	case RAS_BUFFER_READ:
	    mpg = Get_Raster(ras, RAS_MPG);

	    if ( Get_Wid(mpg->wid,WID_UNIQUE) && 
		 value >= 0 && 
		 (unsigned) value < mpg->buffer_count) { 
		mpg->read_buffer = value;
	    }
	    break;


	case RAS_BUFFER_WRITE:
	    mpg = Get_Raster(ras, RAS_MPG);

	    if ( Get_Wid(mpg->wid,WID_UNIQUE) && 
		 value >= 0 && 
		 (unsigned) value < mpg->buffer_count) { 
		 mpg->write_buffer = value;
	    }
	    break;


	case RAS_DOUBLE_BUFFERED:
	    {
	      Unsgn32	oldval = ras->RAS_DOUBLE_BUFFERED;
	    
	      ras->RAS_DOUBLE_BUFFERED = value ?
		  RAS_DOUBLE_BUFFERED_ON : RAS_DOUBLE_BUFFERED_OFF;

              if (ras->RAS_DOUBLE_BUFFERED && (!oldval)) {
                  GT_MB_RAS_COUNT(ras) += 1;
              } else  if ((!ras->RAS_DOUBLE_BUFFERED) && oldval) {
		  RASTER sibling = ras->RAS_DB_SIBLING;
		  if (sibling) {
		      if (sibling->RAS_DOUBLE_BUFFERED) {
			  /* recursivly turn off double buffering
			   * stops when we get back to the first RASTER because
			   * we already set its RAS_DOUBLE_BUFFERED to FALSE
			   */
			  Set_Raster(sibling, RAS_DOUBLE_BUFFERED, 
				     RAS_DOUBLE_BUFFERED_OFF);
		      }
		      Assign_Obj(&(ras->RAS_DB_SIBLING), NULL);
		  }
		  GT_MB_RAS_COUNT(ras) -= 1;
	      }
	    }
	    break;


	case RAS_DB_SIBLING:
	    {
	      RASTER sib_ras = (RASTER) value;
	      if (sib_ras == NULL) {
		  if (ras->RAS_DB_SIBLING) {
		      if (ras->RAS_DB_SIBLING->RAS_DB_SIBLING == ras) {
			  /* was double buffered */
			  Assign_Obj(&(ras->RAS_DB_SIBLING->RAS_DB_SIBLING),
				     NULL);
		      } else {
			  /* 
			   * ras is multi buffered remove it from the list of
			   * siblings keeping the chain intact
			   */
			  RASTER r = ras->RAS_DB_SIBLING;
			  while (r->RAS_DB_SIBLING != ras) {
			      r = r->RAS_DB_SIBLING;
			      assert(r); /* make sure chain is valid */
			  }
			  /* reconnect the chain */
			  Assign_Obj(&(r->RAS_DB_SIBLING),
				 ras->RAS_DB_SIBLING);
		      }
		  }
		  Assign_Obj(&(ras->RAS_DB_SIBLING), NULL);
	      } else {
		  /* Set visual of ras to match sib_ras */
		  Set_Raster(ras, RAS_VISUAL_INDEX,
			     Get_Raster(sib_ras, RAS_VISUAL_INDEX));

		  /* Get Rid of old ct and WID if any */
		  mpg = Get_Raster(ras, RAS_MPG);
		  ct = mpg->ct;
		  if (ct) Unbind_Raster_Ct(ct,ras);

		  Destroy_Wid(mpg->wid);
		  mpg->wid = 0;

		  /* use the WID of the sib_ras */
		  mpg = Get_Raster(sib_ras, RAS_MPG);
		  Assign_Obj(&(Get_Raster(ras, RAS_MPG)->wid), mpg->wid);

		  Set_Raster(ras, RAS_BUFFER_COUNT,
			     Get_Raster(sib_ras, RAS_BUFFER_COUNT));

		  /*
		   * set these before setting sibling so they don't invalidate
		   * the sibling's clip lists
		   */
		  Set_Raster(ras, RAS_DIM, Get_Raster(sib_ras, RAS_DIM));
		  Set_Raster(ras, RAS_ORG, Get_Raster(sib_ras, RAS_ORG));

		  if (sib_ras->RAS_DB_SIBLING == NULL) {
		      /* first sibling for this raster */
		      Assign_Obj(&(sib_ras->RAS_DB_SIBLING), ras);
		      Assign_Obj(&(ras->RAS_DB_SIBLING), sib_ras);
		  } else {
		      /*
		       * more than one sibling -  add ras to the end of the 
		       * list of siblings
		       */
		      RASTER r;
		      for (r=sib_ras; (r->RAS_DB_SIBLING != NULL) && 
			              (r->RAS_DB_SIBLING != sib_ras);
		                       r = r->RAS_DB_SIBLING) ;

		      Assign_Obj(&(ras->RAS_DB_SIBLING), sib_ras);
		      assert(r!=NULL); /* logic of loop should prevent this */
		      Assign_Obj(&(r->RAS_DB_SIBLING), ras);
		  }
		  if (sib_ras->ras_clip_area_set)
		      Set_Raster(ras, RAS_CLIP_AREA,
				 Get_Raster(sib_ras, RAS_CLIP_AREA));
	      }
            }
	    break;


	case RAS_SERVER_ONLY:
	    scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;
	    fd = Get_Screen(ras->ras_screen,SCR_DEV_FD);

	    if (value) {
		scr_priv->server_only++;

	       	if (scr_priv->server_only == 1) {
		    if (ioctl(fd, FB_GRABHW, &rdata) == -1) {
#ifdef DEBUG
		        fprintf(stderr, "gtRas: FB_GRABHW failed\n");
#endif
		    }
		}
	    }
	    else {
		scr_priv->server_only--;

		/* 
		 * About to allow GT client draw access.  Notify 
		 * window grab code that client has the new clip list.
		 */ 

#ifndef	SH_USER
	        infop = GT_WX_INFO(ras);

		if (infop) 
		    infop->w_flag &= ~WMODIF;
#endif	/* SH_USER */

		/* Allow GT client access */ 

	       	if (scr_priv->server_only == 0) {
		    if (ioctl(fd, FB_UNGRABHW) == -1) {
#ifdef DEBUG
			fprintf(stderr, "gtRas: FB_UNGRABHW failed\n");
#endif
		    }
		}
	    }


	    if (scr_priv->server_only < 0) {
#ifdef DEBUG
		fprintf(stderr, "gtRas: unmatched server_only call\n"); 
#endif
		scr_priv->server_only = 0;
	    }

#ifdef WGAUXDEV
	    CheckAuxDevs(ras, value);
#endif WGAUXDEV
	    break;


	case RAS_WIN_GRAB:

	    if (ras->RAS_DOUBLE_BUFFERED) {
		/* MPG multibuffering is incompatible with the window grabber */
#ifdef DEBUG
		fprintf(stderr, "gtRas`set_raster: attempt to grab ");
		fprintf(stderr, "multibuffered RASTER failed\n");
#endif
		return;
	    }


	    /* "hardware clip" tracks window grabbed state */ 

	    Set_Raster(ras, RAS_HARDWARE_CLIP, value);

#ifndef	SH_USER
	    /* 
	     * Store buffer information for Window Grabber
	     */ 

	    infop = GT_WX_INFO(ras);

	    if (value && infop) {
		infop->wx_dbuf.read_buffer = 0;
		infop->wx_dbuf.write_buffer = 0;

	        mpg = Get_Raster(ras, RAS_MPG);
		switch (mpg->visual_index) {
	    	case VIS_8_BIT:
		    if (mpg->flavor == VIS_HARD) {
		        infop->wx_dbuf.device.hawk.gt_buf_pg[0] = GT_RED_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[1] = GT_RED_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[2] = GT_GREEN_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[3] = GT_GREEN_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[4] = GT_BLUE_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[5] = GT_BLUE_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[6] = GT_OVL_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[7] = GT_OVL_B; 
		    } else {
		        infop->wx_dbuf.device.hawk.gt_buf_pg[0] = GT_OVL_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[1] = GT_OVL_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[2] = GT_BLUE_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[3] = GT_BLUE_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[4] = GT_GREEN_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[5] = GT_GREEN_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[6] = GT_RED_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[7] = GT_RED_A; 
		    }
		    break;


	    	case VIS_24_BIT:
		    if (mpg->flavor == VIS_HARD) {
		        infop->wx_dbuf.device.hawk.gt_buf_pg[0] = GT_IMAGE_A; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[1] = GT_IMAGE_B; 
		    } else {
		        infop->wx_dbuf.device.hawk.gt_buf_pg[1] = GT_IMAGE_B; 
		        infop->wx_dbuf.device.hawk.gt_buf_pg[0] = GT_IMAGE_A; 
		    }
		    break;

		default:
#ifdef DEBUG
		    printf("gt RAS_WIN_GRAB, visual = %d!\n", ras->RAS_DEPTH);
#endif
		    break;
		}
	    }

#endif	/* SH_USER */
	    break;
     
	default:
	    return;
	}  
}


/****
 *
 * get_raster(ras, attr)
 *
 ****/
static int
get_raster(ras, attr)
	FAST RASTER ras;
	RAS_attr attr;
{
	FAST MPG mpg;
	struct gt_scr_private* scr_priv;

	switch(attr) {
	case RAS_HARDWARE_CLIP:
	    mpg = Get_Raster(ras, RAS_MPG);
	    return( ((struct gt_mpg_info *) mpg->private)->hw_clip);

	case RAS_Z_BUFFER:
	    mpg = Get_Raster(ras, RAS_MPG);
	    return( ((struct gt_mpg_info *) mpg->private)->z_buf);

	case RAS_STEREO:
	    mpg = Get_Raster(ras, RAS_MPG);
	    return( ((struct gt_mpg_info *) mpg->private)->stereo);

	case RAS_SERVER_ONLY:
	    scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;
	    return( scr_priv->server_only > 0 ? TRUE : FALSE);

	case RAS_ALLOC_FCS:
	    mpg = Get_Raster(ras, RAS_MPG);
	    return(((struct gt_mpg_info *) mpg->private)->number_fcs);

	case RAS_SCR_DB_RAS_COUNT:
	    return(GT_MB_RAS_COUNT(ras));

	case RAS_DGA_AVAILABLE:
            return( RAS_DGA_AVAIL ) ;

	default:
	    return(0);
	}
}


static void
destroy_screen(scr)
	FAST   SCREEN scr;
{
	/*
	 * If this is a "GT" screen, it is shared and should not
	 * not be destroyed.
	 */

	if (scr->SCR_PHYS_DEV != SCR_DEV_GT)
	    Call_Class(SCR_DEV_GENERIC, CLASS_SCR, SCR_OP_Destroy)(scr);
}


static RASTER
attach_screen(screen, ras)
	SCREEN screen;
	RASTER ras;
{
	GT_device  *gt;
	VISUAL_INFO vi;
	RASTER rval;
	int i;

	rval = (RASTER) Call_Class(SCR_DEV_GENERIC, 
				   CLASS_SCR, SCR_OP_Attach) (screen, ras);

	vi = (VISUAL_INFO)Get_Screen(screen, SCR_VISUAL_INFO);
	Set_Raster(ras, RAS_VISUAL_INDEX, vi->preferred_visual);

	/* 
	 * If this is the first attach screen call, also create and 
	 * initialize the remaining GT screens.
	 */

	if ( rval && !screen->SCR_PSCREENS[SOFT_WID_SCR]) {
	    gt = GT_DEVICE_POINTER(ras);

	    for (i=0; i<GT_NUM_SCREENS; i++) {
		if (!screen->SCR_PSCREENS[i]) {
		    SCREEN newscreen;
		    screen->SCR_PSCREENS[i] = newscreen = Copy_Screen(screen);
		    newscreen->SCR_CMAPS = NULL;
	            gt_init_screen(newscreen, i, gt);
#ifndef	ADD_OOM_CHECKS
		    Create_Screen_Cmaps(newscreen);
#else
		    if (!(Create_Screen_Cmaps(newscreen))) return(NULL);
#endif	ADD_OOM_CHECKS
		}
	    }
	}

	return(rval);
}
  

static void
destroy_raster(ras)
	FAST    RASTER ras;
{
	struct gt_mpg_info *mpg_priv;
	struct gt_scr_private* scr_priv;
	int fd;
	MPG mpg = Get_Raster(ras, RAS_MPG);

	if (Get_Raster(ras, RAS_DOUBLE_BUFFERED))
	    Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);


	/* Destroy Wid if not in use elsewhere */

	switch (mpg->visual_index) {

	case VIS_8_BIT:
	    if (mpg->wid ) {
	    	Destroy_Wid(mpg->wid);
		mpg->wid = 0;
	    }
	    break;

	case VIS_24_BIT:
	    if (mpg->wid && Get_Wid(mpg->wid, WID_UNIQUE))
	    	Destroy_Wid(mpg->wid);
		mpg->wid = 0;
	    break;

	default:
	    break;
	}


	/* Ungrab the GT accelerator hardware */

	scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;
	fd = Get_Screen(ras->ras_screen,SCR_DEV_FD);

	if (scr_priv->server_only) {
	    if (ioctl(fd, FB_UNGRABHW) == -1) {
#ifdef DEBUG
		fprintf(stderr, "gtRas: destroy_raster FB_UNGRABHW failed\n");
#endif
	    }
	}


	/* Free any fast clear plane sets used by this raster */

	mpg_priv = (struct gt_mpg_info*) mpg->private;

	if (mpg_priv->number_fcs > 0)
	    gt_fcs_free(ras);


	/*
	 * Destroy the mpg structures.
	 */

	if (mpg_priv->unique_mpg_info)
	    mpg_info_free(mpg->mpg_info); 

	pfree(mpg->private);
	pfree(mpg);
}

/****
 *
 * Write_Raster(ras, data, type)
 * Write the user's image data into the specified raster.
 *
 ****/
static void
write_raster(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;		/* RASTER object */
FAST    Unsgn8		*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
        RASTER  	temp_ras;
        Unsgn8		*save_ptr;
        POINT_B2D   	org;
	Unsgn32		width;

        if (!data) return;
	Lock_Cursor;
	if (Shape_Raster(ras))
	  {
	    FB_col = 1;
	    FB_bcol = 0;
	    FB_plane_enable = Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
	    FB_disp = 0;
	    FB_rop = CTX_ROP_DRAW;
            temp_ras = Create_Raster(RAS_MEMORY, NULL);
	    switch (type & RAS_DEPTH_MASK)
	      {
		case RAS_DEPTH_1:
		Set_Raster(temp_ras, RAS_DEPTH, 1);
		if (ras->ras_depth_index != RAS_DEPTH_1)
	  	  {
bad:	   	    Destroy_Obj(temp_ras);
	   	    Error_Internal(SH_RAS_UNS_COMB,
			"Write_Raster: Unsupported raster depth combination.");
		    Unlock_Cursor;
	   	    return;
	  	  }
		break;

		case RAS_DEPTH_8:
		Set_Raster(temp_ras, RAS_DEPTH, 8);
		if (ras->ras_depth_index != RAS_DEPTH_8) goto bad;
		break;

		case RAS_DEPTH_32:
		Set_Raster(temp_ras, RAS_DEPTH, 32);
		if (ras->ras_depth_index != RAS_DEPTH_32) goto bad;
       	      }
	    Set_Raster(temp_ras, RAS_DIM, Get_Raster(ras, RAS_DIM));
	    Point_B2D(&org, fracti(ras->RAS_ORG.x), fracti(ras->RAS_ORG.y));
            save_ptr = temp_ras->RAS_DATA;
            temp_ras->RAS_DATA = data;
            width = Get_Raster(ras, RAS_WIDTH);
            switch (temp_ras->RAS_DEPTH)
              {
           	case 1:
		temp_ras->RAS_LINEBYTES = (width + 7)/8;
                temp_ras->RAS_LINEBYTES =
                	((type & RAS_ALIGN_8) ?  temp_ras->RAS_LINEBYTES :
                  ((type & RAS_ALIGN_16) ? (temp_ras->RAS_LINEBYTES + 1) & ~1 :
			(temp_ras->RAS_LINEBYTES + 3) & ~3));
                break;

           	case 8:
		temp_ras->RAS_LINEBYTES = ((type & RAS_ALIGN_8) ?  width :
                		((type & RAS_ALIGN_16) ? (width + 1) & ~1 :
                                (width + 3) & ~3));
		break;

		case 32:
		temp_ras->RAS_LINEBYTES = width * 4;
		break;
	      }
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
	   		[0];

	    Init_GT_for_Rendering(ras, FB_attrs);

	    RenderCopy(ras, FB_attrs, &(ras->RAS_CLIP_AREA), temp_ras, &org);
            temp_ras->RAS_DATA = save_ptr;
            Destroy_Obj(temp_ras);
	  }
	Unlock_Cursor;
}


/****
 *
 * Store_Raster(ras, ctx)
 * Store screen area of context into raster.
 *
 ****/
static void
store_raster(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;
{
extern	SHAPE	sh_shape_temp;
FAST	RASTER	srcras;
FAST	Sgn32	x, y;
FAST	SHAPE	srcshape;

	Lock_Cursor;
	if (Clip_Raster(ctx->CTX_RASTER, ctx) && Shape_Raster(ras))
	  {
	    FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    srcras = Get_Context(ctx, CTX_RASTER);
	    x = ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    y = ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
            FB_pen.x = x = fracti( ras->RAS_ORG.x) - x;
            FB_pen.y = y = fracti( ras->RAS_ORG.y) - y;
	    x = floorfr(x);
	    y = floorfr(y);
	    srcshape = &(srcras->ras_clip_shape);
	    Translate_Shape(srcshape, x, y);
	    Intersect_Shape(srcshape, &(ras->RAS_CLIP_AREA), sh_shape_temp);
	    Translate_Shape(srcshape, -x, -y);
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip paths
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[FB_disp];

	    Init_GT_for_Rendering(ras, FB_attrs);

	    RenderCopy(ras, FB_attrs, sh_shape_temp, srcras, &FB_pen);
	  }
	Unlock_Cursor;
}

/****
 *
 * Color_Raster(ras, col)
 * Load color into GT registers
 *
 ****/
static void
color_raster(ras, col)
/*    --needs--                  */
FAST    RASTER  ras;
FAST    COLOR   *col;
{
	struct gt_scr_private* scr_priv; 
	GT_ctrl_regs *gtc = &(GT_DEVICE_POINTER(ras)->gt_cregs);

	scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;

	if (ras->RAS_DEPTH == 8) {
	    MPG mpg = Get_Raster(ras, RAS_MPG);
#ifdef	SH_USER
	    WXINFO* infop = NULL;
#else	/* SH_USER */
	    WXINFO* infop = GT_WX_INFO(ras);
#endif	/* SH_USER */
	    int channel = GT_WBUF_TO_CHAN(mpg, infop);

	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, col);
	    /* shift 8 bit color into the proper channel of 32 bit color reg */
	    gt_set_foreground_color(gtc, 
			GT_BYTE_COLOR_TO_PIXEL_COLOR(FB_col, channel), 
			scr_priv);
	} else {
	    FB_col = APPLY_CMAP_32(ras->RAS_CMAP, col);
	    gt_set_foreground_color(gtc, FB_col, scr_priv);
	}

	return;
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
extern	SHAPE	sh_shape_display_temp;
static	int	save_opt;
FAST	ENTRY	x, y;
	int	i, minx, miny;
	Sgn16	*xp;
static	Static_Obj(temp_shape, static struct class_SHAPE);


	/* deal with 16-bit overflow */
	if (opt & SHAPE_RECTLIST ) {
	    xp = (Sgn16 *)shape;
	    /* deal with 16-bit overflow */
	    for (i = count; i > 0; i--) {
		minx = Get_Raster(ras, RAS_XORG) + xoffset + *xp;
		if ((int)(minx + *((Unsgn16 *)(xp+2))) > 32767)
		    *((Unsgn16 *)(xp+2))  = 32767 - minx;
		miny = Get_Raster(ras, RAS_YORG) + yoffset + *(xp+1);
		if ((int)(miny + *((Unsgn16 *)(xp+3))) > 32767)
		    *((Unsgn16 *)(xp+3)) = 32767 - miny;
		xp += 4;
	    }
	}
	Lock_Cursor;				/* lock out cursor updates */

	if (!(opt & SHAPE_REPEAT)) {		/* do validation? */
	   if (!(opt & SHAPE_NOCLIP)) {
		if (!Clip_Raster(ras, ctx)) {		/* validate clip */
		   save_opt = -1;
		   goto exit;
		}
	   }
	   save_opt = opt;
	   if (!(save_opt & SHAPE_NOCLIP))
	      if (Get_Shape( &(ras->ras_clip_shape), SHAPE_RECT))
	      save_opt |= SHAPE_RECT_CLIP;
	   FB_rop = ctx->CTX_ROP;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &
		 	     Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
	   FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	   if (FB_fill_style = ctx->CTX_FILL_STYLE) {
              FB_fill_style &= CTX_FILL_STIPPLED;
	      FB_fill_raster = ctx->CTX_FILL_RASTER;
	      FB_fill_origin = ctx->CTX_FILL_ORG;
	      if (ras->RAS_DEPTH == 8 ) {
		  FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
		  FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	      } else {
		  FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_COLOR));
		  FB_bcol= APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	      }	
	   } else {
	      if (ras->RAS_DEPTH == 8 )
		  FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	      else
		  FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	   }
	   FB_rnd_shape = ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
                Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
                [RND_Shape][ctx->ctx_draw_disp];
	}

	if (!(save_opt & SHAPE_NOCLIP))
	   if (Get_Shape( &(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;
       
        Init_GT_for_Rendering(ras, FB_attrs);
 
	switch (save_opt) {
	    case 0:
	    case SHAPE_REPEAT:
	    case SHAPE_RECT_CLIP:
	    case SHAPE_RECT_CLIP | SHAPE_REPEAT:
		x = Get_Raster(ras, RAS_XORG);
		y = Get_Raster(ras, RAS_YORG);
		Translate_Shape(shape, x, y);
		if (Intersect_Shape( &(ras->ras_clip_shape),shape,
				    sh_shape_display_temp)
		     && (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))) {
			RenderShape(ras, FB_attrs, sh_shape_display_temp);
		}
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
		/* HERE:
		 * check fill style and if not fill solid proceed as below
		 * If fill solid traverse the rectangle list here
		 */
		if (FB_fill_style != CTX_FILL_SOLID) {
		    FAST Sgn16 ulx, uly, lrx, lry;
		    FAST SHAPE clip = &(ras->ras_clip_shape);

		    Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		    do {
			ulx = x + *rect_list++;
			uly = y + *rect_list++;
			lrx = ulx + *rect_list++;
			lry = uly + *rect_list++;
			if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
			if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
			if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
			if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
			if ((lrx > ulx) && (lry > uly)) { 
			    Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
			    RenderShape(ras, FB_attrs, &temp_shape);
			}
		    } while (--i > 0);

		} else { /* Fill Solid */
		    /* TODO: would this be faster if these were ints? */
		    FAST Sgn16 ulx, uly, width, height;
		    Sgn16 rbx = ras->ras_base.x;
		    Sgn16 rby = ras->ras_base.y;
                    Sgn16 clip_xmin = ras->ras_clip_shape.SHAPE_XMIN - rbx;
                    Sgn16 clip_xmax = ras->ras_clip_shape.SHAPE_XMAX - rbx - 1;
                    Sgn16 clip_ymin = ras->ras_clip_shape.SHAPE_YMIN - rby;
                    Sgn16 clip_ymax = ras->ras_clip_shape.SHAPE_YMAX - rby - 1;
 
		    Begin_Solid_Raster(ras);

                    gt_set_view_clip_bounds(gtc, clip_xmin, clip_ymin,
					clip_xmax, clip_ymax, gtsp);

		    do {
			ulx = x + *rect_list++ - rbx;
			uly = y + *rect_list++ - rby;
			width  = *rect_list++;
			height = *rect_list++;

                        gt_clip(ulx, width, clip_xmin, clip_xmax);
                        gt_clip(uly, height, clip_ymin, clip_ymax);

			if ((width > 0) && (height > 0))
			    Fill_Rectangle(ulx, uly, width, height);

		    } while (--i > 0);

		    End_Solid_Raster;
		}
	        break;
	    }

	   case SHAPE_RECTLIST:
	   case SHAPE_RECTLIST | SHAPE_NOCLIP:	   
	   {
	       FAST Sgn32 i = count;
	       FAST Sgn16 *rect_list = (Sgn16 *)shape;
	       FAST Sgn16 ulx, uly, lrx, lry;
	       FAST SHAPE clip = &(ras->ras_clip_shape);

	       x = Get_Raster(ras, RAS_XORG) + xoffset;
	       y = Get_Raster(ras, RAS_YORG) + yoffset;
	       Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	       /* HERE:
		* check fill style and if not fill solid proceed as below
		* If fill solid traverse the clip shape and rectangle list here
		*/
	       do {
		   ulx = x + *rect_list++;
		   uly = y + *rect_list++;
		   lrx = ulx + *rect_list++;
		   lry = uly + *rect_list++;
		   if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		   if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		   if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		   if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		   if ((lrx > ulx) && (lry > uly)) { 
		       Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		       Intersect_Shape(clip, &temp_shape,
					       sh_shape_display_temp);
		       if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY)) {
			   RenderShape(ras, FB_attrs, sh_shape_display_temp);
		       }
		   }
	       } while (--i > 0);
	       break;
	   }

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
	       if( Intersect_Shape( &(ras->ras_clip_shape), shape,
				    sh_shape_display_temp)
		     && (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))) {
			RenderShape(ras, FB_attrs, sh_shape_display_temp);
	       }
	       break;
	   } /* end switch */

exit:	
	Unlock_Cursor;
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
void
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
	RND_FUNC *rnd_func;
	void sh_fb_Vectors_Path();
	void sh_fb_Vectors_RenderLine();

	Lock_Cursor;		/* lock out cursor updates */

	/* validate clip */
	if (!Clip_Raster(ras, ctx))
		goto exit;

	/* use paths */
	if ((ctx->CTX_LINE_SIZE > 0) ||
		(ctx->CTX_LINE_STYLE && ctx->CTX_FILL_STYLE)) {
		sh_fb_Vectors_Path(ctx, pts, count, type, xoff, yoff);
		goto exit;
	}

	xoff += ras->RAS_ORG.x;
	yoff += ras->RAS_ORG.y;

	if (ras->ras_depth_index == RAS_DEPTH_8)
	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	else
	    FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_COLOR));

	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &
	    		  Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
        /*
	 * Take rop code from context, will be loaded in H/W register below
	 * and then set to SRC before actually drawing
         */
	FB_rop = ctx->CTX_ROP;
	FB_xorg = fracti(ras->RAS_ORG.x);
	FB_yorg = fracti(ras->RAS_ORG.y);
	FB_area_style = ctx->CTX_AREA_STYLE;
	FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	FB_ctx = ctx;

	if (ctx->CTX_LINE_STYLE) {
		FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		{
		    fract	*tDashPat;
		    int		tDashOff;

		    tDashPat = (fract *) Get_Context(ctx, CTX_LINE_PATTERN);
		    tDashOff = (int) Get_Pat(tDashPat, PAT_OFFSET);
		    FB_dash_offset = tDashOff;
		    FB_dash_pat = (fract *) Get_Pat(tDashPat, PAT_DATA);
		}
		FB_dash_idx = 0;

		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_DASH_FUN);
	}
	else {
		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
	}

	FB_rnd_line = ((RND_FUNC **) rnd_func)
		[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];

	Init_GT_for_Rendering(ras, FB_attrs);

	/*
	 * true rop is now loaded in hardware, change value in FB_attrs so that
	 * generic shapes code will just draw, otherwise rop gets applied twice!
	 */
	FB_rop = CTX_ROP_SRC;

	if (ctx->CTX_FILL_STYLE) {
		FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		FB_fill_style = ctx->CTX_FILL_STYLE & CTX_FILL_STIPPLED;
		FB_fill_raster = ctx->CTX_FILL_RASTER;
		FB_fill_origin = ctx->CTX_FILL_ORG;

	} else if (FB_rnd_line == (RND_FUNC) sh_gt_Vect) {
		/* solid, zero width */
		(void) sh_gt_DC_Vectors(ras, pts, count, type, xoff, yoff);
		goto exit;
	}

	FB_rnd_shape = ((RND_FUNC **) rnd_func)[RND_Shape][FB_disp];

	/* do it line by line */
	sh_fb_Vectors_RenderLine(ras, pts, count, type, xoff, yoff);

exit:
	Unlock_Cursor;
}


/****
 *
 * Init_Device_Raster(ras, startup)
 * Cleanup the GT raster device.
 *
 ****/

static int
init_device_raster(scrras, startup)
    FAST RASTER scrras;
    int         startup;
{
    /*    --uses-- */
    extern CONTEXT              sh_curs_ctx;
    COLOR                       color;
    int                         orig_pg;

    orig_pg = Get_Raster(scrras, RAS_PLNGRP);

    if (startup) {
	CONTEXT ctx;

	ctx = Create_Context(CTX_GENERIC, scrras);

	/* 
	 * Initialize WID and image planes.
	 * (clears any screen garbage present at startup time) 
	 */

	Set_Raster(scrras, RAS_PLNGRP, HARD_WID_PG);
  	Clear_Raster(scrras, ctx); 

	Set_Raster(scrras, RAS_PLNGRP, SOFT_WID_PG);
  	Clear_Raster(scrras, ctx); 

	Set_Raster(scrras, RAS_PLNGRP, IMAGE_OVER_PG_A);
  	Clear_Raster(scrras, ctx); 

	Set_Raster(scrras, RAS_PLNGRP, IMAGE_OVER_PG_B);
  	Clear_Raster(scrras, ctx); 

	Destroy_Context(ctx);
    } else {
        Set_Context(sh_curs_ctx, CTX_RASTER, scrras);

        /* Set the cursor plane to white in case it's the boot monitor */

        Set_Raster(scrras, RAS_PLNGRP, CURS_PG);
        Set_Context( sh_curs_ctx, CTX_PLANE_ENABLE, 
		 Get_Screen(scrras->ras_screen, SCR_MAX_PLANE_MASK) );
        Set_Context(sh_curs_ctx, CTX_BACK_COLOR, Color_Index(&color, 0));
        Clear_Context(sh_curs_ctx);

        /*
         ** Set the cursor enable plane, in case this is the boot
    	 ** monitor.
    	 */

        Set_Raster(scrras, RAS_PLNGRP, CURS_E_PG);
        Set_Context( sh_curs_ctx, CTX_PLANE_ENABLE, 
		 Get_Screen(scrras->ras_screen, SCR_MAX_PLANE_MASK) );
        Set_Context(sh_curs_ctx, CTX_BACK_COLOR, 
				 Color_Index(&color, 0xFFFFFFFF));
        Clear_Context(sh_curs_ctx);

        Set_Context(sh_curs_ctx, CTX_PLANE_ENABLE, ~0);
    }

    /* restore original planegroup */
    Set_Raster(scrras, RAS_PLNGRP, orig_pg);

   return(1);    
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
	break;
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
      default:
	sh_write_cmap8(cmap, data, format);
	break;
    }
}


static void
install_cmap(cmap)
/*    --needs--			 */
CMAP	cmap;    
{
	switch (cmap->cmap_vindex) {

	case VIS_8_BIT:
	    gt_load_clut( Get_Screen(cmap->cmap_screen, SCR_DEV_FD), 
			  cmap->cmap_hwindex, 0, cmap->CMAP_SIZE,
			  (Unsgn8 *)cmap->cmap_data,
			  ((Unsgn8 *)cmap->cmap_data) + cmap->CMAP_SIZE,
			  ((Unsgn8 *)cmap->cmap_data) + 2*cmap->CMAP_SIZE);
	    break;


	case VIS_24_BIT:
	    gt_load_clut( Get_Screen(cmap->cmap_screen, SCR_DEV_FD), 
			  GT_CLUT_INDEX_24BIT, 0, cmap->CMAP_SIZE,
			  (Unsgn8 *)cmap->cmap_data,
			  ((Unsgn8 *)cmap->cmap_data) + cmap->CMAP_SIZE,
			  ((Unsgn8 *)cmap->cmap_data) + 2*cmap->CMAP_SIZE);
	    break;

	default:
	    break;
	}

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
/*    --uses--			 */
extern	SHAPE	sh_shape_temp, sh_shape_temp2;
FAST	Sgn32	x,y;
	POINT_B2D 	o, d;
	SHAPE	clip = 0;

	if (!n) return;
	Lock_Cursor;

	if (!Clip_Raster(ras, ctx))
	  {
	    Unlock_Cursor;
	    return;
	  }
	FB_ctx = ctx;
/*
 * if cursor needs removed, do it
 */
	x = org->x + fracti(ras->RAS_ORG.x);
	y = org->y + fracti(ras->RAS_ORG.y);

/*
 * if X11 image text, first clear bounding box to background color
 */
	if (opt & GLYPH_OPT_CLEAR)
	  {
/*
 * convert org and dim to device coordinates
 */
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Point_B2D(&o, x + lfloorfr(((POINT_B2D *)org)->x),
			 y + lfloorfr(((POINT_B2D *)org)->y));
	   Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));
	   FB_fill_style = CTX_FILL_SOLID;
	   FB_disp = 0;
	   FB_rop = CTX_ROP_DRAW;
	   switch(ras->ras_depth_index)
	     {
		case RAS_DEPTH_1:
		FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_8:
		FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_32:
		FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		default:
		FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	     }
	   FB_rnd_shape = ((RND_FUNC **) 
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];

#ifdef SYSVR4
	   switch ((int)Inside_Shape( &(ras->ras_clip_shape), &o, &d))
#else
	   switch ((int)Inside_Shape( &(ras->ras_clip_shape), &o, &d))
#endif
	     {
	      case SHAPE_INSIDE:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if (!Get_Shape(sh_shape_temp, SHAPE_EMPTY)) {
		 Init_GT_for_Rendering(ras, FB_attrs);
		 RenderShape(ras, FB_attrs, sh_shape_temp);
	      }
	      break;

	      case SHAPE_TOUCH:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if(  Intersect_Shape( &(ras->ras_clip_shape), sh_shape_temp,
			sh_shape_temp2) && 
	           (!Get_Shape(sh_shape_temp2, SHAPE_EMPTY))) {
		 Init_GT_for_Rendering(ras, FB_attrs);
		 RenderShape(ras, FB_attrs, sh_shape_temp2);
  	      }
	      break;

	      case SHAPE_OUTSIDE:
	      Unlock_Cursor;
	      return;
	     }
	  }
	FB_fill_style = Get_Context(ctx, CTX_FILL_STYLE);
	FB_fill_origin = ctx->CTX_FILL_ORG;
	FB_fill_raster = ctx->CTX_FILL_RASTER;
	FB_disp = ctx->ctx_draw_disp & (FB_DRAW_PLANES | FB_ROP_FIELD);
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &
	    		  Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
	switch(ras->ras_depth_index)
	  {
	    case RAS_DEPTH_1:
	    FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    case RAS_DEPTH_8:
	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    case RAS_DEPTH_32:
	    FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    default:
	    FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	  }
	FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN)) [FB_fill_style];

	Init_GT_for_Rendering(ras, FB_attrs);

	RenderGlyph(ras, FB_attrs, gr,n,org,dim,opt,clip);

	Unlock_Cursor;
}

/****
 *
 * clear_raster(ras, ctx)
 * Clears a raster
 * 
 ****/
static void
clear_raster(ras, ctx)
/*    --needs--                  */
FAST    RASTER  ras;
FAST    CONTEXT ctx;
{
        Lock_Cursor;
        if (Shape_Raster(ras))
          {
           FB_rop = CTX_ROP_DRAW;
           FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &
	    		     Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);
           FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
           FB_rnd_shape = ((RND_FUNC **)
                Get_Screen(ras->ras_screen, SCR_FILL_FUN))
                [FB_CLIP_SHAPE * RND_OPERS + RND_Shape] [0];

	   Init_GT_for_Rendering(ras, FB_attrs);

           RenderShape(ras, FB_attrs, &(ras->RAS_CLIP_AREA));
          }
        Unlock_Cursor;
}



/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes that context clip shape has been completely
 * precalculated and needs no further intersection with source raster.
 *
 ****/
static void
display_raster(srcras, ctx, shape)
	/* --needs-- */
	FAST RASTER 	srcras;
	FAST CONTEXT 	ctx;
	SHAPE		shape;
{
	extern SHAPE	sh_shape_temp, sh_shape_temp1;
	FAST RASTER	dstras = ctx->CTX_RASTER;
	SHAPE		tshape, srcshape;
	FAST Sgn32	x, y;

	Lock_Cursor;
	if (Clip_Raster(dstras, ctx)) {
	    FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE &
	    		 Get_Screen(dstras->ras_screen, SCR_MAX_PLANE_MASK);

	    switch(dstras->ras_depth_index) {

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
	    else {
	        if (!shape) {
	            if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
			    Get_Raster(srcras, RAS_WIDTH),
			    Get_Raster(srcras, RAS_HEIGHT)))) {
		        Unlock_Cursor;
		        return;
		    }
	            tshape = Intersect_Shape(srcshape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	        }
	        else {
	           Translate_Shape(shape, x, y);
	           tshape = Intersect_Shape(shape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	           Translate_Shape(shape, -x, -y);
	        }
	    }
	    if (!tshape || Get_Shape(tshape, SHAPE_EMPTY)) {
		Unlock_Cursor;
		return;
	    }

	    /*
	     * Copy the source raster into the destination, using the 
	     * intersection of the two clip area.
	     */

	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
			[FB_disp];

	    /* 
	     * If the source is not a gt, we have to prepare the source,
	     * The destination is prepared in device specific code.
	     * NOTE: if source is a gt with a different screen object,
	     * the copy function needs to catch it.
	     */

	    if (srcras->ras_screen != dstras->ras_screen)
		Dispatch_Raster(srcras, 0, -1);

	    Init_GT_for_Rendering(dstras, FB_attrs);

	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
	}
	Unlock_Cursor;
}

/****
 *
 * Dispatch_Raster(ras, attrs, func)
 * GT raster dispatching.
 * The function is chosen from the device-specific dispatch tables.
 * Functions are:
 *
 *      RND_Shape	fill shape with color or texture
 *	RND_Copy	copy raster
 *	RND_Glyph	draw glyph list
 *
 * This function can also be called when the gt is a source raster
 * to set up the appropriate plane group for reading by passing it 
 * "-1" as the func parameter.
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
dispatch_raster(ras, attrs, func)
	/*    --needs--			 */
	RASTER 	ras;
	FAST FBATTR	*attrs;
	int	func;		/* which function to set up */
{
	switch (func) {

	   case RND_Shape:
	   FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(attrs->fill_style << FB_STYLE_SHIFT) | attrs->disp];
	   return;

	   case RND_Copy:
	   FB_rnd_copy = *((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_COPY_FUN)) [attrs->disp];
	   return;

	   case RND_Glyph:
	   FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN)) [attrs->fill_style];
	   return;

	   default:

	   Init_GT_for_Copying(ras);

	   return;
	}
}

static void
read_raster(ras, data, type)
/*    --needs--                  */
FAST	RASTER  ras;		/* RASTER object */
FAST    unsigned char *data;	/* -> data area */
FAST	RAS_data_type type;
{
    FBATTR	attrs;

    Lock_Cursor;

    memset(&attrs, 0, sizeof(FBATTR));
    attrs.rop = CTX_ROP_SRC;
    attrs.plane_enable = Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);

    Init_GT_for_Rendering(ras, &attrs);

    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Read)(ras, data, type);

    Unlock_Cursor;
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
    FBATTR	attrs;
    RASTER	rval;

    Lock_Cursor;

    memset(&attrs, 0, sizeof(FBATTR));
    attrs.rop = CTX_ROP_SRC;
    attrs.plane_enable = Get_Screen(rasi->ras_screen, SCR_MAX_PLANE_MASK);

    Init_GT_for_Rendering(rasi, &attrs);

    rval =  Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Image)
      (rasi, raso, ctx, odepth, gctransform,
       cvtransform, mapi, mapo, imagekind, transfers,
       fillRaster, 
       red_inverse, green_inverse, blue_inverse,
       grey_inverse);

    Unlock_Cursor;

    return rval;
}

static void
points_raster(ctx, points, npoints, xoffset, yoffset)
    CONTEXT ctx;
    short *points;
    int npoints, xoffset, yoffset;
{
    FBATTR	attrs;
    RASTER  ras = ((CONTEXT) ctx)->CTX_RASTER;

    Lock_Cursor;

    /*
     * sh_fb_DC_Plot_Points gets the attributes from the context
     * we set enough attributes to emulate a dumb frame buffer
     */
    memset(&attrs, 0, sizeof(FBATTR));
    attrs.rop = CTX_ROP_SRC;
    attrs.plane_enable = Get_Screen(ras->ras_screen, SCR_MAX_PLANE_MASK);

    Init_GT_for_Rendering(ras, &attrs);

    Call_Class(SCR_DEV_GENERIC, CLASS_RAS, RAS_OP_Points)
				(ctx, points, npoints, xoffset, yoffset);

    Unlock_Cursor;
}


/****
 *
 * Grab_Raster(ras, flag)
 * Grab or ungrab a raster.
 *
 * This is the new "/dev/winlock" protocol.  It is replacing the 
 * "RAS_WIN_GRAB" protocol.  At the GT device dependent level.  
 * Grab_Raster is a superset of the RAS_WIN_GRAB code.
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
grab_raster(ras, enable)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	int	enable;
{
	int rval, was_grabbed;

	if (ras->RAS_DOUBLE_BUFFERED) {
		/* MPG multibuffering is incompatible with the window grabber */
#ifdef DEBUG
		fprintf(stderr, "gtRas`grab_raster: attempt to grab ");
		fprintf(stderr, "multibuffered RASTER failed\n");
#endif
		return(0);
	}


	was_grabbed = wg_check_grab(ras);

	rval = ( wg_set_grab(ras, enable, 1) );

	/*
	 * If set_grab did not change grab state or
	 * or wg_set_grab failed, return now 
	 */

	if ( was_grabbed == wg_check_grab(ras) || rval == 0 )
	   return (rval);

	/* 
	 * Call the GT device specific RAS_WIN_GRAB set_raster code.  
	 * After RAS_WIN_GRAB is obsoleted, the code should be removed
	 *  from set_raster and moved here.
	 */

	set_raster(ras, RAS_WIN_GRAB, enable);

	return(rval);
}


/****
 *
 * Dispatch functions for RASTER operations
 *
 ****/
extern	void	sh_gt_Path_Raster();

CLASS_OPER  gt_ops_raster[RAS_OPERS] = {
	(CLASS_OPER)    destroy_raster,	/* destroy */
			NULL,
	(CLASS_OPER)    get_raster,
	(CLASS_OPER)    set_raster,
			NULL,	
	(CLASS_OPER)	read_raster,
	(CLASS_OPER)    write_raster,
	(CLASS_OPER)    display_raster,
	(CLASS_OPER)    store_raster,
			NULL,		/* attach */
	(CLASS_OPER)    sh_gt_Path_Raster,
	(CLASS_OPER)    color_raster,
	(CLASS_OPER)    clear_raster,
	(CLASS_OPER)    dispatch_raster,
#ifndef	SH_NO_GLYPHS
	(CLASS_OPER)    glyph_raster,
#else	/* SH_NO_GLYPHS */
			NULL,		/* glyphs */
#endif	/* SH_NO_GLYPHS */
	(CLASS_OPER)	image_raster,	/* image */
	(CLASS_OPER)	points_raster,	/* points */
			NULL,		/* clip */
	(CLASS_OPER)    shape_raster,
	(CLASS_OPER)    vectors_raster,
			NULL,		/* copy */
	(CLASS_OPER)	grab_raster,	/* op_grab */
	(CLASS_OPER) 	init_device_raster,    /* init device raster */

};

extern nullfunc() {}

/****
 *
 * Dispatch functions for CMAP operations
 *
 ****/
extern	int	sh_write_cmap8();
CLASS_OPER  gt_ops_cmap[CMAP_OPERS] = {
	NULL,                       /* destroy */
	(CLASS_OPER) init_cmap,     /* init */
	NULL,                       /* get */
	NULL,                       /* set */
	NULL,                       /* print */
	(CLASS_OPER) install_cmap,  /* install */
	NULL,			    /* remove */
	NULL,			    /* read */
	(CLASS_OPER) write_cmap,    /* write */
};


/****
 *
 * Dispatch functions for SCREEN operations
 *
 ****/

CLASS_OPER  gt_ops_screen[SCR_OPERS] = {
	(CLASS_OPER) 	destroy_screen,	/* destroy screen */
			NULL, 		/* init */           
			NULL,		/* get */
			NULL,		/* set */
			NULL,		/* print */
	(CLASS_OPER)	attach_screen	/* attach_screen */
};

#endif /* ~SH_NO_GT */
