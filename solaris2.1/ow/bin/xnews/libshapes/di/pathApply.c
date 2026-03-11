#ident "@(#)pathApply.c	23.5 91/07/07 LIBSHAPES/DI SMI"  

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


#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PAT.h"
#include "sh_PATH.h"
#include "di/path.h"

#define	swap(a, b) { PATH t; t = a; a = b; b = t; }

/****
 *
 * Apply_Path(srcpath, dstpath, ctx, apply)
 * Apply all or part of the context viewing pipeline to the given path.
 *
 * CTX_APPLY_LINE_STYLE apply line pattern (dash the path)
 * CTX_APPLY_LINE_SIZE  apply line size (widen the path)
 * CTX_APPLY_FLATNESS   apply flatness (flatten the path)
 *
 * returns:
 *   NULL - Apply_Path failed
 *   PATH object of the result of the selected transformations
 *
 * dstpath determines where the result of the transformation is put.
 *
 * dstpath != srcpath:
 *	result returned in dstpath
 *	source path left unchanged
 *	sh_path_temp1 used as intermediate storage
 * dstpath == NULL:
 *	dstpath created and result returned in dstpath
 *	source path left unchanged
 * dstpath == srcpath:
 *	source path is replaced by the updated path
 *	(dstpath temporary created and replaces srcpath)
 * dstpath == srcpath and it is the current path of ctx:
 *	context will reference the updated path upon return.
 *	source path left unchanged, may even been deleted
 *	Note: this case assumes the call looks like:
 *		Apply_Path(ctx->CTX_PATH, ctx->CTX_PATH, ctx, ...)
 *	That is, it does NOT allow for the case where a reference
 *	to the current path of the context is saved and used again
 *	later. ctx->CTX_PATH will be changed by Apply_Path.
 *
 * returns:
 *   PATH object representing the result
 *   NULL if operation could not be done
 *
 * notes:
 * In order to do dashing/widening, etc. we need a source and a
 * destination path; that is 2 paths active at once. Depending
 * on what the user has asked for, we may require a temporary path
 * to store intermediate results. We assume sh_path_temp may already
 * be used (it is probably dstpath as passed in by the user) and
 * use sh_path_temp1 as a temporary if necessary.
 *
 ****/
PATH
sh_fb_Apply_Path(srcpath, dstpath, ctx, apply)
FAST	PATH	srcpath;		/* source path */
FAST	PATH	dstpath;		/* destination path */
	CONTEXT	ctx;			/* context */
FAST	Unsgn32	apply;			/* what steps to apply */
{
extern	PATH	sh_path_temp1;		/* temporary path */
	PATH	origpath = srcpath;	/* original source path */
	PATH	ctxpath = NULL;		/* saved context path */
	Sgn8	restore_ctx = 1;	/* restore context path? */
	Sgn8	replace_src;		/* replace source path? */
	Sgn8	flatten = 0;		/* flatten input path? */
	Sgn8	dash = 0;			/* dash input path? */
	Sgn8	widen = 0;		/* widen input path? */
	Sgn8	transform = 0;		/* apply RTM to source path? */
	CTX_pipeline pipe;		/* context pipeline state */
	TRANSFORM trans = NULL;		/* transform for size/pattern */
	Sgn8	nops;			/* number of operations */

	if (!ctx) return (NULL);
	if (apply & CTX_APPLY_LINE_STYLE) dash = 1;

	if (ctx->CTX_LINE_STYLE == CTX_LINE_SOLID) dash = 0;
	else
	  {
	    if ((ctx->CTX_LINE_PATTERN == NULL) ||
	       (ctx->CTX_LINE_PATTERN->PAT_DATA[0] == fracti(-1)))
	           dash = 0;				/* not dashed */
/*
 * Disable path dashing if pattern is not in user space ONLY if
 * fill style is solid and line size is thin.
 */
	    if ((ctx->CTX_FILL_STYLE == CTX_FILL_SOLID) &&
	       (!(apply & CTX_APPLY_LINE_SIZE)) &&
	       (ctx->CTX_LINE_PATTERN->PAT_SPACE != PAT_SPACE_USER))
	           dash = 0;
	  }
	if ((apply & CTX_APPLY_LINE_SIZE) && ctx->CTX_LINE_SIZE)
	   widen = 1;				/* thick */
	if (apply & CTX_APPLY_FLATNESS)
	    flatten = 1;
	Assign_Obj(&ctxpath, Get_Context(ctx, CTX_PATH));
	nops = flatten + dash + widen + transform;
/*
 * If we are in immediate mode, the line size & pattern is in raster
 * coordinates. The input path has to be transformed by the RTM to get line
 * endpoints in raster coordinates. By the time we get here,
 * the context pointers have been set to "empty", so we disassociate
 * the path with the context, forcing Transform_Path to believe
 * the path data pointers instead of looking in the (empty) context.
 */
	if ((replace_src = (dstpath == srcpath)) && /* replace source path? */
	    (ctxpath == srcpath))		/* source is context path? */
	  {
	   if (nops <= 1)			/* only one operation? */
	     {
	      restore_ctx = 0;			/* don't restore context */
	      replace_src = 0;			/* don't replace source */
	     }
	   dstpath = NULL;			/* create temporary */
	  }
	   trans = ctx->ctx_ctm;		/* apply construct transform */
/*
 * 1. If destination not supplied or source is being replaced,
 *    create a destination path of the same type as the source path.
 * 2. If source path is not being replaced and we will need a temporary
 *    path for internal use (if we are doing more than one step),
 *    create temporary path. Otherwise use source path.
 * 3. Individual pipeline steps:
 *    transform		Transform path (done in-place)
 *    flatten		Flatten Path
 *    dash		Dash path
 *    widen		Widen path
 * 4. replace_src	Put result back into source path
 * 5. restore_ctx	Restore original context path
 */
	if (!replace_src && (nops > 1))		/* need copy for internal use */
	  {
	   srcpath = Copy_Path(srcpath, sh_path_temp1); /* OOM OK - Assume data
							   present */
	   srcpath->path_ctx = NULL;		/* make sure its clear */
	  }
	Use_Obj(srcpath);			/* hold onto source */
	if (transform) Transform_Path(srcpath, ctx); /* OOM OK - Assume data
							present */
	if (!dstpath || replace_src) {
	   dstpath = Temp_Path(PATH_GENERIC, NULL);
	   dstpath->path_flags |= srcpath->path_flags & PATH_PROTECTED;
	}
	Use_Obj(dstpath);			/* hold onto dest */
immediate_path:
	if (pipe = Get_Context(ctx, CTX_PIPELINE))
	   Set_Context(ctx, CTX_PIPELINE, NULL);
	if (flatten)
	  {
	   Clear_Path(dstpath, PATH_RESET);	/* sh_flatten_path doesn't
						   clear dst */ /* OOM OK -
						   Assume data present */
	   Set_Context(ctx, CTX_PATH, dstpath);	/* destination for flattening */
	   sh_flatten_path(ctx, trans, srcpath);
	   End_Context(ctx);			/* ending opcode */
	   swap(srcpath, dstpath);		/* switch dest & source */
	  }
	if (dash)				/* dash the path? */
	  {
	   Set_Context(ctx, CTX_PATH, dstpath);	/* destination for dashing */
	   sh_dash_path(ctx, trans, srcpath);
	   End_Context(ctx);			/* ending opcode */
	   swap(srcpath, dstpath);		/* switch dest & source */
	  }
	if (widen)				/* widen the path? */
	  {
	   Set_Context(ctx, CTX_PATH, dstpath);	/* destination for widening */
	   sh_widen_path(ctx, trans, srcpath);	/* widen the path */
	   End_Context(ctx);			/* ending opcode */
	   swap(srcpath, dstpath);		/* switch dest & source */
	  }
/*
 * Note: at this point srcpath and dstpath have been swapped.
 * srcpath references the result of dashing/widening.
 * Make sure we have path_cur/path_mark set so that all points look
 * transformed (since they are generated in raster coordinates).
 */
	srcpath->path_mark = srcpath->path_cur =
		Get_Context(ctx, ctx_path_size);
	if (restore_ctx) Set_Context(ctx, CTX_PATH, ctxpath);
	Destroy_Obj(ctxpath);			/* let go of context path */
	Destroy_Obj(dstpath);			/* let go of previous source */
	Set_Context(ctx, CTX_PIPELINE, pipe);	/* restore context pipeline */
	if (replace_src)			/* replace source path? */
	  {
	   Copy_Path(origpath, srcpath);	/* OOM OK - Assume data pres */
	   Destroy_Obj(srcpath);		/* let go of result */
	   return (origpath);
	  }
	Destroy_Obj(srcpath);			/* let go of destination */
	return (srcpath);			/* return result */
}
