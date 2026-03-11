#ident "@(#)context.c	23.28 92/02/06 LIBSHAPES_DI SMI"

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
#include "sh_SHAPE.h"
#include "sh_draw.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_HALFTN.h"
#include "sh_CMAP.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/path.h"
#include "di/fb_render.h"
#include "di/trans.h"

int     sh_FB_ROP_TRANS [] = {
        FB_ROP_GENERIC, FB_ROP_GENERIC,	FB_ROP_ERASE,   FB_ROP_GENERIC,
        FB_ROP_GENERIC, FB_ROP_GENERIC, FB_ROP_XOR,     FB_ROP_GENERIC,
        FB_ROP_GENERIC, FB_ROP_GENERIC, FB_ROP_GENERIC, FB_ROP_GENERIC,
        FB_ROP_DRAW,    FB_ROP_GENERIC, FB_ROP_PAINT,   FB_ROP_GENERIC
};

extern	TRANSFORM sh_identity_trans;
extern RASTER     comphalftone();
static	POINT	p;
static  POINT	ctx_pen, ctx_path_pen, ctx_path_raster_pen;

/****
 *
 * RENDER_IMM(ctx)
 * Render the immediate mode path, if any.
 *
 ****/
#define	RENDER_IMM(ctx)


/****
 *
 * Create_Context(type, root)
 * Creates, initializes and references a CONTEXT object.
 *
 * Temp_Context(type, root)
 * Creates and initializes a CONTEXT object.
 *
 * returns:
 *   CONTEXT object ID or NULL on error.
 *
 * notes:
 * The implementation of a CONTEXT object depends on the RASTER
 * it is associated with. After creating the context, we change
 * the OBJ_CLASS_TYPE field of the CONTEXT to be the same as it's
 * root raster. If that raster does not use the generic CONTEXT
 * implementation (the one in this module), a non-generic CONTEXT
 * initialization routine will be invoked by Init_Obj.
 * Otherwise, Init_Obj invokes the init_context routine in this module.
 *
 * Because OBJ_CLASS_TYPE must be set, Create_Context/Temp_Context
 * cannot be macro calls to the generic object creation routines
 * Create_Obj/Temp_Obj.
 *
 ****/
CONTEXT
sh_Create_Context(type, root)
	int	type;
	RASTER	root;
{
FAST    CONTEXT ctx;

        if (!(ctx = (CONTEXT) New_Obj(CLASS_CTX, 0)))
	   return (NULL);	/* OOM OK */
	Set_Obj(ctx, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	if (ctx = (CONTEXT) Init_Obj(ctx, type, root))
	   Use_Obj(ctx);
	return (ctx);	/* OOM OK - Returns NULL from Init... */
}

CONTEXT
sh_Temp_Context(type, root)
	int	type;
	RASTER	root;
{
FAST    CONTEXT ctx;

        if (!(ctx = (CONTEXT) New_Obj(CLASS_CTX, 0)))
	   return (NULL);	/* OOM OK */
	Set_Obj(ctx, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	return ((CONTEXT) Init_Obj(ctx, type, root)); /* OOM OK - Returns NULL
							 from Init... */
}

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
	   Color_Index(&(fb->CTX_COLOR), 1);
	   Color_Index(&(fb->CTX_BACK_COLOR), 0);
/*
 * give initial values to attributes
 */
	fb->CTX_AREA_STYLE = CTX_FILL_NONZERO;
	fb->CTX_ROP = CTX_ROP_DRAW;		/* current raster op */
	fb->CTX_PLANE_ENABLE = ~0;		/* raster plane enable mask */
	fb->CTX_LINE_CAP = CTX_CAP_BUTT;	/* butt cap */
	fb->CTX_LINE_JOIN = CTX_JOIN_MITER;	/* miter join */
	fb->CTX_MITER_LIMIT = fracti(10);	/* miter limit = 10 */
	fb->CTX_LINE_STYLE = CTX_LINE_SOLID;	/* solid line */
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

/*
	if (!(o = (OBJID) Temp_Path(PATH_IMMEDIATE, raster)))
*/
	if (!(o = (OBJID) Temp_Path(PATH_GENERIC, raster)))
	  {
bad:	   Destroy_Context(fb);
	   return (NULL);
	  }
	Attach_Path(o, fb);
       }
/*
 * Initialize construct and rendering transforms
 */
	fb->ctx_ctm = sh_identity_trans;
	return (fb);
}

/****
 *
 * destroy_context(ctxobj)
 * Free CONTEXT and all objects associated with it
 *
 ****/
void
sh_fb_Destroy_Context(ctx)
/*    --needs--			 */
FAST	CONTEXT ctx;
{
	Destroy_Obj(ctx->CTX_RASTER);
	Destroy_Obj(ctx->CTX_LINE_PATTERN);
	Destroy_Obj(ctx->CTX_FILL_RASTER);
	Destroy_Obj(ctx->CTX_PATH);
	Destroy_Obj(ctx->CTX_VIEW_TRANSFORM);
	Destroy_Shape_Data(&(ctx->CTX_CLIP_AREA));
}

/****
 *
 * Copy_Context(src, dst)
 * Creates and copies a context as efficiently as possible.
 *
 ****/
#ifndef	ADD_OOM_CHECKS
#define CLONE_TRANSFORM(dst,src,ctx)	do {	\
	FAST TRANSFORM t1;			\
	t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	Use_Obj(t1);				\
	t1->trans_ctx = ctx;			\
	dst = t1;				\
} while(0)
#else
#define CLONE_TRANSFORM(dst,src,ctx)	do {	\
	FAST TRANSFORM t1;			\
	t1 = (TRANSFORM) Copy_Obj(src, 0);	\
	if (!t1) return(NULL); /* OOM */        \
	Use_Obj(t1);				\
	t1->trans_ctx = ctx;			\
	dst = t1;				\
} while(0)
#endif	ADD_OOM_CHECKS
	
static CONTEXT
copy_context(srcctx, dstctx)
	CONTEXT srcctx;
FAST	CONTEXT	dstctx;
{
FAST	PATH	dstpath, srcpath;

	if (srcctx == dstctx) return (dstctx);
	if (dstctx)
	  {
	   assert(Get_Obj(dstctx, OBJ_BASE) == CLASS_CTX);
	   sh_fb_Destroy_Context(dstctx);
	   xnewscopy(dstctx, srcctx, Get_Obj(srcctx, OBJ_SIZE));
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

	if (ShapeHasData( &(dstctx->CTX_CLIP_AREA)))
	   Use_Obj(dstctx->CTX_CLIP_AREA.shape_obj);
/*
 * copy over the path
 */
	if (srcpath = srcctx->CTX_PATH)
#ifndef	ADD_OOM_CHECKS
	   Clone_Path(srcpath, dstctx);
#else
	   { if (!Clone_Path(srcpath, dstctx)) return(NULL); }
#endif	ADD_OOM_CHECKS
	else dstctx->CTX_PATH = NULL;
/*
 * For transforms, we need to clone
 */
	if (dstctx->CTX_VIEW_TRANSFORM)
	   CLONE_TRANSFORM(dstctx->CTX_VIEW_TRANSFORM,
			   srcctx->CTX_VIEW_TRANSFORM, dstctx);

/*
 * How do we set transforms?
 */
	switch (srcctx->CTX_PIPELINE &
	   (CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC))
       {
	default:
	case CTX_APPLY_MODEL | CTX_APPLY_VIEW:
	case CTX_APPLY_VIEW | CTX_APPLY_VDC:
	case CTX_APPLY_MODEL | CTX_APPLY_VIEW | CTX_APPLY_VDC:

	case CTX_APPLY_VIEW:
	dstctx->ctx_ctm = dstctx->CTX_VIEW_TRANSFORM;
	break;


       }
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
static	int
#endif	ADD_OOM_CHECKS
sh_fb_ctm_init(ctx, what)
/*    --needs--			 */
FAST	CONTEXT	ctx;
FAST	Unsgn8	what;
{
FAST	TRANSFORM ctm;

#ifndef	ADD_OOM_CHECKS
	if (what == 0) return;
#else
	if (what == 0) return(1);
#endif	ADD_OOM_CHECKS
/*
 * Create VIEW transform if necessary
 */
	if (what & CTX_APPLY_VIEW)
	  {
	   if (!ctx->CTX_VIEW_TRANSFORM)
	     {
	      if (!(ctm = Create_Transform(TRANS_FLT | TRANS_2D,
					   ctx->CTX_RASTER)))
#ifndef	ADD_OOM_CHECKS
		 return;
#else
		 return(0);
#endif	ADD_OOM_CHECKS
	      ctx->CTX_VIEW_TRANSFORM = ctm;
	      Set_Transform(ctm, trans_ctx, ctx);
	      Set_Transform(ctm, trans_select, CTX_APPLY_VIEW);
	     }
#ifndef	ADD_OOM_CHECKS
	   if (what == CTX_APPLY_VIEW) return;
#else
	   if (what == CTX_APPLY_VIEW) return(1);
#endif	ADD_OOM_CHECKS
	  }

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
	case CTX_RASTER_PEN: return ((int) &(ctx->CTX_RASTER_PEN));

	case CTX_PEN:
       {
	Point_2D(&ctx_pen,
		ctx->CTX_RASTER_PEN.x, ctx->CTX_RASTER_PEN.y);
	return ((int) &ctx_pen);
       }

	case CTX_PATH_PEN:
	if (!ctx->CTX_PATH) goto bad;
	else switch (Pen_Path(ctx->CTX_PATH, &ctx_path_pen))
	  {
	   case 1:			/* path pen transformed */
	   if (ctx->ctx_ctm->trans_mode & CTM_CONSTRUCT) {
	      VALIDATE_PIPELINE(ctx);
	      if ( !InversePoint_Transform(ctx->ctx_ctm, &ctx_path_pen) )
                  return(0);
	   }

	   case 0:			/* path pen untransformed */
           /*
            * The following check for CTM invertibility ensures that our
            * currentpoint and arcto operators execute undefinedresult as
            * do their counterparts on the LaserWriter and DPSH.
            */
           if ( !( ctx->ctx_ctm->trans_data[0][0] *
                   ctx->ctx_ctm->trans_data[1][1] -
                   ctx->ctx_ctm->trans_data[0][1] *
                   ctx->ctx_ctm->trans_data[1][0] ) )
               return(0);

	   break;

	   default:
bad:	   Error_Context(ctx, SH_CTX_PATH_PEN,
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
 * Common Set_Context attributes 
 * 
 * This procedure intended only for integer values of 'val'
 *
 ****/
static int
set_context_i(ctx, attr, val)
/*    --needs--			 */
FAST	CONTEXT ctx;
	CTX_attr attr;
	int	val;
{
#ifdef	SH_MONITOR
	sh_Monitor_Set_Context_I(ctx);
#endif	/* SH_MONITOR */

	RENDER_IMM(ctx);
	if (ctx == sh_imm_ctx)
	  sh_imm_status = 0;		/* reset immediate mode status */
	switch (attr)
       {
/*
 * CTX_COLOR	current color
 * CTX_BACK_COLOR background color
 */
	case CTX_COLOR:
	ctx->CTX_COLOR = *((COLOR *) val);
	break;

	case CTX_BACK_COLOR:
	ctx->CTX_BACK_COLOR = *((COLOR *) val);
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
	        /* 
		** Note: some Shapes ports may use ctx_draw_disp to select low-level 
		** rendering routines which do not apply a plane mask.  Doing this 
		** assumes that the SCR_MAX_PLANE_MASK is a limit enforced by hardware.
		** In other words, it assumes that drawing outside the max
		** plane mask area can do no damage.  
		**
		** However, for some devices in which two "soft" plane groups coexist
		** within the same memory buffer (but with different max masks), the 
		** lack of hardware enforcement of the masks could be a problem.  
		** The result of this is that Shapes port developers should take 
		** care to not use planemask-less routines for such plane groups.
		*/
		ctx->ctx_draw_disp |= FB_DRAW_PLANES;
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
	ctx->CTX_FILL_STYLE = (CTX_fill_style)
		(ctx->CTX_FILL_STYLE & ~CTX_FILL_STIPPLED) |
		(val & CTX_FILL_STIPPLED);
	ctx->ctx_draw_disp &= ~FB_DRAW_AREA_STYLE;
	ctx->ctx_draw_disp |= (val & 3) << FB_STYLE_SHIFT;
        break;

/*
 * CTX_FILL_RASTER Polygon/area texturing/stippling raster
 */
	case	CTX_FILL_RASTER:
	Assign_Obj(&(ctx->CTX_FILL_RASTER), (OBJID) val);
        break;

/*
 * CTX_FILL_ORG Polygon/area texturing/stippling raster reference origin
 */
	case CTX_FILL_ORG:
#ifndef NEWSHAPE
	Copy_Point_Fract(&ctx->CTX_FILL_ORG, val);
#else
	ctx->CTX_FILL_ORG.x = ((POINT_BI2D *) val)->x;
	ctx->CTX_FILL_ORG.y = ((POINT_BI2D *) val)->y;
#endif /* NEWSHAPE */
        break;

/*
 * CTX_SHADE fill mode
 * If non-zero, move/draw sequences are rendered as polygons rather than
 * vectors. If this attribute is changed in immediate mode, it forces
 * the immediate mode path to be rendered. The AREA pipeline is selected
 * for later dispatch to rendering routines. 
 */
	case CTX_SHADE:
	ctx->ctx_pipe_type &= ~FB_PIPE_MASK;
	switch (ctx->CTX_SHADE = (CTX_shade) val)
	  {
	   case CTX_SHADE_OFF:
vec:	   if ((ctx->CTX_LINE_STYLE != CTX_LINE_SOLID) ||
	       (ctx->CTX_LINE_SIZE != 0))
	      ctx->ctx_pipe_type |= FB_PIPE_OUTL;
	   break;

	   case CTX_SHADE_SOLID:
	   default:
	   ctx->ctx_pipe_type |= FB_PIPE_AREA;
	  }
	break;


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
	((TRANSFORM) val)->trans_screen = ctx->CTX_RASTER->ras_screen;
	Pipeline_Context(ctx, val);
	if (ctx->CTX_VIEW_TRANSFORM)
	  {
	   Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_mode, 0);
	   Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_select, 0);
	   Set_Transform(ctx->CTX_VIEW_TRANSFORM, trans_ctx, NULL);
	   if (ctx->ctx_ctm == ctx->CTX_VIEW_TRANSFORM)
	     {
	      ctx->ctx_ctm = (TRANSFORM) val;
	      ((TRANSFORM) val)->trans_mode |= CTM_PIPELINE;
	     }
	  }
	Assign_Obj(&(ctx->CTX_VIEW_TRANSFORM), val);
	break;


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


/*
 * CTX_CLIP_AREA
 */

	case	CTX_CLIP_AREA:
	if (val)
	  {
	   if (Get_Obj(val, OBJ_BASE) != CLASS_SHAPE)
	     {
	      Error_Context(ctx, SH_CTX_AREA, 
		"Set_Context: CTX_CLIP_AREA not a SHAPE object.");
	      break;
	     }
	   Copy_Shape(val, &(ctx->CTX_CLIP_AREA), 0, 0); /* OOM - Dst valid */
	   ctx->ctx_clip_area_set = CTX_CLIP_AREA_SET;
	  }else
	   ctx->ctx_clip_area_set = 0;
	ctx->ctx_clip_key = GET_KEY();
	break;


/*
 * CTX_AREA_STYLE polygon closure style
 *   CTX_CLOSE_SET	close automatically on attribute set
 *   CTX_CLOSE_OFF	require explicit close
 *   CTX_FILL_EVEN	even/odd winding fill
 *   CTX_FILL_NONZERO	non-zero winding fill
 */
	case CTX_AREA_STYLE:
	ctx->CTX_AREA_STYLE = (CTX_area_style) val;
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
	ctx_pen = *((POINT *) val);
#ifndef NEWSHAPE
	Copy_Point_Fract(&ctx->CTX_RASTER_PEN, &ctx_pen);
#else
	ctx->CTX_RASTER_PEN.x = ctx_pen.f.x;
	ctx->CTX_RASTER_PEN.y = ctx_pen.f.y;
#endif /* NEWSHAPE */
	
	break;
       }

/*
 * CTX_RASTER_PEN raster pen position (always POINT_B2D)
 */
	case CTX_RASTER_PEN:
#ifndef NEWSHAPE
	Copy_Point_Fract(&ctx->CTX_RASTER_PEN, val);
#else
	ctx->CTX_RASTER_PEN.x = ((POINT_F2D *) val)->x;
	ctx->CTX_RASTER_PEN.y = ((POINT_F2D *) val)->y;
#endif /* NEWSHAPE */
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
	   FAST POINT_2D *pptr = (POINT_2D *) (ctx->ctx_buf_ptr - 1);

#ifdef NEWSHAPE
#undef PT_MOVE_B2D
#define PT_MOVE_B2D PT_MOVE_F2D
#undef PT_MOVEREL_B2D
#define PT_MOVEREL_B2D PT_MOVEREL_F2D
#endif
	   if ((pptr->t == PT_MOVE_B2D) &&
	       (Get_Path(path, path_penofs) < Get_Path(path, path_cur)))
	     {
	      if (((POINT_2D *) val)->t == PT_MOVE_B2D)
		{
		 pptr->x = ((POINT_2D *) val)->x;
		 pptr->y = ((POINT_2D *) val)->y;
	        }
	      else if (((POINT_2D *) val)->t == PT_MOVEREL_B2D)
		{
		 pptr->x += ((POINT_2D *) val)->x;
		 pptr->y += ((POINT_2D *) val)->y;
	        }
	      break;
	    }
	  }
	Draw(ctx, val);
	++(path->path_mark);
	break;
       }

	case	CTX_TYPE:
	switch (val)
       {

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
 * Common Set_Context attributes 
 *
 * This procedure intended only for FLOAT values of 'val'
 *
 ****/
static void
set_context_f(ctx, attr, val)
/*    --needs--			 */
FAST	CONTEXT ctx;
	CTX_attr attr;
	float	val;
{
#ifdef	SH_MONITOR
	sh_Monitor_Set_Context_F(ctx);
#endif	/* SH_MONITOR */

	RENDER_IMM(ctx);
	if (ctx == sh_imm_ctx)
	  sh_imm_status = 0;		/* reset immediate mode status */
	switch (attr)
       {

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
        if (!Extend_Path(ctx->CTX_PATH, path_resize))
	  return(NULL);
	return(1);
#endif	ADD_OOM_CHECKS
}


static void winview_context() {}

/****
 *
 * Attach_Raster(ras, ctx)
 * Attach raster to framebuffer context
 *
 ****/
RASTER
sh_fb_Attach_Raster(newras, ctx)
/*    --needs--			 */
FAST	RASTER	newras;
FAST	CONTEXT	ctx;
{
FAST	RASTER	oldras;
	CLASS	class;

	oldras = ctx->CTX_RASTER;
	if (oldras == newras) return;		/* no change? */
	if (!newras)				/* removing raster? */
	  {
	   Error_Context(ctx, SH_CTX_RAS,
		"Set_Context: CTX_RASTER must be non-null.");
	   return (NULL);
	  }
	Assign_Obj(&(ctx->CTX_RASTER), newras);
	if (!oldras)
	  {
	   ctx->ctx_draw_disp = 0;
	   if ((ctx->CTX_PLANE_ENABLE & 
	        Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK)) !=
	        Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK))
		    ctx->ctx_draw_disp |= FB_DRAW_PLANES;
	   return (newras);
	  }
	else
	  {
	    ctx->ctx_draw_disp &= ~FB_DRAW_PLANES; 
	    if ((ctx->CTX_PLANE_ENABLE & 
	        Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK)) !=
	        Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_MAX_PLANE_MASK))
		    ctx->ctx_draw_disp |= FB_DRAW_PLANES;
	  }
/*
 * If the old raster has a different device type than the new one,
 * switch the pipeline transform implementations to use that device.
 */
	if (Get_Obj(newras, OBJ_CLASS_TYPE) != Get_Obj(ctx, OBJ_CLASS_TYPE))
	  {
	   Set_Obj(ctx, OBJ_CLASS_TYPE, Get_Obj(newras, OBJ_CLASS_TYPE));
	   Set_Obj(ctx->ctx_ctm, OBJ_CLASS_TYPE,
		      Get_Obj(newras, OBJ_CLASS_TYPE));
	   ctx->ctx_ctm->trans_screen = newras->ras_screen;
	   Pipeline_Context(ctx, NULL);
	  }
	return (newras);
}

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
FAST	CTX_pipeline val = Get_Context(ctx, CTX_PIPELINE);
FAST	int	mode;
FAST	RND_FUNC *funtab;

	if (Get_Obj(ctx, OBJ_CLASS_TYPE) !=
	    Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE))
	   {
	      Set_Obj(ctx, OBJ_CLASS_TYPE,
	    	  Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	      Pipeline_Context(ctx, trans);
	      return;
	   }
	mode = CTM_CONSTRUCT;
	funtab = Get_Screen(ctx->CTX_RASTER->ras_screen, SCR_TRANS_FUN);
/*
 * If we are selecting a particular transform and it is part of the
 * pipeline, set its mode appropriately
 */
	if (trans)
	  {
	   trans->trans_ctx = ctx;
	   if (Get_Obj(trans, OBJ_CLASS_TYPE) != Get_Obj(ctx, OBJ_CLASS_TYPE))
	      Set_Obj(trans, OBJ_CLASS_TYPE, Get_Obj(ctx, OBJ_CLASS_TYPE));
	   if (!(trans->trans_select & val))	/* not part of pipeline */
	      return;
	   Update_Path(ctx->CTX_PATH, ctx);
	   trans->trans_val_func = funtab[val &
		(CTX_APPLY_MODEL | CTX_APPLY_VIEW |
		 CTX_APPLY_VDC | CTX_APPLY_CLIP)];
	   INVALIDATE_PIPELINE(ctx,TRANS);	/* force validation */
	   INVALIDATE_PIPELINE(ctx,CLIP);	/* force validation */
	   trans->trans_mode |= CTM_CONSTRUCT;	/* mark for construction */
	   return;
	  }
	INVALIDATE_PIPELINE(ctx,TRANS);		/* force validation */
/*
 * No transform selected - reset entire pipeline
 */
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
	      ctx->ctx_ctm = sh_identity_trans;
	      return;
	     }
	else
	  {
	   ctx->ctx_ctm = sh_identity_trans;
	   return;
	  }
/*
 * Mark the pipeline transform by setting the validation funtion and mode.
 */
	trans->trans_val_func =
		funtab[ctx->CTX_PIPELINE &
		(CTX_APPLY_MODEL | CTX_APPLY_VIEW |
		 CTX_APPLY_VDC | CTX_APPLY_CLIP)];
	ctx->ctx_ctm = trans;
	trans->trans_ctx = ctx;
	trans->trans_mode |= CTM_PIPELINE;
}

/****
 *
 * Install_Context(ctx)
 * Internal operation that establishes how immediate mode macros will
 * render using any immediate mode context.  The default method is to
 * use paths on all dumb frame buffers.
 *
 ****/
static void
install_context(ctx)
/*    --needs--			 */
FAST	CONTEXT	ctx;
{
FAST	RASTER  ras = ctx->CTX_RASTER;
  	if (Get_Obj(ctx, OBJ_CLASS_TYPE) != Get_Obj(ras, OBJ_CLASS_TYPE))
	  {
	    Set_Obj(ctx, OBJ_CLASS_TYPE, Get_Obj(ras, OBJ_CLASS_TYPE));
	    Install_Context(ctx);
	    return;
	  }
	sh_imm_status = USE_PATH; /* force paths to be used on all dumb FBs */
	sh_imm_ctx = ctx;
	sh_imm_ras = ctx->CTX_RASTER;
	if (!sh_imm_mem)	/* if fake TEC has not yet been allocated */
	  {			/* allocate 2 pages of memory */
	    sh_imm_mem = (Sgn32 *) New_Obj(CLASS_RAS_DATA, 8192);
	  }
	sh_imm_tec = sh_imm_mem;
	sh_imm_tec[4] = 0; /* fbc_STATUS = idle */
	sh_imm_tec[5] = 0x82000000; /* fbc_DRAWSTATUS = unimp instr exception*/
}


static int
set_context_halftone_pattern(ctx, greylevel)
    CONTEXT ctx;
{
    RASTER ht_pattern;
    ht_pattern = comphalftone(ctx, greylevel);
    if (ht_pattern != NULL) {
	Set_Context(ctx, CTX_FILL_RASTER, ht_pattern);
	Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);	
        return (1);
    } else return(0);
}

/****
 *
 * FB Function Dispatch Tables
 *
 ****/
	CLASS_OPER sh_Ops_Ctx[] = {
   (CLASS_OPER)	sh_fb_Destroy_Context,
   (CLASS_OPER)	init_context,
   (CLASS_OPER)	get_context,
   (CLASS_OPER)	set_context_i,
   (CLASS_OPER)	set_context_f,
   (CLASS_OPER)	print_context,
   (CLASS_OPER)	copy_context,
   (CLASS_OPER) extend_context,
   (CLASS_OPER)	winview_context,
   (CLASS_OPER)	pipeline_context,
   (CLASS_OPER)	install_context,
   (CLASS_OPER)	set_context_halftone_pattern,
};

