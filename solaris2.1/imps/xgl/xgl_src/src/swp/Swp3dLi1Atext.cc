/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Atext.cc	1.15	92/10/23 SMI"
 

#include "xgl/xgl.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "SwpCtx3dDef.h" 

#include "xgli/Transform.h"
#include "xgli/Sfont.h"    // need these?
#include "xgli/SfontUtil.h"


extern Xgl_boolean XgliUtModelClipPoint(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgl_pt_f3d*);


int XglSwpCtx3dDef::li1AnnotationText(void*       str,
    	                              Xgl_pt_f3d* ref_pos,  /* a single pt */
	                              Xgl_pt_f3d* ann_pos,  /* a single pt */
                                      Xgl_boolean do_retained)
{
   Xgli_plm     plm;
   Xgl_usgn32 numclipplanes;
   XglTransform* xf;
   Xgli_pt inpt, outpt;
   Xgl_pt_f3d outf3d;
   Xgl_bounds_d3d VCbounds;   // boundaries in vdc
   Xgl_clip_planes VCplanes;  // bitmask
   Xgl_Att_stext   attrs;
   Xgl_pt_f2d   UpVec;
   Xgl_stextobj    tobj;
   Xgl_sgn32       count;
   Xgl_pt_f2d      cpt;
   Xgl_usgn32      status;
   XglSfont *sfont_obj;
   float dx, dy, dz;
   int i, j;
   XglLevel *levelptr;
   Xgl_boolean AnyText = FALSE;

   TRACE("************* XglSwpCtx3dDef::li1AnnotationText() enter");

tobj.cache.paths = NULL;

//fprintf(stderr, "MC location of annotation text = (%f %f %f)\n", 
//	ref_pos[0].x, ref_pos[0].y, ref_pos[0].z);

//if (ann_pos[0].x != 0.0 || ann_pos[0].y!=0.0 || ann_pos[0].z != 0.0) 
//fprintf(stderr,"***ann_pos = %f %f %f\n",ann_pos->x,ann_pos->y,ann_pos->z);

   plm = xgli_util_pl_mgr_init(XGL_PT_F3D);
   if (!plm) {
      TRACE("XglSwpCtx3dDef::li1AnnotationText   plm doesn't exist  8^(");
      // TODO  error reporting
      return 0;
   }
   
   /* set up Xgli_pts for transforming (will happen sooner or later */
   inpt.pt_type = outpt.pt_type = /* Xgl_pt_type */ XGL_PT_F3D   ;
   inpt.pt.f3d = ref_pos;
   outpt.pt.f3d = &outf3d;


   // check to see if we are doing model clipping
   numclipplanes = ctx->getModelClipPlaneNum();
   if (numclipplanes)
   {
	if (! XgliUtModelClipPoint(ctx, viewGrpItf, ref_pos))
	    return(1);
   }

   // get the CC to DC matrix (?)  or MC to DC ?
   xf = viewGrpItf->getMcToVdc();

   // transform the ref_pt to VDC
   xf->transPt(&inpt, &outpt);
   
//   fprintf(stderr, "VDC coordinate of anno text ref_pt= (%f %f %f)\n", 
//	   outf3d.x, outf3d.y, outf3d.z);

   // clip in vdc?
   // check each of 6  possible planes
   VCplanes  = ctx->getClipPlanes(); // OR'ed bits, 1 for each plane 
   if (VCplanes)
   {
//      fprintf(stderr, "VCPlanes = 0x%x    (we're clipping)\n", VCplanes);
      VCbounds = ctx->getViewClipBounds();
      if (VCplanes & XGL_CLIP_XMIN) 
      {
	 if (outf3d.x < VCbounds.xmin) return(1);
      }
      if (VCplanes & XGL_CLIP_XMAX) 
      {
	 if (outf3d.x > VCbounds.xmax) return(1);
      }
      if (VCplanes & XGL_CLIP_YMIN) 
      {
	 if (outf3d.y < VCbounds.ymin) return(1);
      }
      if (VCplanes & XGL_CLIP_YMAX) 
      {
	 if (outf3d.y > VCbounds.ymax) return(1);
      }
      if (VCplanes & XGL_CLIP_ZMIN) 
      {
	 if (outf3d.z < VCbounds.zmin) return(1);
      }
      if (VCplanes & XGL_CLIP_ZMAX) 
      {
	 if (outf3d.z > VCbounds.zmax) return(1);
      }
   }
	  
   // getViewClipPlusWOnly() ????

   // if not rejected yet, build a multipolyline to draw the text at ann_pt
   // scale in width *and* height by height specification


   attrs.type             = ctx->getStextCharEncoding();
   attrs.rend.precision   = ctx->getStextPrecision();// prob should be "stroke"
   attrs.rend.exp         = ctx->getStextCharExpansionFactor();
   attrs.rend.space       = ctx->getStextCharSpacing();
   attrs.height           = ctx->getAtextCharHeight();
   UpVec                  = ctx->getAtextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y; // ?? not the place for this???

   //fprintf(stderr, "UpVec = (%fx %fy)\n", UpVec.x, UpVec.y);

   attrs.slant_angle      = ctx->getAtextCharSlantAngle();
   attrs.path             = ctx->getAtextPath();
   attrs.align.hor        = ctx->getAtextAlignHoriz();
   attrs.align.ver        = ctx->getAtextAlignVert();
   attrs.orient           = ctx->getVdcOrientation();


   attrs.rend.font[0] = ctx->getSfont0()->getSfontInst();
   attrs.rend.font[1] = ctx->getSfont1()->getSfontInst();
   attrs.rend.font[2] = ctx->getSfont2()->getSfontInst();
   attrs.rend.font[3] = ctx->getSfont3()->getSfontInst();

   if (!(attrs.type & XGL_MULTI_STR)) {
      char           *Cstr;

      Cstr = (char *) str;
      tobj.data.length = strlen(Cstr);
      if (tobj.data.length)
      {
	 AnyText = TRUE;
	 tobj.data.string = Cstr;
	 tobj.data.pt.x = outf3d.x;
	 tobj.data.pt.y = outf3d.y;
	 tobj.data.pt.z = outf3d.z;
	 tobj.data.dir[0].x = 1.0;   // dir[0].x; //  what to do???
	 tobj.data.dir[0].y = 0.0;   // dir[0].y;
	 tobj.data.dir[0].z = 0.0;   // dir[0].z;
	 tobj.data.dir[1].x = 0.0;   // dir[1].x;
	 tobj.data.dir[1].y = -1.0;   // dir[1].y;
	 tobj.data.dir[1].z = 0.0;   // dir[1].z;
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
	    // xgli_error_report(XGL_ERR_NUM(41), XGL_3D_CTX, NULL);
	    return 0;
	 }
	 count = xgl_tx_obj_to_path(&tobj, XGL_STEXT3, &attrs, &cpt);
	 // fprintf(stderr, "count returned by xgl_tx_obj_to_path = %d\n",count);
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
	    // xgli_error_report(XGL_ERR_NUM(41), XGL_3D_CTX, NULL);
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
	 { /* (length != 0)   to do if there is some text */
	 
	    extent.xmin = 0.0;
	    extent.xmax = 0.0;
	    extent.ymin = 0.0;
	    extent.ymax = 0.0;
	    cpt.x = 0.0;
	    cpt.y = 0.0;
	    tobj.data.pt.x = outf3d.x;
	    tobj.data.pt.y = outf3d.y;
	    tobj.data.pt.z = outf3d.z;
	    tobj.data.dir[0].x = 1.0;   // dir[0].x;
	    tobj.data.dir[0].y = 0.0;   // dir[0].y;
	    tobj.data.dir[0].z = 0.0;   // dir[0].z;
	    tobj.data.dir[1].x = 0.0;;  // dir[1].x;
	    tobj.data.dir[1].y = -1.0;   // dir[1].y;
	    tobj.data.dir[1].z = 0.0;   // dir[1].z;
	    tobj.cache.paths = NULL;
	    
	    // old tobj.cache.paths = (Xgl_stext_path *)
	    //        malloc((length + 1) * sizeof(Xgl_stext_path));
	    tobj.cache.paths =  new Xgl_stext_path_20[length+1];
	    
	    
	    if (!tobj.cache.paths) {
	       TRACE("no cache paths???");
	       // xgli_sys_error_report(XGL_ERR_NUM(-1), NULL);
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
						   XGL_STEXT3,
						   &attrs,
						   &extent,
						   &cpt);
		  if (count > 0) {
		     length += count;
		  }
	       }
	    }
	    /* the call to sfont_paths_to_mpline_3d below uses "count"; so put the
	     * total length in it.
	     */
	    count = length;
	 } /* length != 0 */
	 else AnyText = FALSE; /* length == 0 */
      } /* if characters in the string */
   } /* Multi String */

   dx = ann_pos[0].x;
   dy = ann_pos[0].y;
   dz = ann_pos[0].z;

   // if needed, add the leader line between the ref_pt and ann_pt
   if (ctx->getAtextStyle() == XGL_ATEXT_STYLE_LINE) 
   {
      if (dx != 0.0 || dy != 0.0 || dz != 0.0)
      {
	 XglPrimData  peedee;
	 Xgl_pt_list pl;
	 
	 pl.pt_type = XGL_PT_F3D; // ???
	 pl.bbox = NULL;
	 pl.num_pts = 2;
	 pl.num_data_values = 3;
	 pl.pts.f3d  = new Xgl_pt_f3d[2]; // malloc
	 pl.pts.f3d[0].x=outf3d.x; 
	 pl.pts.f3d[0].y=outf3d.y;  
	 pl.pts.f3d[0].z = outf3d.z;
	 pl.pts.f3d[1].x=outf3d.x+dx; 
	 pl.pts.f3d[1].y=outf3d.y+dy; 
	 pl.pts.f3d[1].z=outf3d.z+dz;
	 
//	 fprintf(stderr, "*** leader line from (%f %f %f) to (%f %f %f)\n", 
//		 pl.pts.f3d[0].x,  pl.pts.f3d[0].y, pl.pts.f3d[0].z, 
//		 pl.pts.f3d[1].x,  pl.pts.f3d[1].y, pl.pts.f3d[1].z);
	 
	 peedee.setApiData(1, NULL, NULL, NULL, &pl, NULL);  

	 ctx->assignCurStrokeAsLine();
	 
	 viewGrpItf->pushCurCoordSys();
	 viewGrpItf->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_VDC);
	 itfMgr->li1MultiPolyline(&peedee, FALSE, do_retained);
	 viewGrpItf->popCurCoordSys();
	 
	 delete pl.pts.f3d;  // free
      }
   }
      
      
   Xgl_pt_list pl2;

   if (AnyText)
   {  /* might still draw some text */
      status = sfont_paths_to_mpline_3d(tobj.cache.paths,
					count,
					&attrs,
					tobj.cache.xform,
					/*ctx,*/
					plm);
      
      
      if (status) 
      {
	 TRACE("drawing characters");
	 Xgl_pt_list_list *pll;
	 
	 pll = xgli_util_pl_mgr_pll(plm);
	 
	 // move all points by ann_pos offset 
	 if (dx != 0.0 || dy != 0.0 || dz!= 0.0)
	 {
	    for (i=0; i<pll->num_pt_lists; i++)
	    {
	       pl2 = pll->pt_lists[i];
	       
	       for (j=0; j<pl2.num_pts; j++)
	       {
		  pl2.pts.f3d[j].x += dx;
		  pl2.pts.f3d[j].y += dy;
		  pl2.pts.f3d[j].z += dz;
	       }
	    }
	 }
	 
	 
	 
	 
	 // build primdata to call interface manager multipolyline
	 XglPrimData    pd;
	 
	 pd.setApiData(pll->num_pt_lists, NULL,NULL,NULL, pll->pt_lists, NULL);

	 
	 ctx->assignCurStrokeAsText();
	 
	 viewGrpItf->pushCurCoordSys();
	 viewGrpItf->setCurCoordSys(XGLI_LI1_3D_COORD_SYS_VDC);
	 itfMgr->li1MultiPolyline(&pd, FALSE, do_retained);
	 viewGrpItf->popCurCoordSys();

	 
	 // delete api_data->facet_data.facet_list;
      }
   }
   delete tobj.cache.paths;
   
   xgli_util_pl_mgr_free(plm);
   
   TRACE("************* XglSwpCtx3dDef::li1AnnotationText() leaving ");
   
   return 0;
}

