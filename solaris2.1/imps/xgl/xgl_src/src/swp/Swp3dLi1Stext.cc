
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp3dLi1Stext.cc 1.17 92/10/23 SMI"

#include "xgli/Context3d.h"
#include "xgli/Sfont.h"
#include "xgli/SfontUtil.h"
#include "SwpCtx3dDef.h" 

// really draw some stroke text 
int XglSwpCtx3dDef::li1StrokeText(void       * txt_str,
                                  Xgl_pt_f3d * spot,
                                  Xgl_pt_f3d * dir,
				  Xgl_boolean  do_retained)
{
   Xgli_plm	plm;
   Xgl_usgn32      status;
 
   TRACE("XglSwpCtx3dDef::li1StrokeText");

   plm = xgli_util_pl_mgr_init(XGL_PT_F3D);
   if (!plm) {
      TRACE("XglSwpCtx3dDef::li1StrokeText   plm doesn't exist");
      // TODO  error reporting
      return 0;
   }

   // from the text string, create lines in model coordinates 
   // (old) xgli_do_3d_stroke_text(ctx, txt_str, spot, dir, plm, TRUE);
   status = xgli_stroketext_to_mpline3d(ctx, txt_str, spot, dir, 
					plm); 
   
   if (status) {
      TRACE("drawing 3d stroke text");

      Xgl_pt_list_list *pll;
      pll = xgli_util_pl_mgr_pll(plm);
      
      // build primdata to call interface manager Li1MultiPolyline 
      XglPrimData    pd;

      pd.setApiData(pll->num_pt_lists, NULL, NULL, NULL, pll->pt_lists, NULL); 

      ctx->assignCurStrokeAsText();

      viewGrpItf->pushCurCoordSys();
      itfMgr->li1MultiPolyline(&pd, do_retained);
      viewGrpItf->popCurCoordSys();

      // delete api_data->facet_data.facet_list; ??? should be NULL?

   }

   xgli_util_pl_mgr_free(plm);
   
   TRACE("XglSwpCtx3dDef::li1StrokeText (leaving)");
   return(1);
}





