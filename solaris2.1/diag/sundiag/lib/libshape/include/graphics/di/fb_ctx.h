#ident "@(#)fb_ctx.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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


/*
 * FB_CTX.H - Frame Buffer context internal header
 */

#ifndef	_SH_FB_CTX

/***
 *
 * Pipe type (ctx_pipe_type)
 * This field determines which pipeline is used. The possible flags are:
 *   FB_PIPE_VEC	thin, solid, fast vectors & curves
 *   FB_PIPE_AREA	Filled areas (polygons, curve bounded regions) 
 *
 *   FB_PIPE_HOL	thin, solid, fast vectors & curves with closure
 *   FB_PIPE_OUTL	thick, possibly patterned and/or hollow outlines
 *
 * The vector and hollow vector pipelines render immediately
 * the path is being processed. They are optimized to have separate
 * path traversal functions for fract/float, 
 * transformed/non-transformed. There is a special case optimization
 * for displaying vectors without closure. It is invoked if the
 * current path does NOT have a PATH_CLOSE within it.
 *
 * The area pipeline converts the path into an edge list in device
 * coordinates. The edge list may have curved edges. Rendering attributes
 * are used to dispatch to the appropriate routine to render the area
 * from its edge table description.
 *
 * The outline pipeline converts a complex (possibly curved, fat, textured)
 * outline into a path and strokes or fills it (depending on line width).
 *
 * The information in ctx_pipe_type is used for several different purposes:
 * 1. To select a pipeline and it's corresponding setup code
 *    for path traversal (see pathRas.c)
 * 2. To select the appropriate path traversal function
 * 3. To select the appropriate low-level rendering functions
 *
 * The values FB_PIPE_VEC/FB_PIPE_AREA/FB_PIPE_RASTER/FB_PIPE_GLYPH
 * select a particular low-level rendering routine dispatch table
 * from the SCREEN object (SCR_RND_FUN).
 * Similarly, the values FB_PIPE_VEC/FB_PIPE_AREA/FB_PIPE_HOL
 * select a path traversal routine from the  SCREEN object (SCR_PATH_FUN).
 * This is why it is OK for FB_PIPE_HOL/FB_PIPE_OUTL to be the same as
 * FB_PIPE_RASTER/FB_PIPE_GLYPH.
 *
 ***/
#define	FB_CLIP_SHAPE	1	/* clip to shape */

#define	FB_PIPE_MASK	0xE	/* pipeline mask */
#define	FB_PIPE_VEC	0	/* vector pipeline (thin) */
#define	FB_PIPE_AREA	2	/* area pipeline */
#define	FB_PIPE_HOL	4	/* hollow pipeline (thin, with closure) */
#define	FB_PIPE_OUTL    6       /* outline pipeline (thick) */

#define	FB_PIPE_RASTER	4
#define	FB_PIPE_GLYPH	6

/***
 *
 * Pipe dispatch (ctx_pipe_disp)
 * These flags determine which function is selected to transform and
 * render a path. Further dispatch is made within the lower-level rendering
 * functions for special cases. These flags are in addition to the TRANSFORM
 * type flags. FB_PIPE_xxx are the values as assigned to ctx_pipe_disp.
 * FB_DISP_xxx are the values after they have been shifted and or-ed
 * with the transform type flags (saved in FB_pipe_disp).
 *
 ***/
#define	FB_PIPE_SHAPE	0x02	/* bit 1: non-rectangular clip */
#define	FB_PIPE_CLIP	0x04	/* bit 2: view clipping enabled */

#define	FB_DISP_CLIP	(FB_PIPE_CLIP<<2)

/***
 *
 * Rendering function dispatch (ctx_draw_disp)
 * These flags determine which function is selected to render objects
 * to a raster within the vector and area pipelines.
 *
 *   FB_DRAW_PLANES		bit planes selected (1 bit)
 *   FB_ROP_FIELD		raster op (3 bits)
 *   FB_DRAW_AREA_STYLE		textured/stippled areas (2 bits)
 *
 ***/
#define	FB_DRAW_PLANES		0x01	/* bit planes selected? */
#define	FB_ROP_FIELD		0x0E	/* rop codes 3 bits long */
#define	FB_DRAW_AREA_STYLE	0x30	/* textured/stippled areas */
#define	FB_ROP_SHIFT		1
#define FB_STYLE_SHIFT          4
#define	FB_PIXEL_SHIFT		4

/***
 *
 * Graphics Pipeline Validation (ctx_pipe_flags)
 * The graphics pipeline has 3 separate components:
 * 1. transformation (model, view)
 * 2. clipping to view volume
 * 3. VDC to raster mapping
 * If an context attribute or context changes, the part of the
 * pipeline it affects is invalidated by INVALIDATE_PIPELINE.
 * When the pipeline is applied to a path, VALIDATE_PIPELINE
 * is called. It examines these flags and computes the appropriate
 * transforms or clip regions if they are out of date.
 *
 ***/
#define VALIDATE_PIPELINE(ctx) \
	 if (ctx->ctx_pipe_flags) Validate_Transform(ctx->ctx_ctm)
#define VALIDATE_CONSTRUCT(ctx) \
	 if (ctx->ctx_pipe_flags) Validate_Transform(ctx->ctx_trans_construct)

#define	VALIDATE_RENDER(ctx)


#define INVALIDATE_PIPELINE(ctx,what) CAT(CTX_INVAL_,what)(ctx)
#define	CTX_INVAL_TRANS(ctx) (ctx->ctx_pipe_flags |= CTX_TRANS_CHANGED)
#define	CTX_INVAL_CLIP(ctx) (ctx->ctx_pipe_flags |= CTX_CLIP_CHANGED)
#define	CTX_INVAL_VDC(ctx) (ctx->ctx_pipe_flags |= CTX_VDC_CHANGED)

#define	CTX_CLIP_CHANGED	1
#define	CTX_TRANS_CHANGED	2
#define	CTX_VDC_CHANGED		4


#define CTX_CLIP_PATH_SET	1
#define CTX_CLIP_AREA_SET	2
/***
 *
 * Constants to transtate from context rops to frame buffer rops. 
 *
 ***/
#define FB_ROP_DRAW     0
#define FB_ROP_PAINT    1
#define FB_ROP_XOR      2
#define FB_ROP_ERASE    3
#define FB_ROP_GENERIC  4

/***
 *
 * Hollow pipeline bits (FB_hol_close field)
 *	HOL_ON           hollow pipeline selected
 * 	HOL_MV           A Move operation has been encountered 
 *
 * Rendering actions based on FB_hol_close:
 *
 * Oper   hol_close		 Action
 * --------------------------------------
 * Move	 HOL_ON		          set HOL_MV (Move encountered)
 * Move  HOL_ON | HOL_MV          no action
 * Close HOL_ON | *		  clear HOL_MV, Draw to FB_hol_move
 *
 ***/
#define	HOL_ON	1	/* hollow pipeline selected */
#define	HOL_MV	2	/* move operation encountered */

#define	_SH_FB_CTX
#endif	/* _SH_FB_CTX */

