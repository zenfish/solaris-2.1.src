/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Stext.cc	1.13	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h" 

#include "xgli/Sfont.h"
#include "xgli/SfontUtil.h"
#include "xgli/PlManager.h"



int XglSwpCtx2dDef::li1StrokeText(void       *txt_str,
                                  Xgl_pt_f2d *spot,
                                  Xgl_pt_f3d *dir,
                                  Xgl_boolean do_retained)
{
   
   Xgli_plm	plm;
   Xgl_usgn32	   status;
   
   
   TRACE("XglSwpCtx2dDef::li1StrokeText  enter ");

   plm = xgli_util_pl_mgr_init(XGL_PT_F2D);
   if (!plm) // error reporting?
   {
      TRACE("XglSwpCtx2dDef::li1StrokeText   plm doesn't exist");
      return 0;
   }

   // from the text string, create lines in model coordinates 
   status = xgli_stroketext_to_mpline2d(ctx, txt_str, spot, dir, 
					plm);  // is this a pointer??
   
   if (status) 
   {
      TRACE("drawing 2d stroke text");
      Xgl_pt_list_list *pll;
      
      pll = xgli_util_pl_mgr_pll(plm);
      
      // build primdata to call interface manager multipolyline 
      XglPrimData    pd;

      pd.setApiData(pll->num_pt_lists, NULL, NULL, NULL, pll->pt_lists, NULL); 

      ctx->assignCurStrokeAsText();

      // call multipolyline to draw 
      viewGrpItf->pushCurCoordSys();
      itfMgr->li1MultiPolyline(&pd, FALSE, do_retained);
      viewGrpItf->popCurCoordSys();
   }
   
   xgli_util_pl_mgr_free(plm);
   
   TRACE("XglSwpCtx2dDef::li1StrokeText  leave");

   return(1); // success
}





