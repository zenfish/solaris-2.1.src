#ident "@(#)rtm.c	23.7 91/07/07 LIBSHAPES/DI SMI"  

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
 *	@@@@   @@@@@@@   @   @
 *	@   @     @      @@ @@
 *	@@@@      @      @ @ @
 *	@  @      @      @   @
 *	@   @     @      @   @
 *
 *	RTM - Validate Transform routine
 *
 ****/
#include <math.h>
#include <varargs.h>
#include "di/shapes.h"
#include "sh_fract.h"
#include "sh_point.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "di/trans.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/clip.h"
#include "di/fb_render.h"




/****
 *
 * Validate_Transform(ctm)
 * Validate the path construction transform for NULL
 *
 ****/
void	sh_val_nop(ctm)
/*    --needs--			 */
FAST	TRANSFORM ctm;
{	
FAST	CONTEXT ctx = ctm->trans_ctx;

	if (ctx)
	  {
	    ctx->ctx_pipe_flags = 0;
	    if ((ctx->CTX_RASTER) && (Get_Obj(ctm, OBJ_CLASS_TYPE) !=
	        Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE)))
	       {
	          Set_Obj(ctm, OBJ_CLASS_TYPE,
	    	      Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	          Validate_Transform(ctm);
	       }
	  }
}

/****
 *
 * Validate_Transform(ctm)
 * Validate the path construction transform for
 * CTX_APPLY_MODEL or CTX_APPLY_VIEW
 *
 ****/
static void
val_v(ctm)
/*    --needs--			 */
FAST	TRANSFORM ctm;
{
FAST	CONTEXT ctx = ctm->trans_ctx;

	if ((ctx->CTX_RASTER) && (Get_Obj(ctm, OBJ_CLASS_TYPE) !=
	    Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE)))
	   {
	      Set_Obj(ctm, OBJ_CLASS_TYPE,
		  Get_Obj(ctx->CTX_RASTER, OBJ_CLASS_TYPE));
	      Validate_Transform(ctm);
	      return;
	   }
	ctx->ctx_pipe_flags = 0;
}

#define	val_v_vdc	val_v
#define	val_vdc		sh_val_nop


#define	val_mv		val_v
#define	val_m_vdc	val_v
#define	val_mv_vdc	val_v_vdc



/****
 *
 * Validate_Transform Dispatch Selector Table
 * The CTX_PIPELINE attribute selects validation functions.
 *
 ****/
void	((*sh_fb_rtm_fun[])()) = {

/* 
 * Clipping disabled
 */
	sh_val_nop,	/* null */
	val_v,		/* model */
	val_v,		/* view */
	val_mv,		/* model, view */
	val_vdc,	/* VDC */
	val_m_vdc,	/* model, VDC */
	val_v_vdc,	/* view, VDC */
	val_mv_vdc,	/* model, view, VDC */


};

