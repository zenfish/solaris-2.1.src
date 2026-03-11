/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Atext.cc	1.14	92/10/28 SMI"

#include "xgl/xgl.h"  //needed for XGL_ATEXT_STYLE_LINE
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "SwpCtx2dDef.h" 

#include "xgli/Transform.h"
#include "xgli/Sfont.h"    // need these?
#include "xgli/SfontUtil.h"
#include <strings.h>


int XglSwpCtx2dDef::li1AnnotationText(void*       str,
                                      Xgl_pt_f2d* ref_pos,
                                      Xgl_pt_f2d* ann_pos,
                                      Xgl_boolean do_retained)
{


   Xgli_plm     plm;
//   Xgl_usgn32 numclipplanes;
   XglTransform *xf;
   Xgli_pt inpt, intpt, outpt; //input point, intermediate point, output point 
   Xgl_pt_f2d inf3d, intf3d, outf2d;
   Xgl_bounds_d2d VCbounds;   // boundaries in vdc
   Xgl_clip_planes VCplanes;  // bitmask
   Xgl_Att_stext   attrs;
   Xgl_pt_f2d   UpVec;
   Xgl_stextobj    tobj;
   Xgl_sgn32       count;
   Xgl_pt_f2d      cpt;
   Xgl_usgn32      status;
   XglSfont *sfont_obj;
   float dx, dy;
   int i, j;

   Xgl_boolean AnyText = FALSE;

   Xgl_pt_list_list *pll, *newpll;
   Xgl_pt_list *newpl;
   Xgl_pt_list pl;
   XglPrimData    pd;
   Xgl_pt_list pl2;  // probably should just reuse pl
	 


   TRACE("************* XglSwpCtx2dDef::li1AnnotationText() enter");
   tobj.cache.paths = NULL;

   //fprintf(stderr, "MC location of annotation text = (%f %f)\n", 
	//ref_pos[0].x, ref_pos[0].y);

   //if (ann_pos[0].x != 0.0 || ann_pos[0].y!=0.0) 
     // fprintf(stderr,"***ann_pos = %f %f\n",ann_pos->x,ann_pos->y);
   
   plm = xgli_util_pl_mgr_init(XGL_PT_F3D);
   if (!plm) {
      TRACE("XglSwpCtx2dDef::li1StrokeText   plm doesn't exist");
      // TODO  error reporting
      return 0;
   }
   
   /* set up Xgli_pts for transforming (will happen sooner or later */
   inpt.pt_type = intpt.pt_type = outpt.pt_type = XGL_PT_F2D;
   inf3d.x = ref_pos[0].x;
   inf3d.y = ref_pos[0].y;
   inpt.pt.f2d  = & inf3d;
   intpt.pt.f2d = & intf3d; // intermediate point since McToVdc doesn't exist
   outpt.pt.f2d = &outf2d;
   
   
   // check to see it we are doing model clipping
   //  NO MODEL CLIPPING IN 2D CONTEXTS?? 
#ifdef NOTDEFINED
   numclipplanes = ctx->getModelClipPlaneNum();
   if (numclipplanes)
   {
      TRACE("model clipping, **** not implemented ****");
      // first, clip ref_pt in model coordinates
      
      // get the MC to CC matrix
      xf = viewGrpItf->getMcToCc();
      
      // transform the ref_pt
      xf->transPt(&inpt, &outpt);
      
      // clip the ref_pt
      // TODO   model clipping
#ifdef UNDEF 
      something = ctx->getModelClipPlanes();
      
      for (i=0; i<numclipplanes; i++)
      {
	 //  clip against something[i] 
	 if (outside) 
	 {
	    TRACE("annotation text clipped away in model coordinates");
	    return(1);  // draw nothing if ref_pt is outside 
	 }
      }
#endif
   } else TRACE("not clipping in model coordinates");
#endif   
   
   
   // get the MC to VDC matrix  - used to have to do this in two steps
   xf = viewGrpItf->getMcToVdc();

   // transform the ref_pt to VDC
   xf->transPt(&inpt, &outpt);

   //fprintf(stderr, "VDC coordinate of anno text ref_pt= (%f %f)\n", 
   //	   outf2d.x, outf2d.y);

   // clip in vdc.   check each of 6  possible planes
   VCplanes  = ctx->getClipPlanes(); // OR'ed bits, 1 for each plane 
   if (VCplanes)
   {
      TRACE("clipping in VDC");
      //fprintf(stderr, "VCPlanes = 0x%x    (we're clipping)\n", VCplanes);
      VCbounds = ctx->getViewClipBounds();
      if (VCplanes & XGL_CLIP_XMIN) 
      {
	 if (outf2d.x < VCbounds.xmin) return(1);
      }
      if (VCplanes & XGL_CLIP_XMAX) 
      {
	 if (outf2d.x > VCbounds.xmax) return(1);
      }
      if (VCplanes & XGL_CLIP_YMIN) 
      {
	 if (outf2d.y < VCbounds.ymin) return(1);
      }
      if (VCplanes & XGL_CLIP_YMAX) 
      {
	 if (outf2d.y > VCbounds.ymax) return(1);
      }
   }
	  
   // TODO  getViewClipPlusWOnly() ????

   // if not rejected yet, build a multipolyline to draw the text at ann_pt
   // scale in (width *and* height) by height specification


   attrs.type             = ctx->getStextCharEncoding();
   attrs.rend.precision   = ctx->getStextPrecision();//TODO  prob should be "stroke"
   attrs.rend.exp         = ctx->getStextCharExpansionFactor();
   attrs.rend.space       = ctx->getStextCharSpacing();
   attrs.height           = ctx->getAtextCharHeight();
   UpVec                  = ctx->getAtextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y; 
   attrs.slant_angle      = ctx->getAtextCharSlantAngle();
   attrs.path             = ctx->getAtextPath();
   attrs.align.hor        = ctx->getAtextAlignHoriz();
   attrs.align.ver        = ctx->getAtextAlignVert();
   attrs.orient           = ctx->getVdcOrientation();

//fprintf(stderr, "orientation = %d\n", attrs.orient);
//if (attrs.orient == XGL_Y_DOWN_Z_AWAY) fprintf(stderr,"XGL_Y_DOWN_Z_AWAY\n");
//if (attrs.orient == XGL_Y_UP_Z_TOWARD) fprintf(stderr,"XGL_Y_UP_Z_TOWARD\n");

   attrs.rend.font[0] = ctx->getSfont0()->getSfontInst();
   attrs.rend.font[1] = ctx->getSfont1()->getSfontInst();
   attrs.rend.font[2] = ctx->getSfont2()->getSfontInst();
   attrs.rend.font[3] = ctx->getSfont3()->getSfontInst();

   if (!(attrs.type & XGL_MULTI_STR)) 
   {  /* Single String */
      char           *Cstr;

      Cstr = (char *) str;
      tobj.data.length = strlen(Cstr);
      if (tobj.data.length) 
      {  /* stuff to do if there are characters in the string */
	 AnyText = TRUE;
	 tobj.data.string = Cstr;
	 tobj.data.pt.x = outf2d.x;
	 tobj.data.pt.y = outf2d.y;
	 tobj.data.pt.z = 0.0;
	 tobj.data.dir[0].x = 1.0;   // 
	 tobj.data.dir[0].y = 0.0;   // 
	 tobj.data.dir[0].z = 0.0;   // 
	 tobj.data.dir[1].x = 0.0;   // 
	 tobj.data.dir[1].y = -1.0;  // 
	 tobj.data.dir[1].z = 0.0;   // 
	 tobj.cache.paths = NULL;
	 
	 if (!(attrs.type & XGL_CHAR_ISO)) {
	    /*
	     * single string, EUC encoded text
	     */
	    TRACE("single string, EUC encoded text");
	    if (!xgli_check_charsets(ctx->getSfont0(),
				     ctx->getSfont1(),
				     ctx->getSfont2(),
				     ctx->getSfont3(),
				     &attrs)) { return 0; }
	 }
	 else
	 {
	    /*
	     * single string, ISO encoded text
	     */
	    TRACE("single string, ISO encoded text");
	    if (!xgli_check_font(ctx->getSfont0(), &attrs)) {
	       TRACE("check_font returned 0");
	       return 0;
	    }
	 }
	 // done above UpVec = ctx->getStextCharUpVector();
	 if (UpVec.y == 0.0 && UpVec.x == 0.0) {
	    TRACE("Upvec = (0, 0)");
	    //TODO  xgli_error_report(XGL_ERR_NUM(41), XGL_2D_CTX, NULL);
	    return 0;
	 }
	 count = xgl_tx_obj_to_path(&tobj, XGL_STEXT, &attrs, &cpt);
	 //fprintf(stderr,"count returned by xgl_tx_obj_to_path = %d\n",count);
      }
   } else 
   {  /* Multi string */
      register Xgl_mono_text_list *mono_text;
      register Xgl_mono_text *mono_txt;
      register char  *Cstr;
      register Xgl_usgn32 num_txt, i, length;
      Xgl_bounds_f2d  extent;
      
      TRACE("Multi string");
      mono_text = (Xgl_mono_text_list *) str;
      
      if ((num_txt = mono_text->mono_num) > 0) 
      { /* things to do if there are characters in the string */
	 AnyText = TRUE;
	 // done above UpVec = ctx->getStextCharUpVector();
	 if (UpVec.y == 0.0 && UpVec.x == 0.0) {
	    //TODO  xgli_error_report(XGL_ERR_NUM(41), XGL_2D_CTX, NULL);
	    TRACE("upvecs all zero (naughty naughty)");
	    return 0;
	 }
	 /*
	  * Scan all text strings
	  */
	 mono_txt = mono_text->mono_list;
	 length = 0;
	 for (i = 0; i < num_txt; i++, mono_txt++) {
	    length += strlen(mono_txt->text);
	 }
	 
	 if (length) 
	 { /* (length != 0) to do if there is some text */
	    
	    extent.xmin = 0.0;
	    extent.xmax = 0.0;
	    extent.ymin = 0.0;
	    extent.ymax = 0.0;
	    cpt.x = 0.0;
	    cpt.y = 0.0;
	    tobj.data.pt.x = outf2d.x;
	    tobj.data.pt.y = outf2d.y;
	    tobj.data.pt.z = 0.0;
	    tobj.data.dir[0].x = 1.0;   
	    tobj.data.dir[0].y = 0.0;   
	    tobj.data.dir[0].z = 0.0;   
	    tobj.data.dir[1].x = 0.0;;  
	    tobj.data.dir[1].y = -1.0;   // text is Y up
	    tobj.data.dir[1].z = 0.0;   
	    tobj.cache.paths = NULL;
	    
	    tobj.cache.paths =  new Xgl_stext_path_20[length+1];
	    
	    
	    if (!tobj.cache.paths) {
	       TRACE("no cache paths??");
	       // TODO xgli_sys_error_report(XGL_ERR_NUM(-1), NULL);
	       return 0;
	    }
	    mono_txt = mono_text->mono_list;
	    length = 0;
	    for (i = 0; i < num_txt; i++, mono_txt++) {
	       sfont_obj = (XglSfont *)mono_txt->font_obj;
	       Cstr = mono_txt->text;
	       /*
		* check the font
		*/
	       if (xgli_check_font(sfont_obj, &attrs)) 
	       {
		  tobj.data.string = Cstr;
		  tobj.data.length = strlen(Cstr);
		  count = xgl_tx_obj_to_multi_path(&tobj,
						   &tobj.cache.paths[length],
						   XGL_STEXT3, // ?? or STEXT
						   &attrs,
						   &extent,
						   &cpt);
		  if (count > 0) {
		     length += count;
		  }
	       }
	    }
	    /* the call to sfont_paths_to_mpline_2d below uses "count"; so put the
	     * total length in it.
	     */
	    count = length;
	 }
	 else AnyText = FALSE; /* length == 0 */
      }
   } 


   dx = ann_pos[0].x;
   dy = ann_pos[0].y;
      

   
   // if needed, add the leader line between the ref_pt and ann_pt
   // This may be done even if no text is drawn
   if (ctx->getAtextStyle() == XGL_ATEXT_STYLE_LINE) 
   {
      TRACE("style = XGL_ATEXT_STYLE_LINE");
      if (dx  != 0.0 || dy != 0.0)
      {
	 TRACE("drawing leader line");
	 pl.pt_type = XGL_PT_I2D; 
	 pl.bbox = NULL;
	 pl.num_pts = 2;
	 pl.num_data_values = 2;
	 pl.pts.i2d  = new Xgl_pt_i2d[2];         // malloc
	 pl.pts.i2d[0].x= (int) (outf2d.x + 0.5); 
	 pl.pts.i2d[0].y= (int) (outf2d.y + 0.5);  
	 pl.pts.i2d[1].x= (int) (outf2d.x+dx + 0.5); 
	 pl.pts.i2d[1].y= (int) (outf2d.y+dy + 0.5); 

	 //fprintf(stderr, "*** leader line from (%d %d) to (%d %d)\n", 
	 //		 pl.pts.i2d[0].x,  pl.pts.i2d[0].y, 
	 //		 pl.pts.i2d[1].x,  pl.pts.i2d[1].y );
	 
	 pd.setApiData(1, NULL, NULL, NULL, &pl, NULL);  

	 ctx->assignCurStrokeAsLine();
	 
	 viewGrpItf->pushCurCoordSys();
	 viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_VDC);
	 itfMgr->li1MultiPolyline(&pd, FALSE, do_retained);
	 viewGrpItf->popCurCoordSys();

	 delete pl.pts.i2d;                      // free
      }
   }
   
   
   
   

   if (AnyText)
   {  /* might still draw some text */
      status = sfont_paths_to_mpline_3d(tobj.cache.paths,   
					count,
					&attrs,
					tobj.cache.xform,
					plm);
      //fprintf(stderr,"status from sfont_paths_to_mpline_2d=%d\n",status);
      if (status) 
      { /* begin status */
	 TRACE("drawing 2d Annotation characters");
	 pll = xgli_util_pl_mgr_pll(plm);
	 
	 //fprintf(stderr, "pll->num_pt_lists=%d\n", pll->num_pt_lists);

	 // create a I2D point_list_list for sending to Li2MultiPolyline
	 newpll = new Xgl_pt_list_list;  /* malloc */
	 if (!newpll)
	 {
	    // TODO error reporting
	    return(0);
	 }
	 newpll->num_pt_lists = pll->num_pt_lists;
	 newpll->bbox = pll->bbox;
	 newpll->pt_lists = new Xgl_pt_list[pll->num_pt_lists]; // malloc
	 for (i=0; i<pll->num_pt_lists; i++)
	 {
	    // create an I2D point list
	    newpl  = &newpll->pt_lists[i];   
	    pl2 =    pll->pt_lists[i];
	    
	    newpl->pt_type = XGL_PT_I2D;
	    newpl->bbox = pl2.bbox;
	    newpl->num_pts = pl2.num_pts;
	    newpl->num_data_values = 2;   /* X and Y only */
	    newpl->pts.i2d = new Xgl_pt_i2d[newpl->num_pts]; // malloc in loop
	    if (!newpl->pts.i2d) 
	    {
	       // TODO error processing
	    }
	    
	    //fprintf(stderr, "%d points in list %d\n", pl2.num_pts, i);

	    // convert to integer coordinates - round to nearest integer
	    if (dx != 0.0 || dy != 0.0 )
	    {
	       for (j=0; j<pl2.num_pts; j++)
	       {
		  newpl->pts.i2d[j].x = nint (pl2.pts.f3d[j].x + dx);
		  newpl->pts.i2d[j].y = nint (pl2.pts.f3d[j].y + dy);
	       }
	    }
	    else  // no offset 
	    {
	       for (j=0; j<pl2.num_pts; j++)
	       {
		  newpl->pts.i2d[j].x = nint (pl2.pts.f3d[j].x);
		  newpl->pts.i2d[j].y = nint (pl2.pts.f3d[j].y);
	       }
	    }
	 }
	 
	 // build primdata to call interface manager multipolyline
	 pd.setApiData(newpll->num_pt_lists,NULL,NULL,NULL,newpll->pt_lists,NULL);
	 
	 ctx->assignCurStrokeAsText();
	 viewGrpItf->pushCurCoordSys();
	 viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_VDC);
	 itfMgr->li1MultiPolyline(&pd, FALSE, do_retained);
	 viewGrpItf->popCurCoordSys();

	 for (i=0; i<pll->num_pt_lists; i++)
	 {
	    newpl  = &newpll->pt_lists[i];   
	    delete newpl->pts.i2d;             // free in loop
	 }
	 delete newpll->pt_lists;  // free up things taken here
	 delete newpll;  // free
      } // end if status 
   }
   
   delete tobj.cache.paths; // free
   //if (tobj.cache.paths) 
   // fprintf(stderr, "%x free'd cache.paths\n", ((int)tobj.cache.paths)-16);
   //MY_XGLI_FREE(tobj.cache.paths);
   
   xgli_util_pl_mgr_free(plm);
   
   TRACE("************* XglSwpCtx2dDef::li1AnnotationText() leaving");
   
   return 1;
   
}




