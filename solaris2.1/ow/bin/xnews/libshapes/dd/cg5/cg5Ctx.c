#ifndef lint
static char sccsid[] = "@(#)context.c 22.1 89/08/10 Copyright 1988 Sun Micro"; 
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@   @@@  @   @ @@@@@ @@@@@ @   @ @@@@@
 *	@     @   @ @@  @   @   @      @ @    @
 *	@     @   @ @ @ @   @   @@@@    @     @
 *	@     @   @ @  @@   @   @      @ @    @
 *	 @@@   @@@  @   @   @   @@@@@ @   @   @
 *
 *	Generic Framebuffer CONTEXT operators
 *
 ****/
#include "di/shapes.h"
#include "sh_draw.h"
#include "sh_CTX.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_LIGHTS.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/path.h"
#include "di/pt_type.h"
#include "di/fb_render.h"
#include "di/trans.h"
#include "gpx_misc.h"

extern int     sh_FB_ROP_TRANS [];
extern  GPX     cg5_context;
extern	TRANSFORM sh_identity_trans_bin;
static	POINT	p;
static  POINT	ctx_pen, ctx_path_pen, ctx_path_raster_pen;

/****
 *
 * RENDER_IMM(ctx)
 * Render the immediate mode path, if any.
 *
 ****/
#ifdef	NO_PATH_IMM
#define	RENDER_IMM(ctx)

#else
#define	RENDER_IMM(ctx)	{				\
	FAST PATH path = ctx->CTX_PATH;			\
	if ((path->PATH_TYPE == PATH_IMMEDIATE) &&	\
	     !Get_Context(ctx, CTX_EMPTY))		\
	Path_Raster(ctx->CTX_RASTER, path, ctx, CTX_RENDER); }
#endif	/* NO_PATH_IMM */

/****
 *
 * DESELECT(ctm, ctx, val)
 * Deselect the given transform as the pipeline transform for the
 * specified context.
 *
 ****/
#ifdef	NO_RTM
#define	DESELECT(ctm, ctx, val) if (ctm) {		\
	ctm->trans_val_func = sh_fb_rtm_fun[0];		\
	if (ctm->trans_select & val)			\
	   ctm->trans_mode |= CTM_CONSTRUCT; }

#else	/* NO_RTM */
#define	DESELECT(ctm, ctx, val) if (ctm) {		\
	ctm->trans_val_func = sh_fb_rtm_fun[0];		\
	if (ctm->trans_select & val)			\
	   ctm->trans_mode |=				\
		val & CTX_APPLY_RENDER ? CTM_RENDER : CTM_CONSTRUCT; }
#endif	/* NO_RTM */

/****
 *
 * Init_Obj(ctx, type, raster)
 * Generic CONTEXT initialization routine.
 *
 * returns:
 *   CONTEXT object handle (successful initialization)
 *   NULL (unsuccessful initialization, CONTEXT object freed)
 *
 ****/
static CONTEXT
init_context(fb, t, raster)
/*    --needs--				 */
FAST	CONTEXT fb;
	RASTER	raster;
	int	t;
{
    if (raster && (Get_Obj(raster, OBJ_BASE) != CLASS_RAS))
    {
	Error_Internal(SH_CTX_RAS,
		       "Init_Context: CTX_RASTER must be non-null.");
	Destroy_Obj(fb);
	return (NULL);
    }
/*
 * set foreground and background colors based on
 * current color model of raster
 */
    memset(fb, 0, sizeof(struct class_CTX));
#ifndef OWGX
    if (Get_Cmap(Get_Raster(raster, RAS_CMAP), CMAP_INPUT) == COL_INDEX)
    {
#endif /*OWGX*/
	Color_Index(&(fb->CTX_COLOR), 1);
	Color_Index(&(fb->CTX_BACK_COLOR), 0);
#ifndef OWGX
    }
    else
    {
	Color_RGB(&(fb->CTX_COLOR), 1, 1, 1);
	Color_RGB(&(fb->CTX_BACK_COLOR), 0, 0, 0);
    }
#endif /*OWGX*/
/*
 * give initial values to attributes
 */
    fb->CTX_AREA_STYLE = CTX_FILL_NONZERO;
    fb->CTX_ROP = CTX_ROP_DRAW;			/* current raster op */
    fb->CTX_PLANE_ENABLE = ~0;			/* raster plane enable mask */
    fb->CTX_LINE_CAP = CTX_CAP_BUTT;		/* butt cap */
    fb->CTX_LINE_JOIN = CTX_JOIN_MITER;		/* miter join */
    fb->CTX_MITER_LIMIT = 10.0;			/* miter limit = 10 */
    fb->CTX_LINE_STYLE = CTX_LINE_SOLID;	/* solid line */
#ifndef	NO_VIEW_CLIP
    Point_I2D(&(fb->CTX_CLIP_ORG), 0, 0);	/* unit clip volume */
    Point_I2D(&(fb->CTX_CLIP_DIM), 1, 1);
#endif
#ifndef	NO_VDC
    fb->CTX_VDC_MAP = CTX_MAP_RASTER;		/* clip to raster coords. */
#endif
    fb->ctx_clip_key = GET_KEY();		/* initialize clip key */
    fb->ctx_curve_form = (int) PATH_CURVE_BEZIER;	/* Bezier cubics */
    fb->ctx_curve_order = 4;
    fb->CTX_RASTER = Attach_Raster(raster, fb);
/*
 * Initialize static SHAPE object
 */
    Static_Shape(&(fb->CTX_CLIP_AREA), SHAPE_FIXSIZE, 0);
/*
 * Create current path, default to immediate mode
 */
    {
	FAST OBJID o;

	if (!(o = (OBJID) Temp_Path(PATH_IMMEDIATE, raster)))
	{
bad:	    Destroy_Context(fb);
            return (NULL);
	}
	Attach_Path(o, fb);
    }
/*
 * Initialize construct and rendering transforms
 */
    fb->ctx_ctm = sh_identity_trans_bin;
#ifndef	NO_RTM
    fb->ctx_trans_render = sh_identity_trans_bin;
#endif
    return (fb);
}

/****
 *
 * Copy_Context(src, dst)
 * Creates and copies a context as efficiently as possible.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
#define CLONE_TRANSFORM(dst,src,ctx)		\
	do					\
	{					\
	    FAST TRANSFORM t1;			\
	    t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	    Use_Obj(t1);			\
	    t1->trans_ctx = ctx;		\
	    dst = t1;				\
	} while(0)
#else
#define CLONE_TRANSFORM(dst,src,ctx)		\
	do					\
	{					\
	    FAST TRANSFORM t1;			\
	    t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	    if (!t1) return(NULL);		\
	    Use_Obj(t1);			\
	    t1->trans_ctx = ctx;		\
	    dst = t1;				\
	} while(0)
#endif	ADD_OOM_CHECKS
	
static CONTEXT
copy_context(srcctx, dstctx)
	CONTEXT srcctx;
FAST	CONTEXT	dstctx;
{
FAST	PATH	dstpath, srcpath;

    if (srcctx == dstctx)
	return (dstctx);
    if (dstctx)
    {
	assert(Get_Obj(dstctx, OBJ_BASE) == CLASS_CTX);
	sh_fb_Destroy_Context(dstctx);
	memcpy(dstctx, srcctx, Get_Obj(srcctx, OBJ_SIZE));
    }
    else if (dstctx = (CONTEXT) Copy_Obj(srcctx, 0))
	Use_Obj(dstctx);
    else return (NULL);	/* OOM OK */
/*
 * First, a little ad hoc ref count adjustment
 */
    Set_Obj(dstctx, OBJ_CLASS_TYPE, Get_Obj(srcctx, OBJ_CLASS_TYPE));
    Use_Obj(dstctx->CTX_RASTER);
    if (dstctx->CTX_LINE_PATTERN)
	Use_Obj(dstctx->CTX_LINE_PATTERN);
    if (dstctx->CTX_FILL_RASTER)
	Use_Obj(dstctx->CTX_FILL_RASTER);
#ifndef NO_CLIP_PATH
    if (dstctx->CTX_CLIP_PATH)
	Use_Obj(dstctx->CTX_CLIP_PATH);
#endif

    if (ShapeHasData( &(dstctx->CTX_CLIP_AREA)))
	Use_Obj(dstctx->CTX_CLIP_AREA.shape_obj);
/*
 * copy over the path
 */
    if (srcpath = srcctx->CTX_PATH)
#ifndef	ADD_OOM_CHECKS
	Clone_Path(srcpath, dstctx);
#else
	{ if (!(Clone_Path(srcpath, dstctx))) return(NULL); }
#endif	ADD_OOM_CHECKS
    else
	dstctx->CTX_PATH = NULL;
/*
 * For transforms, we need to clone
 */
    if (dstctx->CTX_VIEW_TRANSFORM)
	CLONE_TRANSFORM(dstctx->CTX_VIEW_TRANSFORM,
			srcctx->CTX_VIEW_TRANSFORM, dstctx);
#ifndef	NO_MODEL
    if (dstctx->CTX_MODEL_TRANSFORM)
	CLONE_TRANSFORM(dstctx->CTX_MODEL_TRANSFORM,
			srcctx->CTX_MODEL_TRANSFORM, dstctx);
#endif
#ifndef	NO_VDC
    if (dstctx->CTX_VDC_TRANSFORM)
	CLONE_TRANSFORM(dstctx->CTX_VDC_TRANSFORM,
			srcctx->CTX_VDC_TRANSFORM, dstctx);
#endif
#if	!defined(NO_MODEL) | !defined(NO_VDC)
    if (srcctx->ctx_trans_mv)
	CLONE_TRANSFORM(dstctx->ctx_trans_mv,
			srcctx->ctx_trans_mv, dstctx);
    else
	Assign_Obj(&(dstctx->ctx_trans_mv), NULL);
#endif

/*
 * How do we set transforms?
 */
#ifdef	NO_VIEW_CLIP
    switch (srcctx->CTX_PIPELINE &
	    (CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC))
#else
    switch (srcctx->CTX_PIPELINE &
	    (CTX_APPLY_MODEL | CTX_APPLY_VIEW |
	     CTX_APPLY_VDC | CTX_APPLY_CLIP))
#endif
    {
      default:
      case CTX_APPLY_MODEL | CTX_APPLY_VIEW:
      case CTX_APPLY_VIEW | CTX_APPLY_VDC:
      case CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC:

#if	!defined(NO_MODEL) | !defined(NO_VDC)
      case CTX_APPLY_MODEL | CTX_APPLY_VDC:
	dstctx->ctx_ctm = dstctx->ctx_trans_mv;
	break;
#endif

      case CTX_APPLY_VIEW:
	dstctx->ctx_ctm = dstctx->CTX_VIEW_TRANSFORM;
	break;

#ifndef	NO_MODEL
      case CTX_APPLY_MODEL:
	dstctx->ctx_ctm = dstctx->CTX_MODEL_TRANSFORM;
	break;
#endif

#ifndef	NO_VDC
      case CTX_APPLY_VDC:
	dstctx->ctx_ctm = dstctx->CTX_VDC_TRANSFORM;
	break;
#endif
    }
#ifndef	NO_RTM
    if (dstctx->CTX_PIPELINE & CTX_APPLY_RENDER)
	dstctx->ctx_trans_render = dstctx->ctx_ctm;
    else
	dstctx->ctx_trans_render = sh_identity_trans_bin;
#endif
    return (dstctx);
}

/****
 *
 * sh_fb_ctm_init(ctx, what)
 * Creates one or more of the following transforms:
 *
 *   CTX_MODEL_TRANSFORM	model transform
 *   CTX_VIEW_TRANSFORM		view transform
 *   CTX_VDC_TRANSFORM		VDC transform
 *   ctx_trans_mv		concatenation of model and view
 *
 * WHAT has one or more of the following bits set:
 *   CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
sh_fb_ctm_init(ctx, what)
/*    --needs--			 */
FAST	CONTEXT	ctx;
FAST	Unsgn8	what;
{
    FAST	TRANSFORM ctm;

    if (what == 0)
#ifndef	ADD_OOM_CHECKS
	return;
#else
	return(1);
#endif	ADD_OOM_CHECKS
/*
 * Create VIEW transform if necessary
 */
    if (what & CTX_APPLY_VIEW)
    {
	if (!ctx->CTX_VIEW_TRANSFORM)
	{
	    if (!(ctm = Create_Transform(TRANS_BIN | TRANS_2D,
					 ctx->CTX_RASTER)))
#ifndef	ADD_OOM_CHECKS
		return;
#else
		return(NULL);
#endif	ADD_OOM_CHECKS
	    ctx->CTX_VIEW_TRANSFORM = ctm;
	    Set_Transform(ctm, trans_ctx, ctx);
	    Set_Transform(ctm, trans_select, CTX_APPLY_VIEW);
	}
	if (what == CTX_APPLY_VIEW)
#ifndef	ADD_OOM_CHECKS
	    return;
#else
	    return(1);
#endif	ADD_OOM_CHECKS
    }

#ifndef	NO_MODEL
/*
 * Create MODEL transform if necessary
 */
    if (what & CTX_APPLY_MODEL)
    {
	if (!ctx->CTX_MODEL_TRANSFORM)
	{
	    if (!(ctm = Create_Transform(TRANS_BIN | TRANS_2D,
					 ctx->CTX_RASTER)))
#ifndef	ADD_OOM_CHECKS
		return;
#else
		return(0);
#endif	ADD_OOM_CHECKS
	    ctx->CTX_MODEL_TRANSFORM = ctm;
	    Set_Transform(ctm, trans_ctx, ctx);
	    Set_Transform(ctm, trans_select, CTX_APPLY_MODEL);
	}
	if (what == CTX_APPLY_MODEL) 
#ifndef	ADD_OOM_CHECKS
	    return;
#else
	    return(1);
#endif	ADD_OOM_CHECKS
    }
#endif	/* NO_MODEL */

#ifndef	NO_VDC
/*
 * Create VDC transform if necessary
 */
	if (what & CTX_APPLY_VDC)
	{
	    if (!ctx->CTX_VDC_TRANSFORM)
	    {
		if (!(ctm = Create_Transform(TRANS_BIN | TRANS_2D,
					     ctx->CTX_RASTER)))
#ifndef	ADD_OOM_CHECKS
		    return;
#else
		    return(0);
#endif	ADD_OOM_CHECKS
		ctx->CTX_VDC_TRANSFORM = ctm;
		Set_Transform(ctm, trans_ctx, ctx);
		Set_Transform(ctm, trans_select, CTX_APPLY_VDC);
		INVALIDATE_PIPELINE(ctx,VDC);
	    }
	    if (what == CTX_APPLY_VDC)
#ifndef	ADD_OOM_CHECKS
		return;
#else
		return(1);
#endif	ADD_OOM_CHECKS
	}
#endif	/* NO_VDC */

#if	!defined(NO_MODEL) || !defined(NO_VDC)
/*
 * Create concatenation transform if necessary
 */
    if (!ctx->ctx_trans_mv)
    {
	if (!(ctm = Create_Transform(TRANS_BIN | TRANS_2D,
				     ctx->CTX_RASTER)))
#ifndef	ADD_OOM_CHECKS
	    return;
#else
	    return(0);
#endif	ADD_OOM_CHECKS
	ctx->ctx_trans_mv = ctm;
	Set_Transform(ctm, trans_ctx, ctx);
	Set_Transform(ctm, trans_select,
		      CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC);
    }
#endif	/* NO_MODEL, NO_VDC */
#ifndef	ADD_OOM_CHECKS
    return;
#else
    return(1);
#endif	ADD_OOM_CHECKS
}

/****
 *
 * get_context(ctxobj, attr)
 * Get context attribute value.
 *
 * get_context(ctxobj, attr, val)
 * Set context attribute.
 *
 ****/
static int
get_context(ctx, attr)
/*    --needs--			 */
FAST	CONTEXT ctx;
	CTX_attr attr;
{
/*    --calls--			 */
    static	POINT	p;
    local	POINT	ctx_pen, ctx_path_pen, ctx_path_raster_pen;

    switch (attr)
    {
#ifndef	SH_SMALL
      case CTX_PICK_ID: 
	return (0);
#endif
      case CTX_RASTER_PEN:
	return ((int) &(ctx->CTX_RASTER_PEN));

      case CTX_PEN:
	{
	    Point_B2D(&ctx_pen,
		      ctx->CTX_RASTER_PEN.b.x, ctx->CTX_RASTER_PEN.b.y);
#ifndef	NO_RTM
	    VALIDATE_RENDER(ctx);
	    InversePoint_Transform(ctx->ctx_trans_render, &ctx_pen);
#endif
	    return ((int) &ctx_pen);
	}

      case CTX_PATH_PEN:
	if (!ctx->CTX_PATH) 
	    goto bad;
	else
	    switch (Pen_Path(ctx->CTX_PATH, &ctx_path_pen))
	    {
	      case 1:			/* path pen transformed */
		if (ctx->ctx_ctm->trans_mode & CTM_CONSTRUCT)
		{
		    VALIDATE_PIPELINE(ctx);
		    InversePoint_Transform(ctx->ctx_ctm, &ctx_path_pen);
		}

	      case 0:			/* path pen untransformed */
		break;

	      default:
bad:	   	Error_Context(ctx, SH_CTX_PATH_PEN,
		"Get_Context: Cannot get path pen, path empty or non-existent.");
	    }
	return ((int) &ctx_path_pen);

      case CTX_PATH_RASTER_PEN:
	if (RasterPen_Path(ctx->CTX_PATH, &ctx_path_raster_pen) == -1)
	   goto bad;
	return ((int) &ctx_path_raster_pen);

      case CTX_CLIP_AREA:
        if (ctx->ctx_clip_area_set)
            return (int) (&(ctx->CTX_CLIP_AREA));
        else
            return NULL;

#ifndef NO_CLIP_PATH
      case CTX_CLIP_PATH:
        if (ctx->ctx_clip_area_set == CTX_CLIP_AREA_SET)
	    Error_Context(ctx, SH_CTX_GET_CLIP,
                "Get_Context: Cannot get clip path, CTX_CLIP_PATH never been set
");
        return (int) ctx->CTX_CLIP_PATH;
        break;
#endif

      case CTX_ERROR:
        {
	    int n;

	    n = ctx->CTX_ERROR;
	    ctx->CTX_ERROR = 0;
	    return (n);
	}
       
      default:
	Error_Context(ctx, SH_CTX_ATTR,
		"Get_Context: Illegal context attribute.");
	return (0);
    }
}

/****
 *
 * set_context_i(ctxobj, attr, val)
 * Common Set_Context attributes (same between 2D and 3D)
 * 
 * This procedure intended only for integer values of 'val'
 *
 ****/
static int
set_context_i_cg5(ctx, attr, val)
/*    --needs--			 */
FAST	CONTEXT ctx;
	CTX_attr attr;
	int	val;
{
    RENDER_IMM(ctx);
    switch (attr)
    {
#if	!defined(NO_VIEW_CLIP) & !defined(NO_RTM)
/*
 * CTX_CLIP_PLANES set clipping planes
 * If clip status has changed, re-evaluate pipeline
 */
      case CTX_CLIP_PLANES:
	if ((ctx->CTX_CLIP_PLANES = val) &&
	    ((ctx->CTX_PIPELINE & (CTX_APPLY_CLIP | CTX_APPLY_RENDER)) ==
	     (CTX_APPLY_CLIP | CTX_APPLY_RENDER)) )
	{
	    if (!(ctx->ctx_pipe_disp & FB_PIPE_CLIP))
		Pipeline_Context(ctx, NULL);
	}
	else if (ctx->ctx_pipe_disp & FB_PIPE_CLIP)
	    Pipeline_Context(ctx, NULL);
	break;
#endif	/* NO_RTM, NO_VIEW_CLIP */

#ifndef	NO_VIEW_CLIP
/*
 * CTX_CLIP_ORG	world origin (center)
 * CTX_CLIP_DIM	world dimensions (distance to upper right)
 * Updates the context clip key to indicate raster/context clip
 * must be re-evaluated.
 */
      case CTX_CLIP_ORG:
	switch (Point_Type(val))
	{
	  case PT_BIN2D:
	    Point_B2D(&(ctx->CTX_CLIP_ORG),
		      ((POINT_B2D *) val)->x, ((POINT_B2D *) val)->y);
	    ctx->CTX_CLIP_ORG.b.z = 0;
	    break;

	  case PT_FLT2D:
	    Point_F2D(&(ctx->CTX_CLIP_ORG),
		      ((POINT_F2D *) val)->x, ((POINT_F2D *) val)->y);
	    ctx->CTX_CLIP_ORG.f.z = 0;
	    break;

	  case PT_BIN3D:
	    Point_F3D(&(ctx->CTX_CLIP_ORG),
		      floatfr(((POINT *) val)->b.x),
		      floatfr(((POINT *) val)->b.y),
		      floatfr(((POINT *) val)->b.z));
	    break;

	  case PT_FLT3D:
	    *((POINT_F3D *) &(ctx->CTX_CLIP_ORG)) = *((POINT_F3D *) val);
	    break;

	  default:
	    Error_Context(ctx, SH_PNT_TYPE,
			  "Set_Context: Illegal point type.");
	}
	INVALIDATE_PIPELINE(ctx,CLIP);
	INVALIDATE_PIPELINE(ctx,VDC);
	break;

      case CTX_CLIP_DIM:
	switch (Point_Type(val))
	{
	  case PT_BIN2D:
	    Point_B2D(&(ctx->CTX_CLIP_DIM),
		      ((POINT_B2D *) val)->x, ((POINT_B2D *) val)->y);
	    ctx->CTX_CLIP_DIM.f.z = 1;
	    break;

	  case PT_FLT2D:
	    Point_F2D(&(ctx->CTX_CLIP_DIM),
		      ((POINT_F2D *) val)->x, ((POINT_F2D *) val)->y);
	    ctx->CTX_CLIP_DIM.f.z = 1;
	    break;

	  case PT_BIN3D:
	    Point_F3D(&(ctx->CTX_CLIP_DIM),
		      floatfr(((POINT *) val)->b.x),
		      floatfr(((POINT *) val)->b.y),
		      floatfr(((POINT *) val)->b.z));
	    break;

	  case PT_FLT3D:
	    *((POINT_F3D *) &(ctx->CTX_CLIP_DIM)) = *((POINT_F3D *) val);
	    break;

	  default:
	    Error_Context(ctx, SH_PNT_TYPE,
			  "Set_Context: Illegal point type.");
	}
	INVALIDATE_PIPELINE(ctx,CLIP);
	INVALIDATE_PIPELINE(ctx,VDC);
	break;
#endif	/* NO_VIEW_CLIP */

#ifndef	SH_SMALL
/*
 * CTX_LIGHT	 group of light sources
 * The default is one light source in the center of the clip area with Z at
 * the farthest point (hither).
 */
      case CTX_LIGHT:
	if (val)
	    Attach_Light(val, ctx);
	else
	{
	    if (ctx->CTX_LIGHT) ctx->CTX_LIGHT->lg_ctx = NULL;
	    Assign_Obj(&(ctx->CTX_LIGHT), NULL);
	}
	break;
#endif	/* SH_SMALL */

/*
 * CTX_COLOR	current color
 * CTX_BACK_COLOR background color
 */
      case CTX_COLOR:
	ctx->CTX_COLOR = *((COLOR *) val);
	GPX_SET_COLOR(cg5_context,
		      Apply_Cmap(ctx->CTX_RASTER->RAS_CMAP,
				 &(ctx->CTX_COLOR)));
	break;
	
      case CTX_BACK_COLOR:
	ctx->CTX_BACK_COLOR = *((COLOR *) val);
	GPX_SET_BACKGROUND_COLOR(cg5_context,
				 Apply_Cmap(ctx->CTX_RASTER->RAS_CMAP,
					    &(ctx->CTX_BACK_COLOR)));
	break;
	
	/*
	 * CTX_ROP specifies the current raster operation for pixel blending. 
	 */
      case CTX_ROP:
	if (val >= (int) CTX_ROP_CLEAR && val <= (int) CTX_ROP_SET)
	{
	    ctx->CTX_ROP = (CTX_rop) val;
	    ctx->ctx_draw_disp &= ~FB_ROP_FIELD;
	    ctx->ctx_draw_disp |= (sh_FB_ROP_TRANS [val] << FB_ROP_SHIFT);
	}
	else Error_Context(ctx, SH_CTX_ROP,
			   "Set_Context: Illegal CTX_ROP value.");
	GPX_SET_ROP(cg5_context, ((ctx->CTX_ROP&0xf)<<1));
	break;
	
	/*
	 * CTX_PLANE_ENABLE specifies the raster plane enable mask. 
	 */
      case CTX_PLANE_ENABLE:
	ctx->CTX_PLANE_ENABLE = (CTX_plane_enable) val;
	ctx->ctx_draw_disp &= ~FB_DRAW_PLANES; 
	if ((val & 
	     Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK)) !=
	    Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK))
	    ctx->ctx_draw_disp |= FB_DRAW_PLANES;
	GPX_SET_BIT_PLANES(cg5_context,
			   (unsigned int)ctx->CTX_PLANE_ENABLE);
	break;
	
	/*
	 * CTX_LINE_STYLE line style
	 */
      case CTX_LINE_STYLE:
	ctx->CTX_LINE_STYLE = (CTX_line_style) val;
	if ((int) ctx->CTX_SHADE >= (int) CTX_SHADE_SOLID) break;
	ctx->ctx_pipe_type &= ~FB_PIPE_MASK;
	if (((CTX_line_style) val != CTX_LINE_SOLID) ||
	    (ctx->CTX_LINE_SIZE != 0))
	    ctx->ctx_pipe_type |= FB_PIPE_OUTL;
	GPX_SET_LINE_STYLE(cg5_context, ctx->CTX_LINE_STYLE);
        break;
	
	/*
	 * CTX_LINE_CAP	line cap
	 */
      case CTX_LINE_CAP:
	ctx->CTX_LINE_CAP = (CTX_line_cap) val;
	break;
	
	/*
	 * CTX_LINE_JOIN line join
	 */
      case CTX_LINE_JOIN:
	ctx->CTX_LINE_JOIN = (CTX_line_join) val;
	break;
	
	/*
	 * CTX_LINE_SIZE brush size for line (world units)
	 * A non-zero line size selects the OUTLINE pipeline.
	 */
      case CTX_LINE_SIZE:
	ctx->CTX_LINE_SIZE = val;
	if ((int) ctx->CTX_SHADE >= (int) CTX_SHADE_SOLID) break;
	ctx->ctx_pipe_type &= ~FB_PIPE_MASK;
	if ((ctx->CTX_LINE_STYLE != CTX_LINE_SOLID) ||
            (ctx->CTX_LINE_SIZE != 0))
	    ctx->ctx_pipe_type |= FB_PIPE_OUTL;
	GPX_SET_LINE_SIZE(cg5_context, ctx->CTX_LINE_SIZE);
	break;
	
	/*
	 * CTX_MITER_LIMIT miter limit
	 */
      case CTX_MITER_LIMIT:
	ctx->CTX_MITER_LIMIT = val;
	break;
	
	/*
	 * CTX_LINE_PATTERN pattern pointer representing line style.
	 */
      case CTX_LINE_PATTERN:
	Assign_Obj(&(ctx->CTX_LINE_PATTERN), (OBJID) val);
        break;
	
	/*
	 * CTX_FILL_STYLE Polygon/area fill style
	 */
      case	CTX_FILL_STYLE:
	ctx->CTX_FILL_STYLE = (CTX_fill_style) (val & 3);
	ctx->ctx_draw_disp &= ~FB_DRAW_AREA_STYLE;
	ctx->ctx_draw_disp |= (val & 3) << FB_STYLE_SHIFT;
	GPX_SET_FILL_STYLE(cg5_context, ctx->CTX_FILL_STYLE);
        break;
	
	/*
	 * CTX_FILL_RASTER Polygon/area texturing/stippling raster
	 */
      case	CTX_FILL_RASTER:
	Assign_Obj(&(ctx->CTX_FILL_RASTER), (OBJID) val);
	GPX_SET_TEXTURE(cg5_context,
			ctx->CTX_FILL_RASTER->RAS_DIM.x,
			ctx->CTX_FILL_RASTER->RAS_DIM.y,
			ctx->CTX_FILL_RASTER->RAS_DEPTH,
			ctx->CTX_FILL_RASTER->RAS_LINEBYTES,
			ctx->CTX_FILL_RASTER->RAS_DATA);
        break;
	
	/*
	 * CTX_FILL_ORG Polygon/area texturing/stippling raster reference origin
	 */
      case CTX_FILL_ORG:
	if (TypeFlt(((POINT_B2D *)val)->t))
	    Point_B2D(&(ctx->CTX_FILL_ORG),
		      ((POINT_F2D *) val)->x, ((POINT_F2D *) val)->y);
	else Point_B2D(&(ctx->CTX_FILL_ORG),
		       ((POINT_B2D *) val)->x, ((POINT_B2D *) val)->y);
	GPX_SET_TEXTURE_ORIGIN(cg5_context,
			       lfloorfr(ctx->CTX_FILL_ORG.x),
			       lfloorfr(ctx->CTX_FILL_ORG.y));
	break;
	
	/*
	 * CTX_SHADE fill mode
	 * If non-zero, move/draw sequences are rendered as polygons rather than
	 * vectors. If this attribute is changed in immediate mode, it forces
	 * the immediate mode path to be rendered. The AREA pipeline is selected
	 * for later dispatch to rendering routines.
	 */
      case CTX_SHADE:
	ctx->CTX_SHADE = (CTX_shade) val;
	ctx->ctx_pipe_type &= ~FB_PIPE_MASK;
	if (val >= (int) CTX_SHADE_SOLID)
	    ctx->ctx_pipe_type |= FB_PIPE_AREA;
	else if ((ctx->CTX_LINE_STYLE != CTX_LINE_SOLID) ||
		 (ctx->CTX_LINE_SIZE != 0))
	    ctx->ctx_pipe_type |= FB_PIPE_OUTL;
	GPX_SET_SHADE(cg5_context, ctx->CTX_SHADE);
	break;
	
#ifndef	NO_MODEL
	/*
	 * CTX_MODEL_TRANSFORM	model transformation matrix
	 */
      case CTX_MODEL_TRANSFORM:
	if ((TRANSFORM) val == ctx->CTX_MODEL_TRANSFORM) break;
	if (val)
	{
	    assert(Get_Obj(val, OBJ_BASE) == CLASS_TRANS);
	    if (Get_Transform(val, trans_ctx))
		/*	      ERROR: transform already being used */
		break;
	}
	else break;
	Set_Transform(val, trans_select, CTX_APPLY_MODEL);
	Set_Obj(val, OBJ_CLASS_TYPE, Get_Obj(ctx, OBJ_CLASS_TYPE));
	Pipeline_Context(ctx, val);
	if (ctx->CTX_MODEL_TRANSFORM)
	{
	    Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_mode, 0);
	    Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_select, 0);
	    Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_ctx, NULL);
	    if (ctx->ctx_ctm == ctx->CTX_MODEL_TRANSFORM)
	    {
#ifndef	NO_RTM
		if (ctx->CTX_PIPELINE & CTX_APPLY_RENDER)
		    ctx->ctx_trans_render = (TRANSFORM) val;
#endif
		ctx->ctx_ctm = (TRANSFORM) val;
		((TRANSFORM) val)->trans_mode |= CTM_PIPELINE;
	    }
	}
	Assign_Obj(&(ctx->CTX_MODEL_TRANSFORM), val);
	break;
#endif	/* NO_MODEL */
	
	/*
	 * CTX_VIEW_TRANSFORM view transformation
	 */
      case CTX_VIEW_TRANSFORM:
	if ((TRANSFORM) val == ctx->CTX_VIEW_TRANSFORM) break;
	if (val)
	{
	    assert(Get_Obj(val, OBJ_BASE) == CLASS_TRANS);
	    if (Get_Transform(val, trans_ctx))
		/*	      ERROR: transform already being used */
		break;
	}
	else break;
	Set_Transform(val, trans_select, CTX_APPLY_VIEW);
	Set_Obj(val, OBJ_CLASS_TYPE, Get_Obj(ctx, OBJ_CLASS_TYPE));
	Pipeline_Context(ctx, val);
	if (ctx->CTX_VIEW_TRANSFORM)
	{
	    Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, 0);
	    Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_select, 0);
	    Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_ctx, NULL);
	    if (ctx->ctx_ctm == ctx->CTX_VIEW_TRANSFORM)
	    {
#ifndef	NO_RTM
		if (ctx->CTX_PIPELINE & CTX_APPLY_RENDER)
		    ctx->ctx_trans_render = (TRANSFORM) val;
#endif
		ctx->ctx_ctm = (TRANSFORM) val;
		((TRANSFORM) val)->trans_mode |= CTM_PIPELINE;
	    }
	}
	Assign_Obj(&(ctx->CTX_VIEW_TRANSFORM), val);
	break;
	
#ifndef	NO_VDC
	/*
	 * CTX_VDC_MAP controls context to raster mapping
	 * Updates the context clip key to indicate raster/context clip
	 * must be re-evaluated.
	 */
      case CTX_VDC_MAP:
	INVALIDATE_PIPELINE(ctx,VDC);
	ctx->CTX_VDC_MAP = (CTX_vdc_map) val;
	break;
	
	/*
	 * CTX_VDC_TRANSFORM VDC transformation
	 */
      case CTX_VDC_TRANSFORM:
	if ((TRANSFORM) val == ctx->CTX_MODEL_TRANSFORM) break;
	if (val)
	{
	    assert(Get_Obj(val, OBJ_BASE) == CLASS_TRANS);
	    if (Get_Transform(val, trans_ctx))
		/*
		 *   ERROR: transform already being used
		 */
		break;
	}
	else break;
	Set_Transform(val, trans_select, CTX_APPLY_VDC);
	Set_Obj(val, OBJ_CLASS_TYPE, Get_Obj(ctx, OBJ_CLASS_TYPE));
	Pipeline_Context(ctx, val);
	if (ctx->CTX_VDC_TRANSFORM)
	{
	    Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_mode, 0);
	    Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_select, 0);
	    Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_ctx, NULL);
	    if (ctx->ctx_ctm == ctx->CTX_VDC_TRANSFORM)
	    {
#ifndef	NO_RTM
		if (ctx->CTX_PIPELINE & CTX_APPLY_RENDER)
		    ctx->ctx_trans_render = (TRANSFORM) val;
#endif
		ctx->ctx_ctm = (TRANSFORM) val;
		((TRANSFORM) val)->trans_mode |= CTM_PIPELINE;
	    }
	}
	Assign_Obj(&(ctx->CTX_VDC_TRANSFORM), val);
	break;
#endif	/* NO_VDC */
	
	/*
	 * CTX_RASTER	Current raster.
	 */
      case	CTX_RASTER:
	Attach_Raster(val, ctx);
	break;
	
	/*
	 * CTX_PATH	Current path.
	 */
      case	CTX_PATH:
	Update_Path(ctx->CTX_PATH, ctx);
        if (!val)
	    val = (int) Temp_Path(PATH_IMMEDIATE, ctx->CTX_RASTER);
        Attach_Path(val, ctx);
        Assign_Obj(&(ctx->CTX_PATH), (OBJID) val);
	break;
	
#ifndef NO_CLIP_PATH
	/*
	 * CTX_CLIP_PATH User clip path.
	 * Updates the context clip key to indicate raster/context clip
	 * must be re-evaluated (ctx_clip_key)
	 * Convert the path to a shape and store in CTX_CLIP_AREA.  If the
	 * PATH is set to NULL, resize CTX_CLIP_AREA to an empty shape.
	 */
      case	CTX_CLIP_PATH:
	if (val)
	{
	    if (Get_Obj(val, OBJ_BASE) != CLASS_PATH)
	    {
		Error_Context(ctx, SH_CTX_CLIP, 
			      "Set_Context: CTX_CLIP_PATH not a PATH object.");
		break;
	    }
	    Path_Shape( &(ctx->CTX_CLIP_AREA), val, ctx->CTX_AREA_STYLE);
	    ctx->ctx_clip_area_set = CTX_CLIP_PATH_SET;
	}else
	    ctx->ctx_clip_area_set = 0;
        ctx->ctx_clip_key = GET_KEY();
	
	Assign_Obj(&(ctx->CTX_CLIP_PATH), (OBJID) val);
	break;
#endif
	
	/*
	 * CTX_CLIP_AREA
	 */
      case    CTX_CLIP_AREA:
        if (val)
	{
	    if (Get_Obj(val, OBJ_BASE) != CLASS_SHAPE)
	    {   
		Error_Context(ctx, SH_CTX_AREA,
			      "Set_Context: CTX_CLIP_AREA not a SHAPE object.");
		break;
	    }      
	    Copy_Shape(val, &(ctx->CTX_CLIP_AREA), 0, 0); /* OOM OK - Assume data valid */
	    ctx->ctx_clip_area_set = CTX_CLIP_AREA_SET;
	}else
	    ctx->ctx_clip_area_set = 0;
        ctx->ctx_clip_key = GET_KEY();
#ifndef NO_CLIP_PATH
        Assign_Obj(&(ctx->CTX_CLIP_PATH), NULL);
#endif
        break;
	
	/*
	 * CTX_AREA_STYLE polygon closure style
	 *   CTX_CLOSE_SET	close automatically on attribute set
	 *   CTX_CLOSE_MOVE	close automatically on MOVE
	 *   CTX_CLOSE_OFF	require explicit close
	 *   CTX_FILL_EVEN	even/odd winding fill
	 *   CTX_FILL_NONZERO	non-zero winding fill
	 */
      case CTX_AREA_STYLE:
	ctx->CTX_AREA_STYLE = (CTX_area_style) val;
#ifndef	NO_CLOSE_MOVE
	if ((CTX_area_style) val & CTX_CLOSE_MOVE)
	    ctx->ctx_pipe_disp |= FB_PIPE_CM;
	else ctx->ctx_pipe_disp &= ~FB_PIPE_CM;
#endif
	break;
	
	/* 
	 * CTX_PIPELINE graphics pipeline options
	 *   CTX_APPLY_MODEL    apply model transform
	 *   CTX_APPLY_VIEW     apply view transform
	 *   CTX_APPLY_VDC      apply VDC transform
	 *   CTX_APPLY_CLIP	clip to view volume
	 *   CTX_APPLY_CONSTRUCT apply pipeline at path construction time
	 *   CTX_APPLY_RENDER	apply pipeline at render time
	 *
	 * 1. Allocate necessary transforms
	 * 2. Select transform side-effects based on new CTX_PIPELINE value
	 * 3. Establish new current transform
	 */ 
      case CTX_PIPELINE:
	Update_Path(ctx->CTX_PATH, ctx);
	ctx->CTX_PIPELINE = val;
	sh_fb_ctm_init(ctx, val);
	Pipeline_Context(ctx, NULL);
	break;
	
	/*
	 * CTX_PEN render pen position
	 * Transform the render pen and set the raster pen.
	 */
      case CTX_PEN:
    {
#if	SH_SMALL
	if (Type3D(val) &&
	    !(ctx->ctx_pipe_disp & FB_PIPE_3D))
	{
	    Display_Context(ctx, CTX_FLUSH);
	    if (!Set_Context(ctx, CTX_TYPE, CTX_3D))
		break;
	}
#endif
	ctx_pen = *((POINT *) val);
#ifndef	NO_RTM
	Clip_Raster(ctx->CTX_RASTER, ctx);
	VALIDATE_RENDER(ctx);
	Point_Transform(ctx->ctx_trans_render, &ctx_pen);
#endif	/* NO_RTM */
	if (TypeFlt(ctx_pen.f.t))
	    Point_B2D(&(ctx->CTX_RASTER_PEN),
		      fractf(ctx_pen.f.x), fractf(ctx_pen.f.y));
	else Point_B2D(&(ctx->CTX_RASTER_PEN),
		       ctx_pen.b.x, ctx_pen.b.y);
	break;
    }
	
	/*
	 * CTX_RASTER_PEN raster pen position (always POINT_B2D)
	 */
      case CTX_RASTER_PEN:
	if (TypeFlt(((POINT_B2D *) val)->t))
	    Point_B2D(&(ctx->CTX_RASTER_PEN),
		      ((POINT_F2D *) val)->x, ((POINT_F2D *) val)->y);
	else Point_B2D(&(ctx->CTX_RASTER_PEN),
		       ((POINT_B2D *) val)->x, ((POINT_B2D *) val)->y);
	break;
	
	/*
	 * CTX_PATH_RASTER_PEN path pen position in device coords (always B2D).
	 * If the current path is frozen, unfreeze it so we can add to the end.
	 * If we are putting a MOVE or MOVEREL after a MOVE, collapse them.
	 */
      case CTX_PATH_RASTER_PEN:
    {
	FAST PATH path = ctx->CTX_PATH;
	
#ifndef	ADD_OOM_CHECKS
	if (PathFrozen(path)) Extend_Path(path, 0);
#else
	if (PathFrozen(path)) if (!(Extend_Path(path, 0))) return(NULL);
#endif	ADD_OOM_CHECKS
	Update_Path(path, ctx);
	if (!Get_Context(ctx, CTX_EMPTY))
	{
	    FAST POINT_B2D *pptr = (POINT_B2D *) (ctx->ctx_buf_ptr - 1);
	    
	    if ((pptr->t == PT_MOVE_B2D) &&
		(Get_Path(path, path_penofs) < Get_Path(path, path_cur)))
	    {
		if (((POINT_B2D *) val)->t == PT_MOVE_B2D)
		{
		    pptr->x = ((POINT_B2D *) val)->x;
		    pptr->y = ((POINT_B2D *) val)->y;
	        }
		else if (((POINT_B2D *) val)->t == PT_MOVEREL_B2D)
		{
		    pptr->x += ((POINT_B2D *) val)->x;
		    pptr->y += ((POINT_B2D *) val)->y;
	        }
		break;
	    }
	}
	Draw(ctx, val);
	++(path->path_mark);
	break;
    }
	
	/*
	 * CTX_3D (Internal) Set context to allow 3D rendering
	 * Switches from 2D to 3D mode. All attributes are converted from 2D fract
	 * to 3D float representation.
	 *
	 * notes:
	 * Initially, and as long as no 3D operations are done,
	 * a context is considered 2D. When the first 3D operation is done,
	 * the context is switched to a 3D version of the CONTEXT class.
	 * Once switched, it can never go back. A 3D operation is defined as:
	 * 1) Specifying a 3D point as any attribute
	 * 2) Passing a 3D point to any graphics operation
	 * 3) Setting the current transform to a 3D transform
	 *    A 3D transform is constructed by:
	 *    1) Passing a 3D point to Scale or Translate
	 *    2) Rotating about the X or Y axis
	 *    3) Copying a 3D transform
	 *    4) Multiplying by a 3D transform
	 *    5) Setting the transform (via Set_Transform)
	 */
      case	CTX_TYPE:
	switch (val)
	{
#ifndef	SH_SMALL
	  case	CTX_3D:
	    ctx->ctx_pipe_disp |= FB_PIPE_3D;
#ifndef	NO_VIEW_CLIP
	    if (!TypeFlt(ctx->CTX_CLIP_ORG.b.t))
		Point_F3D(&(ctx->CTX_CLIP_ORG), floatfr(ctx->CTX_CLIP_ORG.b.x),
			  floatfr(ctx->CTX_CLIP_ORG.b.y), 0.0);
	    if (!TypeFlt(ctx->CTX_CLIP_DIM.b.t))
		Point_F3D(&(ctx->CTX_CLIP_DIM), floatfr(ctx->CTX_CLIP_DIM.b.x),
			  floatfr(ctx->CTX_CLIP_DIM.b.y), 1.0);
#endif	/* NO_VIEW_CLIP */
#ifndef NO_MODEL
	    if (ctx->CTX_MODEL_TRANSFORM)
		Set_Transform(ctx->CTX_MODEL_TRANSFORM, TRANS_TYPE, 
			      Get_Transform(ctx->CTX_MODEL_TRANSFORM, TRANS_TYPE) | TRANS_3D);
#endif
	    if (ctx->CTX_VIEW_TRANSFORM)
		Set_Transform(ctx->CTX_VIEW_TRANSFORM, TRANS_TYPE, 
			      Get_Transform(ctx->CTX_VIEW_TRANSFORM, TRANS_TYPE) | TRANS_3D);
#ifndef	NO_VDC
	    if (ctx->CTX_VDC_TRANSFORM)
		Set_Transform(ctx->CTX_VDC_TRANSFORM, TRANS_TYPE,
			      TRANS_FLT | TRANS_3D | TRANS_SCALE | TRANS_TRANSLATE);
#endif	/* NO_VDC */
	    ctx->ctx_pipe_flags = CTX_CLIP_CHANGED | CTX_VDC_CHANGED | CTX_TRANS_CHANGED;
	    VALIDATE_RENDER(ctx);
#endif	/* SH_SMALL */
	    
	  case	CTX_GENERIC:
	    return (YES);
	    
	  default:
	    return (NO);
	}
    }
    return (0);
}

/****
 *
 * set_context_f(ctxobj, attr, val)
 * Common Set_Context attributes (same between 2D and 3D)
 *
 * This procedure intended only for FLOAT values of 'val'
 *
 ****/
static void
    set_context_f_cg5(ctx, attr, val)
/*    --needs--			 */
FAST	CONTEXT ctx;
CTX_attr attr;
float	val;
{
    RENDER_IMM(ctx);
    switch (attr)
    {
#ifndef	SH_SMALL
	
	/*
	 * CTX_TRANSPARENCY	transparency (0 - 1)
	 * CTX_AMBIENT		ambient light (0 - 1)
	 * CTX_DIFFUSE		diffuse reflection (0 - 1)
	 * CTX_SPECULAR		specular reflection (0 - 1)
	 * CTX_SPEC_POWER	specular power (positive)
	 */
      case CTX_TRANSPARENCY:
	if (val < 0.0) val = 0.0;
	else if (val > 1.0) val = 1.0;
	ctx->CTX_TRANSPARENCY = val;
	break;
	
      case CTX_AMBIENT:
	ctx->CTX_AMBIENT = val;
	break;
	
      case CTX_DIFFUSE:
	if (val < 0.0) val = 0.0;
	ctx->CTX_DIFFUSE = val;
	break;
	
      case CTX_SPECULAR:
	if (val < 0.0) val = 0.0;
	ctx->CTX_SPECULAR = val;
	break;
	
      case CTX_SPEC_POWER:
	if ((ctx->CTX_SPEC_POWER = val) < 0.0)
	    ctx->CTX_SPEC_POWER = 0.0;
	break;
#endif	/* SH_SMALL */
	
    }
}

#ifdef	DEBUG
/****
 *
 * print_context(ctxobj)
 *	
 ****/
static void
    print_context(ctx)
FAST CONTEXT ctx;
{
    Update_Path(ctx->CTX_PATH, ctx);
    Print_Path(ctx->CTX_PATH);
}

#else	DEBUG
static void print_context() {}
#endif

/****
 *
 * extend_context(ctxobj)
 * Extends the current path
 *
 ****/
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
    extend_context(ctx)
/*    --needs--                  */
FAST	CONTEXT ctx;
{
    int path_resize = ExtendSize_Path(ctx->CTX_PATH);
#ifndef	ADD_OOM_CHECKS
    Extend_Path(ctx->CTX_PATH, path_resize);
#else
    return((int)Extend_Path(ctx->CTX_PATH, path_resize));
#endif	ADD_OOM_CHECKS
}


#ifdef	NO_VDC
static void winview_context() {};
static void winview_context_flt() {};

#else	/* NO_VDC */
/****
 *
 * Winview_Context(fb)
 * Compute 3D transformation to map world clip space to raster viewport.
 * 
 * uses:
 *  VDC_TRANSFORM
 *
 * The VDC coordinate space has origin at CLIP_ORG and upper right
 * right at CLIP_ORG + CLIP_DIM. Similarly, the raster viewport has
 * origin at Vorg and upper right at Vorg + Vdim. If Pv is a point in
 * the raster viewport and Pw is a point in VDC coordinates:
 *
 *	Pv = Pw * VDCscale + VDCtrans 
 *
 * To automatically compute the VDC transform for CTX_SCALE_ALL case:
 *
 *							     Worg + Wdim
 *   +------------CLIP_ORG + CLIP_DIM   +-------------------(Wdx, 0, Wdz)
 *   |                             |    |                           |
 *   |                             |    |                           |
 *   |             Pw              |    |            Pr             | 
 *   |                             |    |                           |
 *   |                             |    |  Worg                     |
 *  CLIP_ORG-----------------------+  (Wdx/2, Wdy/2, Wdz/2)---------+
 *
 *	Worg + Wdim = (CLIP_ORG + CLIP_DIM) * VDCscale + VDCtrans
 *	Worg = CLIP_ORG * VDCscale + VDCtrans
 *
 *	VDCscale = Wdim / CLIP_DIM = (Wdx/2, -Wdy/2, Wdz/2) / CLIP_DIM
 *	VDCtrans = Worg - Wdim  / CLIP_DIM * CLIP_ORG
 *		 = Worg - VDCscale * CLIP_ORG
 *		 = (Wdx/2, Wdy/2, Wdz/2) - VDCscale * CLIP_ORG
 *
 * notes:
 * CTX_VDC_MAP controls how the clip area in VDC space (CLIP_ORG, CLIP_DIM)
 * is mapped onto the raster.
 * CTX_MAP_ALL
 *	the clip area is scaled in both X and Y directions to map
 *	exactly onto the raster. CTX_VDC_TRANSFORM is set automatically.
 * CTX_MAP_ASPECT
 *	a square aspect ratio is maintained by setting CTX_VDC_TRANSFORM
 * CTX_MAP_OFF
 *	VDC_TRANSFORM specifies the mapping
 * CTX_MAP_RASTER
 *	Set the clip area to be the raster and preserve this
 *	thru raster resizes. VDC space is raster space. CTX_VDC_TRANSFORM
 *	is identity and CLIP_ORG/CLIP_DIM describe the raster.
 *
 ****/
static void
    winview_context_flt(ctx)
/*    --needs--			 */
FAST	CONTEXT	ctx;
{
    /*    --uses--			 */
    FAST	float	w, h;
    FAST	COORD_3D *dim;
    static	MTX_FLT	vdc = {
	1.0,	0.0,	0.0,	0.0,
	0.0,	1.0,	0.0,	0.0,
	0.0,	0.0,	1.0,	0.0,
	0.0,	0.0,	0.0,	1.0 };
    
    dim = (COORD_3D *) Get_Raster(ctx->CTX_RASTER, RAS_DIM);
    w = floatfr(dim->x) / 2.0;
    h = floatfr(dim->y) / 2.0;
    
#ifdef	NO_VIEW_CLIP
    if (ctx->CTX_VDC_TRANSFORM &&
	ctx->CTX_VDC_MAP == CTX_MAP_RASTER)
	Identity_Transform(ctx->CTX_VDC_TRANSFORM);
    
#else	/* NO_VIEW_CLIP */
    switch (ctx->CTX_VDC_MAP)		/* automatically scale? */
    {
	/*
	 * CTX_MAP_RASTER
	 * Set CLIP_ORG/CLIP_DIM to raster space, VDC_TRANSFORM to identity
	 */
      case CTX_MAP_RASTER:
	ctx->CTX_CLIP_ORG.f.x = w;
	ctx->CTX_CLIP_DIM.f.x = w;
	ctx->CTX_CLIP_ORG.f.y = h;
	ctx->CTX_CLIP_DIM.f.y = -h;
#ifndef SH_SMALL
	ctx->CTX_CLIP_ORG.f.t = PT_FLT3D;
	ctx->CTX_CLIP_DIM.f.t = PT_FLT3D;
	ctx->CTX_CLIP_ORG.f.z = dim->z;
	ctx->CTX_CLIP_DIM.f.z = dim->z;
#else
	ctx->CTX_CLIP_ORG.f.t = PT_FLT2D;
	ctx->CTX_CLIP_ORG.f.t = PT_FLT2D;
#endif SH_SMALL
	if (ctx->CTX_VDC_TRANSFORM)
	    Identity_Transform(ctx->CTX_VDC_TRANSFORM);
	return;
	/*
	 * CTX_MAP_ASPECT
	 * Preserve square aspect ratio by setting VDC_TRANSFORM.
	 */
      case CTX_MAP_ASPECT:
	if (w > h) w = h;
	else h = w;
	
	/*
	 * CTX_MAP_ALL
	 * Make VDC transform which maps clip area onto entire raster
	 *
	 *	(w = Wdx/2, h = Wdy/2, d = Wdz/2)
	 *	VDCscale = Wdim / CLIP_DIM = (Wdx/2, -Wdy/2, Wdz/2) / CLIP_DIM
	 *	VDCtrans = Worg - Wdim  / CLIP_DIM * CLIP_ORG
	 *		 = Worg - VDCscale * CLIP_ORG
	 *		 = (Wdx/2, Wdy/2, Wdz/2) - VDCscale * CLIP_ORG
	 */
      case CTX_MAP_ALL:
	if (!ctx->CTX_VDC_TRANSFORM) return;
	break;
	
      default: return;	/* for VDC_MAP_OFF, vdc should not be changed */
    }
    /*
     * 2D VDC Transform
     * 1. coerce CTX_CLIP_ORG to 2D float
     * 2. coerce CTX_CLIP_DIM to 2D float
     * 3. compute 2D VDC matrix
     */
    switch (ctx->CTX_CLIP_DIM.f.t | ctx->CTX_CLIP_ORG.f.t)
    {
      case PT_FLT2D:
	if (ctx->CTX_CLIP_ORG.b.t != ctx->CTX_CLIP_DIM.b.t)
	{
	    if (ctx->CTX_CLIP_ORG.f.t == PT_BIN2D)
	    {
		ctx->CTX_CLIP_ORG.f.x = floatfr(ctx->CTX_CLIP_ORG.b.x);
		ctx->CTX_CLIP_ORG.f.y = floatfr(ctx->CTX_CLIP_ORG.b.y);
	    }
	    if (ctx->CTX_CLIP_DIM.f.t == PT_BIN2D)
	    {
		ctx->CTX_CLIP_DIM.f.x = floatfr(ctx->CTX_CLIP_DIM.b.x);
		ctx->CTX_CLIP_DIM.f.y = floatfr(ctx->CTX_CLIP_DIM.b.y);
	    }
	}
	vdc[0][0] = w / ctx->CTX_CLIP_DIM.f.x;
	vdc[1][1] = -h / ctx->CTX_CLIP_DIM.f.y;
	vdc[3][0] = w - ctx->CTX_CLIP_ORG.f.x * vdc[0][0];
	vdc[3][1] = h - ctx->CTX_CLIP_ORG.f.y * vdc[1][1];
	Write_Transform(ctx->CTX_VDC_TRANSFORM, vdc,
			TRANS_SCALE | TRANS_TRANSLATE | TRANS_2D | TRANS_FLT);
	break;
	
#ifndef	SH_SMALL
	/*
	 * 3D VDC Transform
	 * 1. coerce CTX_CLIP_ORG to 3D float
	 * 2. coerce CTX_CLIP_DIM to 3D float
	 * 3. compute 3D VDC matrix
	 */
      case PT_FLT3D:
	if (ctx->CTX_CLIP_ORG.b.t != ctx->CTX_CLIP_DIM.b.t)
	{
	    switch (ctx->CTX_CLIP_ORG.f.t)
	    {
	      case PT_BIN2D:
		ctx->CTX_CLIP_ORG.f.x = floatfr(ctx->CTX_CLIP_ORG.b.x);
		ctx->CTX_CLIP_ORG.f.y = floatfr(ctx->CTX_CLIP_ORG.b.y);
		
	      case PT_FLT2D:
		ctx->CTX_CLIP_ORG.f.t = PT_FLT3D;
		ctx->CTX_CLIP_ORG.f.z = 1.0;
		break;
	    }
	    switch (ctx->CTX_CLIP_DIM.f.t)
	    {
	      case PT_BIN2D:
		ctx->CTX_CLIP_DIM.f.x = floatfr(ctx->CTX_CLIP_DIM.b.x);
		ctx->CTX_CLIP_DIM.f.y = floatfr(ctx->CTX_CLIP_DIM.b.y);
		
	      case PT_FLT2D:
		ctx->CTX_CLIP_DIM.f.t = PT_FLT3D;
		ctx->CTX_CLIP_DIM.f.z = 1.0;
		break;
	    }
	}
	vdc[0][0] = w / ctx->CTX_CLIP_DIM.f.x;
	vdc[1][1] = -h / ctx->CTX_CLIP_DIM.f.y;
	vdc[3][0] = w - ctx->CTX_CLIP_ORG.f.x * vdc[0][0];
	vdc[3][1] = h - ctx->CTX_CLIP_ORG.f.y * vdc[1][1];
    {
	FAST float d;
#ifdef SH_SMALL
	d = 0.5;
#else
	d = dim->z / 2.0;
#endif
	vdc[2][2] = d / ctx->CTX_CLIP_DIM.f.z;
	vdc[3][2] = d - ctx->CTX_CLIP_ORG.f.z * vdc[2][2];
    }
	Write_Transform(ctx->CTX_VDC_TRANSFORM, vdc,
			TRANS_SCALE | TRANS_TRANSLATE | TRANS_3D | TRANS_FLT);
	break;
    }
#endif	/* SH_SMALL */
#endif	/* NO_VIEW_CLIP */
}

/****
 *
 * Winview_Context(fb, ras)
 * Compute 2D transformation to map world clip space to raster viewport.
 *
 * notes:
 * Currently, we compute a floating 2D viewing matrix. This should be changed to
 * compute a fract 2D matrix because all of the lower level code uses fracts
 * for 2D rendering.
 *
 ****/
static void
    winview_context(ctx)
/*    --needs--			 */
FAST	CONTEXT	ctx;
{
    /*    --uses--			 */
    FAST	fract	w, h, temp;
    static	MTX_BIN	vdc = {
	fracti(1),	0,	0,	0,
	0,	fracti(1),	0,	0,
	0,	0,	fracti(1),	0,
	0,	0,	0,	fracti(1) };
    
    ctx->ctx_pipe_flags &= ~CTX_VDC_CHANGED;
#ifdef	NO_VIEW_CLIP
    if (ctx->CTX_VDC_TRANSFORM &&
	ctx->CTX_VDC_MAP == CTX_MAP_RASTER)
	Identity_Transform(ctx->CTX_VDC_TRANSFORM);
    
#else	/* NO_VIEW_CLIP */
    switch (ctx->CTX_CLIP_ORG.b.t | ctx->CTX_CLIP_DIM.b.t)
    {
	FAST	COORD_2D *dim;
	
      case PT_BIN2D:
	dim = (COORD_2D *) Get_Raster(ctx->CTX_RASTER, RAS_DIM);
	w = fracti(dim->x/2);
	h = fracti(dim->y/2);
	break;
	
      case PT_FLT3D:
      case PT_FLT2D:
	winview_context_flt(ctx);
	return;
    }
    switch (ctx->CTX_VDC_MAP)		/* automatically scale? */
    {
	/*
	 * CTX_MAP_RASTER
	 * Set CLIP_ORG/CLIP_DIM to raster space, VDC_TRANSFORM to identity
	 */
      case CTX_MAP_RASTER:
	Point_B2D(&(ctx->CTX_CLIP_ORG), w, h);
	Point_B2D(&(ctx->CTX_CLIP_DIM), w, -h);
	if (ctx->CTX_VDC_TRANSFORM)
	    Identity_Transform(ctx->CTX_VDC_TRANSFORM);
	return;
	/*
	 * CTX_MAP_ASPECT
	 * Preserve square aspect ratio by setting VDC_TRANSFORM.
	 */
      case CTX_MAP_ASPECT:
	if (w > h) w = h;
	else h = w;
	
	/*
	 * CTX_MAP_ALL
	 * Make VDC transform which maps clip area onto entire raster
	 *
	 *	(w = Wdx/2, h = Wdy/2)
	 *	VDCscale = Wdim / CLIP_DIM = (Wdx/2, -Wdy/2) / CLIP_DIM
	 *	VDCtrans = Worg - Wdim  / CLIP_DIM * CLIP_ORG
	 *		 = Worg - VDCscale * CLIP_ORG
	 *		 = (Wdx/2, Wdy/2) - VDCscale * CLIP_ORG
	 *
	 * Note: temp var used to preserve fract copy of v[0][0] & v[1][1].
	 *
	 */
      case CTX_MAP_ALL:
	if (!ctx->CTX_VDC_TRANSFORM) break;
	temp = frdiv(w, ctx->CTX_CLIP_DIM.b.x);
	vdc[0][0] = temp;
	vdc[3][0] = w - frmul(ctx->CTX_CLIP_ORG.b.x, temp);
	temp = frdiv(-h, ctx->CTX_CLIP_DIM.b.y);
	vdc[1][1] = temp;
	vdc[3][1] = h - frmul(ctx->CTX_CLIP_ORG.b.y, temp);
	Write_Transform(ctx->CTX_VDC_TRANSFORM, vdc,
			TRANS_SCALE | TRANS_TRANSLATE | TRANS_BIN | TRANS_2D);
	break;
	
      default: return;	/* for VDC_MAP_OFF, vdc should not be changed */
    }
#endif	/* NO_VIEW_CLIP */
}
#endif	/* NO_VDC */

/****
 *
 * Pipeline_Context(ctx, trans)
 * Internal operation that establishes the viewing pipeline
 * transformation for the given context based on CTX_PIPELINE attribute.
 *
 ****/
static void
    pipeline_context(ctx, trans)
/*    --needs--			 */
FAST	CONTEXT	ctx;
FAST	TRANSFORM trans;
{
    /*    --uses--			 */
    extern	void    ((*sh_fb_rtm_fun[])());
    FAST	CTX_pipeline val = Get_Context(ctx, CTX_PIPELINE);
    FAST	int	mode;
    
#ifdef NO_RTM
    mode = CTM_CONSTRUCT;
#else
    mode = (val & CTX_APPLY_RENDER) ? CTM_RENDER : CTM_CONSTRUCT;
#endif
    /*
     * If we are selecting a particular transform and it is part of the
     * pipeline, set its mode appropriately
     */
    if (trans)
    {
	trans->trans_ctx = ctx;
	if (!(trans->trans_select & val))	/* not part of pipeline */
	    return;
	Update_Path(ctx->CTX_PATH, ctx);
	trans->trans_val_func = sh_fb_rtm_fun[val &
					      (CTX_APPLY_MODEL | CTX_APPLY_VIEW |
					       CTX_APPLY_VDC | CTX_APPLY_CLIP)];
	INVALIDATE_PIPELINE(ctx,TRANS);	/* force validation */
	INVALIDATE_PIPELINE(ctx,CLIP);	/* force validation */
#ifdef	NO_RTM
	trans->trans_mode |= CTM_CONSTRUCT;	/* mark for construction */
#else	/* NO_RTM */
	trans->trans_mode &= (CTM_CONSTRUCT | CTM_RENDER);
	trans->trans_mode |= (val & CTX_APPLY_RENDER) ?
	    CTM_RENDER : CTM_CONSTRUCT;
#endif	/* NO_RTM */
	return;
    }
    INVALIDATE_PIPELINE(ctx,TRANS);		/* force validation */
    /*
     * No transform selected - reset entire pipeline
     */
#if	defined(NO_VIEW_CLIP) & defined(NO_MODEL) & defined(NO_VDC)
    /*
     * Simple code for view transform only case (no view clipping, model or vdc)
     */
    if (ctx->CTX_VIEW_TRANSFORM)
	if (val & CTX_APPLY_VIEW)
	{
	    Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, mode);
	    trans = ctx->CTX_VIEW_TRANSFORM;
	}
	else
	{
	    Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, 0);
	    ctx->ctx_ctm = sh_identity_trans_bin;
	    return;
	}
    else
    {
	ctx->ctx_ctm = sh_identity_trans_bin;
	return;
    }
#else	/* view clip, model or vdc enabled */
    /*
     * Deselect existing transforms
     */
    if (ctx->CTX_VIEW_TRANSFORM)
	Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, 0);
#ifndef	NO_VDC
    if (ctx->CTX_VDC_TRANSFORM)
	Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_mode, 0);
#endif
#ifndef	NO_MODEL
    if (ctx->CTX_MODEL_TRANSFORM)
	Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_mode, 0);
#endif
    /*
     * Select which transform will represent the viewing pipeline
     */
    INVALIDATE_PIPELINE(ctx,CLIP);		/* force validation */
    val &= (CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC);
    switch (val)
    {
      case NULL:
	ctx->ctx_ctm = sh_identity_trans_bin;
#ifndef NO_RTM
	ctx->ctx_trans_render = sh_identity_trans_bin;
#endif
#ifndef NO_VIEW_CLIP
	if ((ctx->CTX_PIPELINE & CTX_APPLY_CLIP) &&
	    ctx->CTX_CLIP_PLANES &&
	    (ctx->CTX_PIPELINE & CTX_APPLY_RENDER))
	    goto clip;
	else ctx->ctx_pipe_disp &= ~FB_PIPE_CLIP;
#endif
	return;
	
      case CTX_APPLY_VIEW:
	trans = ctx->CTX_VIEW_TRANSFORM;
	break;
	
#ifndef	NO_MODEL
      case CTX_APPLY_MODEL:
	trans = ctx->CTX_MODEL_TRANSFORM;
	break;
	
      case CTX_APPLY_MODEL | CTX_APPLY_VIEW:
	Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_mode, mode);
	Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, mode);
	trans = ctx->ctx_trans_mv;
	break;
	
#ifndef	NO_VDC
      case CTX_APPLY_MODEL | CTX_APPLY_VDC:
	Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_mode, mode);
	Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_mode, mode);
	trans = ctx->ctx_trans_mv;
	break;
	
      case CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC:
	Set_Transform(ctx->CTX_MODEL_TRANSFORM, trans_mode, mode);
#endif	/* NO_VDC */
#endif	/* NO_MODEL */
	
#ifndef	NO_VDC
      case CTX_APPLY_VIEW | CTX_APPLY_VDC:
	Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, mode);
	Set_Transform(ctx->CTX_VDC_TRANSFORM, trans_mode, mode);
	trans = ctx->ctx_trans_mv;
	break;
	
      case CTX_APPLY_VDC:
	trans = ctx->CTX_VDC_TRANSFORM;
	break;
#endif	/* NO_VDC */
    }
    Set_Transform(trans, trans_mode, mode);
#ifndef NO_VIEW_CLIP
    /*
     * If view clipping is enabled, clip planes set, etc.
     * make sure the pipeline transform is ctx_trans_mv
     */
    if ((ctx->CTX_PIPELINE & CTX_APPLY_CLIP) &&
	ctx->CTX_CLIP_PLANES &&
	(ctx->CTX_PIPELINE & CTX_APPLY_RENDER))
    {
clip:	ctx->ctx_pipe_disp |= FB_PIPE_CLIP;
	trans = ctx->ctx_trans_mv;
	Set_Transform(trans, trans_mode, mode);
    }
    else ctx->ctx_pipe_disp &= ~FB_PIPE_CLIP;
#endif /* NO_VIEW_CLIP */
#endif /* !defined(NO_VIEW_CLIP) & !defined(NO_MODEL) & !defined(NO_VDC) */
    /*
     * Mark the pipeline transform by setting the validation funtion and mode.
     */
    trans->trans_val_func = sh_fb_rtm_fun[ctx->CTX_PIPELINE &
					  (CTX_APPLY_MODEL | CTX_APPLY_VIEW |
					   CTX_APPLY_VDC | CTX_APPLY_CLIP)];
    ctx->ctx_ctm = trans;
    trans->trans_ctx = ctx;
    trans->trans_mode |= CTM_PIPELINE;
#ifndef	NO_RTM
    ctx->ctx_trans_render = (mode == CTM_RENDER) ?
	trans : sh_identity_trans_bin;
#endif	/* NO_RTM */
}

/****
 *
 * FB Function Dispatch Tables
 *
 ****/
CLASS_OPER sh_Ops_Ctx_cg5[] = {
    NULL,					/* destroy */
    NULL,					/* init */
    NULL,					/* get */
    (CLASS_OPER)	set_context_i_cg5,	/* set i */
    (CLASS_OPER)	set_context_f_cg5,	/* set f */
    NULL,					/* print */
    NULL,					/* copy */
    NULL,					/* extend */
    NULL,					/* winview */
    NULL,					/* pipeline */
};
