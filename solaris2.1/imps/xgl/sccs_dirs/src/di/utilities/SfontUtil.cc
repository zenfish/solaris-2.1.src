/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SfontUtil.cc	1.16	92/10/27 SMI"	/* SOURCE	*/


//#define WORDY 

#include "xgl/xgl.h"

// Sfont class and structures
#include "xgli/Sfont.h"
#include "xgli/SfontUtil.h"


// string function (strlen, strcpy, 
#include <string.h>

// math functions (tan, sqrt)
#include <math.h>
#include "xgli/SysState.h"

// debugging of malloc
#define MY_XGLI_FREE(p)  { delete(p); }
#define MY_MALLOC(thing)   new thing
#define MY_MALLOC_ARRAY(thing, howmany) new thing[(howmany)]

//
//   SfontUtil.cc    utilities to turn ascii strings into lines
//                 for Stroke Fonts. These might be useful to 
//                 any device pipeline writer
//

/*
 *      get_stroke(stroke, fp) extracts the definition of characters
 *      from the font file.  It return -1 if anything goes wrong, 0 if
 *      everty thing is OK.  The cleaning up (dangling everything) is
 *      done by the calling function.
 */

Xgl_sgn32
get_stroke(Xgl_spath  *stroke, FILE *fp)
{
   register Xgl_subpath *subbpath;
   register Xgl_sgn32   i;
   register Xgl_sgn32   npath;


   npath = stroke->n_subpaths;
   subbpath = stroke->subpaths = (Xgl_subpath *)MY_MALLOC_ARRAY(Xgl_subpath,
		     (unsigned int)npath);  

   if (!subbpath) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
       return -1; 
   }
   
   for (i = 0; i < npath; i++, subbpath++) {
      subbpath->pts.bbox = NULL;
      subbpath->pts.pt_type = XGL_PT_F2D;
      subbpath->pts.pts.f2d = NULL;
   }

   subbpath = stroke->subpaths;
   for (i = 0; i < npath; i++, subbpath++) {
      if (fread((char *)&subbpath->n_pts,
		sizeof(subbpath->n_pts), 1, fp) != 1 ||
	  fread((char *)&subbpath->closed,
		sizeof (subbpath->closed), 1, fp) != 1) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-23", XGL_SFONT, NULL, NULL);
	  return -1; 
      }
      if (subbpath->n_pts <= 0)
	 continue;
      
      subbpath->pts.pts.f2d = 
	(Xgl_pt_f2d *)MY_MALLOC_ARRAY(Xgl_pt_f2d,subbpath->n_pts);  

      if (!(subbpath->pts.pts.f2d)) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL); 
	  return -1; 
      }
      if (fread((char *) subbpath->pts.pts.f2d,
		sizeof (Xgl_pt_f2d), subbpath->n_pts, fp) !=
	  subbpath->n_pts) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-23", XGL_SFONT, NULL, NULL);
	  return -1;  
      }
   }
   return 0;
}








/*
 *      xgli_wfont_unload(font_handle) frees up everything allocated by the
 *      font loader.
 */

void
xgli_wfont_unload(Xgl_sfont_data *handle)
{
   register Xgl_sfont_ch **ch_font;
   register Xgl_spath     *stroke;
   register Xgl_subpath  *subbpath;
   register Xgl_sgn32    i, j;
  
   TRACE("xgli_wfont_unload"); 
   if (handle == NULL) return;
   
   for (i = 0, ch_font = handle->ch_data; i < handle->num_ch; i++, ch_font++)
      if (*ch_font != NULL) {
	 stroke = &(*ch_font)->strokes;
	 if (stroke->subpaths != NULL) {
	    for (j = 0, subbpath = stroke->subpaths;
		 j < stroke->n_subpaths;
		 j++, subbpath++)   {
	       MY_XGLI_FREE(subbpath->pts.pts.f2d); // free
	       subbpath->pts.pts.f2d = NULL;
	    }
	    MY_XGLI_FREE(stroke->subpaths); // free
	    stroke->subpaths = NULL;
	 }
	 MY_XGLI_FREE(*ch_font); // free
	 *ch_font = NULL;
      }
   if (handle->ch_data) MY_XGLI_FREE(handle->ch_data); // free 
   handle->ch_data = NULL;
   MY_XGLI_FREE(handle); // free 
   handle = NULL;

}








void
xgli_compute_size_of_text_str(
Xgl_sgn32	    num_paths,
Xgl_stext_path_20	    *paths,
Xgl_sgn32	    *total_num_pts,
Xgl_sgn32	    *total_num_subpaths)
{
   register Xgl_sgn32		s, np, nsp;
   register Xgl_subpath	*sp;
   register Xgl_stext_path_20	*stext_path;

   TRACE("xgli_compute_size_of_text_str: enter");
   /* For all characters (each composed of a path) ... */
   
   np = nsp = 0;
   stext_path = paths;
   while (num_paths--) {
      /* Add number of subpaths in each character to total */
      s = stext_path->path->n_subpaths;
      nsp += s;
      
      /* Add number of vertices in each character to total */
      sp = stext_path->path->subpaths;
      while (s--) {
	 np += (sp++)->n_pts;
      }
      stext_path++;
   }
   *total_num_pts = np;
   *total_num_subpaths = nsp;
   TRACE("xgli_compute_size_of_text_str: leave");

}



void
sfont_move_points_f3d(Xgl_sgn32       cnt, 
		Xgl_pt_f2d     *ip, 
		Xgl_pt_f2d     *translate, 
		Xgl_Att_stext  *attrs, 
		Xgl_pt_f3d     *op)
{
   register  float	e;
   register  float	dx, dy;
   
   e = attrs->rend.exp;
   dx = translate->x;
   dy = translate->y;
   while ( cnt--) {
      op->x     = ip->x * e + dx;
      (op++)->y = (ip++)->y + dy;
   }
}


void
sfont_transform_points_f3d(Xgl_sgn32 cnt, 
			       Xgl_matrix_f3d xf, 
			       Xgl_pt_f3d *pts)
{
   register  float		x, y, z;
   
   while (cnt--) {
      x = pts->x * xf[0][0] + pts->y * xf[0][1] + xf[0][3];
      y = pts->x * xf[1][0] + pts->y * xf[1][1] + xf[1][3];
      z = pts->x * xf[2][0] + pts->y * xf[2][1] + xf[2][3];
      pts->x = x;
      pts->y = y;
      pts->z = z;
      pts++; 
   }
}



// static
Xgl_usgn32 
sfont_paths_to_mpline_3d(
Xgl_stext_path_20	*paths,		/* List of paths; one path per char */
Xgl_sgn32	count,		/* Number of characters */
Xgl_Att_stext	*attrs,
Xgl_matrix_f3d	xf,
Xgli_plm	plm)
{
   Xgl_sgn32	total_num_pts;
   Xgl_sgn32	total_num_subpaths;
   register	Xgl_sgn32	i, j;
   register	Xgl_pt_list	*cur_pl;
   register	Xgl_pt_f3d	*cur_pt;
   register	Xgl_subpath	*sp;
   register	Xgl_stext_path_20	*stext_path;
   Xgl_pt_f3d	*p_f3d;
   Xgl_pt_list_list *pll;
   Xgl_bbox	*bbox;
   float		xmin, ymin, xmax, ymax, zmin, zmax;
   
   TRACE("sfont_paths_to_mpline_3d: enter");
   xgli_compute_size_of_text_str(count, paths, 
				 &total_num_pts, &total_num_subpaths);
   
   if (!total_num_subpaths) 
      return(0);
   
   /* Allocate storage for a list of point lists */
   i = xgli_util_pl_mgr_need_n_pt_lists(plm, total_num_subpaths);
   if (i == 0)
      return(0);
   
   /* allocate all the points contiguously; set each point list to
    * point to sequence of points in this (big) list.
    */
   i = xgli_util_pl_mgr_need_n_pts(plm, 0, total_num_pts);
   if (i == 0)
      return(0);
   
   pll = xgli_util_pl_mgr_pll(plm);
   pll->num_pt_lists = total_num_subpaths;
   
   cur_pl = &(pll->pt_lists[0]);
   cur_pt = p_f3d = pll->pt_lists[0].pts.f3d;
   
   stext_path = paths;
   
   /* For all characters in text string ... */
   j = count;
   while (j--) {
      sp = stext_path->path->subpaths;
      
      /* For all individual subpaths in a character's path ... */
      i = stext_path->path->n_subpaths;
      while (i--) {
	 /* Put points of subpath into Xgl point list */
	 sfont_move_points_f3d( sp->n_pts, sp->pts.pts.f2d, 
			 &(stext_path->trans), attrs, cur_pt);
	 cur_pl->pt_type = XGL_PT_F3D;
	 cur_pl->bbox = NULL;
	 cur_pl->num_pts = sp->n_pts;
	 cur_pl->pts.f3d = cur_pt;
	 cur_pl++;
	 cur_pt += sp->n_pts;
	 sp++;
      }
      stext_path++;
   }
   
   /* Transform all point from Text Local Coords to Local Model Coords */
   sfont_transform_points_f3d(total_num_pts, xf, p_f3d);
   
   /* Compute the global bbox */
   xmin = ymin = zmin = infinity();
   xmax = ymax = zmax = -infinity();
   for (i = 0; i < total_num_pts; i++) {
      if (p_f3d[i].x < xmin) 
	 xmin = p_f3d[i].x;
      if (p_f3d[i].y < ymin) 
	 ymin = p_f3d[i].y;
      if (p_f3d[i].z < zmin) 
	 zmin = p_f3d[i].z;
      if (p_f3d[i].x > xmax) 
	 xmax = p_f3d[i].x;
      if (p_f3d[i].y > ymax) 
	 ymax = p_f3d[i].y;
      if (p_f3d[i].z > zmax) 
	 zmax = p_f3d[i].z;
   }
   bbox = xgli_util_pl_mgr_pll_bbox(plm);
   pll->bbox = bbox;
   bbox->bbox_type = XGL_BBOX_F3D;
   bbox->box.f3d.xmin = xmin;
   bbox->box.f3d.xmax = xmax;
   bbox->box.f3d.ymin = ymin;
   bbox->box.f3d.ymax = ymax;
   bbox->box.f3d.zmin = zmin;
   bbox->box.f3d.zmax = zmax;
   
   TRACE("sfont_paths_to_mpline_3d: leave");
   return(1);
}






static void
sfont_move_points_f2d(Xgl_sgn32	cnt,
		Xgl_pt_f2d	*ip,
		Xgl_pt_f2d	*translate,
		Xgl_Att_stext	*attrs,
		Xgl_pt_f2d	*op)
{
   register  float	e;
   register  float	dx, dy;
   
   e = attrs->rend.exp;
   dx = translate->x;
   dy = translate->y;
   while ( cnt--) {
      op->x     = ip->x * e + dx;
      (op++)->y = (ip++)->y + dy;
   }
}


static void
sfont_transform_points_f2d(Xgl_sgn32 cnt, Xgl_matrix_f3d xf, Xgl_pt_f2d *pts)
{
   register  float		x, y;
   
   while (cnt--) {
      x = pts->x * xf[0][0] + pts->y * xf[0][1] + xf[0][3];
      y = pts->x * xf[1][0] + pts->y * xf[1][1] + xf[1][3];
      pts->x = x;
      pts->y = y;
      pts++; 
   }
}





Xgl_usgn32
sfont_paths_to_mpline_2d(
Xgl_stext_path_20	*paths,		/* List of paths; one path per char */
Xgl_sgn32	count,		/* Number of characters */
Xgl_Att_stext	*attrs,
Xgl_matrix_f3d	xf,
//XglContext	*ctx_obj,
Xgli_plm	plm)
{
   //   Xgl_obj_type	    obj_type;
   Xgl_sgn32	    total_num_pts;
   Xgl_sgn32	    total_num_subpaths;
   register	Xgl_sgn32	    i, j;
   register	Xgl_pt_list	    *cur_pl;
   register	Xgl_pt_f2d	    *cur_pt;
   register	Xgl_subpath	    *sp;
   register	Xgl_stext_path_20	    *stext_path;
   Xgl_pt_f2d	    *p_f2d;
   Xgl_pt_list_list    *pll;
   Xgl_bbox	    *bbox;
   float		    xmin, ymin, xmax, ymax;
   
   
   
   TRACE("sfont_paths_to_mpline_2d: enter");
   xgli_compute_size_of_text_str(count, paths, 
				 &total_num_pts, &total_num_subpaths);
   
   if (!total_num_subpaths)
      return(0);
   
   /* Allocate storage for a list of point lists */
   i = xgli_util_pl_mgr_need_n_pt_lists(plm, total_num_subpaths);
   if (i == 0)
      return(0);
   
   /* allocate all the points contiguously; set each point list to
    * point to sequence of points in this (big) list.
    */
   i = xgli_util_pl_mgr_need_n_pts(plm, 0, total_num_pts);
   if (i == 0)
      return(0);
   
   pll = xgli_util_pl_mgr_pll(plm);
   pll->num_pt_lists = total_num_subpaths;
   
   cur_pl = &(pll->pt_lists[0]);
   cur_pt = p_f2d = pll->pt_lists[0].pts.f2d;
   
   stext_path = paths;
   
   /* For all characters in text string ... */
   j = count;
   while (j--) {
      sp = stext_path->path->subpaths;
      
      /* For all individual subpaths in a character's path ... */
      i = stext_path->path->n_subpaths;
      while (i--) {
	 /* Put points of subpath into Xgl point list */
	 sfont_move_points_f2d( sp->n_pts, sp->pts.pts.f2d, 
			 &(stext_path->trans), attrs, cur_pt);
	 cur_pl->pt_type = XGL_PT_F2D;
	 cur_pl->bbox = NULL;
	 cur_pl->num_pts = sp->n_pts;
	 cur_pl->pts.f2d = cur_pt;
	 cur_pl++;
	 cur_pt += sp->n_pts;
	 sp++;
      }
      stext_path++;
   }
   
   /* Transform all point from Text Local Coords to Local Model Coords */
   sfont_transform_points_f2d(total_num_pts, xf, p_f2d);
   
   /* Compute the global bbox */
   xmin = ymin =  infinity();
   xmax = ymax = -infinity();
   for (i = 0; i < total_num_pts; i++) {
      if (p_f2d[i].x < xmin) 
	 xmin = p_f2d[i].x;
      if (p_f2d[i].y < ymin) 
	 ymin = p_f2d[i].y;
      if (p_f2d[i].x > xmax) 
	 xmax = p_f2d[i].x;
      if (p_f2d[i].y > ymax) 
	 ymax = p_f2d[i].y;
   }
   bbox = xgli_util_pl_mgr_pll_bbox(plm);
   pll->bbox = bbox;
   bbox->bbox_type = XGL_BBOX_F2D;
   bbox->box.f2d.xmin = xmin;
   bbox->box.f2d.xmax = xmax;
   bbox->box.f2d.ymin = ymin;
   bbox->box.f2d.ymax = ymax;
   
   TRACE("sfont_paths_to_mpline_2d: leave");
   return(1);
}














#define ALIGN_PT_PATH_UP( font, align, box, cpt, ap) \
{ \
   switch( (align).hor) {	\
      case XGL_STEXT_ALIGN_HORIZ_LEFT: (ap)->x = (cpt)->x = (box)->xmin;break;\
      case XGL_STEXT_ALIGN_HORIZ_NORMAL:	\
      case XGL_STEXT_ALIGN_HORIZ_CENTER: \
	   (ap)->x = (cpt)->x = ((box)->xmin + (box)->xmax) / 2.0; break; \
      case XGL_STEXT_ALIGN_HORIZ_RIGHT: (ap)->x = (cpt)->x =(box)->xmax;break;\
   } \
   switch( (align).ver) { \
      case XGL_STEXT_ALIGN_VERT_NORMAL: \
      case XGL_STEXT_ALIGN_VERT_BASE: \
	   (ap)->y = (box)->ymin - (font)->bottom; break; \
      case XGL_STEXT_ALIGN_VERT_BOTTOM: (ap)->y = (box)->ymin; break; \
      case XGL_STEXT_ALIGN_VERT_TOP: (ap)->y = (box)->ymax; break; \
      case XGL_STEXT_ALIGN_VERT_CAP: \
	   (ap)->y = (box)->ymax - ((font)->top - XGL_CAP); break; \
      case XGL_STEXT_ALIGN_VERT_HALF: \
	   (ap)->y = XGL_HALF + (box->ymax - (font)->top) / 2.0; break; \
   } \
}

#define ALIGN_PT_PATH_DOWN( font, align, box, cpt, ap) \
{ \
   switch( (align).hor) { \
      case XGL_STEXT_ALIGN_HORIZ_LEFT: (ap)->x = (cpt)->x = (box)->xmin;break;\
      case XGL_STEXT_ALIGN_HORIZ_NORMAL: \
      case XGL_STEXT_ALIGN_HORIZ_CENTER: \
	   (ap)->x = (cpt)->x = ((box)->xmin + (box)->xmax) / 2.0; break; \
      case XGL_STEXT_ALIGN_HORIZ_RIGHT: (ap)->x = (cpt)->x =(box)->xmax;break;\
      } \
   switch( (align).ver) { \
      case XGL_STEXT_ALIGN_VERT_BASE: \
	   (ap)->y = (box)->ymin - (font)->bottom; break; \
      case XGL_STEXT_ALIGN_VERT_BOTTOM: (ap)->y = (box)->ymin; break; \
      case XGL_STEXT_ALIGN_VERT_NORMAL: \
      case XGL_STEXT_ALIGN_VERT_TOP: (ap)->y = (box)->ymax; break; \
      case XGL_STEXT_ALIGN_VERT_CAP: \
	   (ap)->y=(box)->ymax - ((font)->top - XGL_CAP); break; \
      case XGL_STEXT_ALIGN_VERT_HALF: \
	   (ap)->y = XGL_HALF + ((box)->ymin - (font)->bottom) / 2.0; break; \
   } \
}

#define ALIGN_PT_PATH_LEFT( font, align, box, cpt, ap) \
{ \
   switch( (align).hor) { \
      case XGL_STEXT_ALIGN_HORIZ_LEFT: (ap)->x = (box)->xmin; break; \
      case XGL_STEXT_ALIGN_HORIZ_CENTER: \
	   (ap)->x = ((box)->xmin + (box)->xmax) / 2.0; break; \
      case XGL_STEXT_ALIGN_HORIZ_NORMAL: \
      case XGL_STEXT_ALIGN_HORIZ_RIGHT: (ap)->x = (box)->xmax; break; \
   } \
   switch( (align).ver) { \
      case XGL_STEXT_ALIGN_VERT_NORMAL: \
      case XGL_STEXT_ALIGN_VERT_BASE: \
	   (ap)->y = (cpt)->y = (box)->ymin - (font)->bottom;  break; \
      case XGL_STEXT_ALIGN_VERT_BOTTOM: (ap)->y = (cpt)->y =(box)->ymin;break;\
      case XGL_STEXT_ALIGN_VERT_TOP: (ap)->y = (cpt)->y = (box)->ymax; break; \
      case XGL_STEXT_ALIGN_VERT_CAP: \
	   (ap)->y = (cpt)->y = (box)->ymax - ((font)->top - XGL_CAP); break; \
      case XGL_STEXT_ALIGN_VERT_HALF: (ap)->y = (cpt)->y = XGL_HALF; break; \
   } \
}

#define ALIGN_PT_PATH_RIGHT( font, align, box, cpt, ap) \
{ \
   switch( (align).hor) { \
      case XGL_STEXT_ALIGN_HORIZ_NORMAL: \
      case XGL_STEXT_ALIGN_HORIZ_LEFT: (ap)->x = (box)->xmin; break; \
      case XGL_STEXT_ALIGN_HORIZ_CENTER: \
	   (ap)->x = ((box)->xmin + (box)->xmax) / 2.0; break; \
      case XGL_STEXT_ALIGN_HORIZ_RIGHT: (ap)->x = (box)->xmax; break; \
   } \
   switch( (align).ver) { \
      case XGL_STEXT_ALIGN_VERT_NORMAL: \
      case XGL_STEXT_ALIGN_VERT_BASE: \
	   (ap)->y = (cpt)->y = (box)->ymin - (font)->bottom; break; \
      case XGL_STEXT_ALIGN_VERT_BOTTOM: (ap)->y = (cpt)->y =(box)->ymin;break;\
      case XGL_STEXT_ALIGN_VERT_TOP: (ap)->y = (cpt)->y = (box)->ymax; break; \
      case XGL_STEXT_ALIGN_VERT_CAP: \
	   (ap)->y = (cpt)->y = (box)->ymax - ((font)->top-XGL_CAP); break; \
      case XGL_STEXT_ALIGN_VERT_HALF: (ap)->y = (cpt)->y = XGL_HALF; break; \
   } \
}


static void
tx_font_data_use(Sfont_inst  *font_handle, Xgl_Meta_font  *meta)
{
   TRACE("tx_font_data_use()");
   if (font_handle) {
      if (font_handle->font) {
	 if (font_handle->font->top > meta->top)
	    meta->top = font_handle->font->top;
	 if (font_handle->font->bottom < meta->bottom)
	    meta->bottom = font_handle->font->bottom;
	 if (font_handle->font->max_width > meta->width)
	    meta->width = font_handle->font->max_width;
      } else {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SFONT, 
			"tx_font_data_use()", NULL); 
	 TRACE("tx_font_data_use()   font_handle NULL");
	 return;
      }
   }
}


#define SINGLE_ISO_DECODE(str,font_data,char_data) \
if ((unsigned int)(*(str))>(*(font_data))->font->num_ch) \
{ \
  TEXT_CHAR_TO_POLY((*(font_data))->font,(*(font_data))->font->default_char, (char_data)); \
} \
else \
{ \
   TEXT_CHAR_TO_POLY((*(font_data))->font,(unsigned char)(*(str)),(char_data)); \
}











#define MULTI_ISO_DECODE(str,font_data,char_data) \
if ((unsigned int)(*(str)) > (font_data)->font->num_ch) { \
   TEXT_CHAR_TO_POLY( (font_data)->font, (font_data)->font->default_char, (char_data)); \
} else { \
   TEXT_CHAR_TO_POLY( (font_data)->font, (unsigned char)(*(str)), (char_data)); \
}


// this macro decodes the string into character data (paths) 
// if you can figure out how to make this easier to debug without making
// it slower, more power to you (a great case for in line expansion) 
#define SINGLE_EUC_DECODE(str,font_data,char_data) \
{ \
   static Xgl_sgn32	first_byte; \
   static Xgl_sfont_data	*use_font;\
   use_font = NULL;\
   (char_data) = NULL; \
   if ((unsigned char) *(str) >= 128) \
   {/* use an alternate character set */ \
      if (*(str) == '\216') \
      { \
        if ((font_data)[2]) use_font = (font_data)[2]->font; \
	(str)++; \
      } \
      else if (*(str) == '\217') \
      { \
	if ((font_data)[3]) use_font = (font_data)[3]->font; \
	(str)++; \
      } else \
      { \
         if ((font_data)[1]) use_font = (font_data)[1]->font;  \
      }  \
      /* if ((...)->num_ch > 256) then is is a 2 char font */ \
      if (use_font && use_font->num_ch > 256) \
      { /* >256 */\
         if ((first_byte = ((*(str)++ & '\177') - 33)) < 0) \
	 { \
	    if (first_byte == -1) \
	    { /* space */ \
	       if ( (*(str) & '\200') && /* not cs0 */\
		    (*(str) != '\216') && /* not cs2 control */ \
		    (*(str) != '\217') ) /* not cs3 control */ \
	       {   \
	          TEXT_CHAR_TO_POLY( use_font,32,(char_data)); \
               } else \
               { \
                  (str)--; /* no 2nd byte */ \
                  (char_data) = NULL; \
               } \
            } else \
            { /* first byte not space or char */ \
               (char_data) = NULL; \
            } \
         } else \
         { /* first byte valid */ \
            if ( (*(str) & '\200') && /* not cs0 */\
                 (*(str) != '\216') && /* not cs2 control */ \
                 (*(str) != '\217') )   /* not cs3 control */ \
		 { \
                    TEXT_CHAR_TO_POLY( use_font, \
                       first_byte * 128 + (*(str) & '\177'), (char_data)); \
                 } \
                 else { \
		    (str)--; /* no 2nd byte */ \
                    (char_data) = NULL; \
                 } \
         }\
      } /* > 256 */ \
      else if (use_font)\
      { \
         TEXT_CHAR_TO_POLY(use_font, *(str) & '\177', (char_data)); \
      } \
   } /* end 'use alt character set' */ \
   else \
   { /* use the primary character set */ \
      /* if ((...)->num_ch > 256) then is is a 2 char font */ \
      if ( (*(font_data))->font->num_ch > 256) \
      { \
         if ((first_byte = (*(str)++ - 33)) < 0) \
         { \
            if (first_byte == -1) \
            { /* space */ \
               /* cs0 2nd byte? */ \
               if ((*str) && !((unsigned char) *(str) > 128)) \
               { \
                  TEXT_CHAR_TO_POLY((*(font_data))->font,32,(char_data));\
               } else { \
                  (str)--; /* no 2nd byte */ \
                  (char_data) = NULL; \
               } \
            } else { /* first byte not space or char */ \
               (char_data) = NULL; \
            } \
         } else { /* first byte valid */ \
            /* cs0 2nd byte? */ \
            if ((*str) && !((unsigned char) *(str) > 128)) { \
               TEXT_CHAR_TO_POLY( (*(font_data))->font, \
               first_byte * 128 + *(str), (char_data)); \
            } else { \
               (str)--; /* no 2nd byte */ \
               (char_data) = NULL; \
            } \
         }\
      } else { \
         TEXT_CHAR_TO_POLY((*(font_data))->font, (*(str) & 0x7f),(char_data));\
      } \
   } /* end 'use primary character set' */ \
}

/* this macro decodes the string into character data (paths) */
/* if you can figure out how to make this easier to debug without making */
/* it slower, more power to you (a great case for in line expansion) */
#define MULTI_EUC_DECODE(str,font_data,char_data) \
{ \
   static Xgl_sgn32	first_byte; \
   /* if ((...)->num_ch > 256) then is is a 2 char font */ \
   if ( (font_data)->font->num_ch > 256) \
   { \
      if ((first_byte = (*(str)++ - 33)) < 0) \
      { \
         if (first_byte == -1) \
	 { /* space */  /* cs0 2nd byte? */ \
            if ((*str) && !((unsigned char) *(str) > 128)) \
	    { \
	       TEXT_CHAR_TO_POLY((font_data)->font,32,(char_data));\
	    } \
	    else \
	    { \
	       (str)--; /* no 2nd byte */ \
	       (char_data) = NULL; \
	    } \
	 } \
	 else \
	 { /* first byte not space or char */ \
	    (char_data) = NULL; \
	 } \
      } \
      else \
      { /* first byte valid */ /* cs0 2nd byte? */ \
         if ((*str) && !((unsigned char) *(str) > 128)) \
	 { \
	    TEXT_CHAR_TO_POLY( (font_data)->font, \
			        first_byte * 128 + *(str), (char_data)); \
	 } \
	 else \
	 { \
	    (str)--; /* no 2nd byte */ \
	    (char_data) = NULL; \
	 } \
      }\
   } \
   else \
   { \
      TEXT_CHAR_TO_POLY( (font_data)->font, (*(str) & 0x7f), (char_data)); \
   } \
}


/* Text extent stuff */
static Xgl_sgn32
box_path_up(char		*str,
	    Xgl_Att_stext	*attrs,
	    Xgl_Meta_font	*meta_font,
	    Xgl_bounds_f2d	*box,
	    Xgl_pt_f2d		*align_pt,
	    Xgl_pt_f2d		*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, expP;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		cur, end, temp;
   
   expP = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   box->ymax = 0.0;
   box->ymin = 0.0;
   cur.y = 0.0;
   end.y = 0.0;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    end.y = cur.y + (meta_font->top - meta_font->bottom);
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.y = end.y + sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE(str,attrs->rend.font,char_data);
	 if ( char_data) {
	    end.y = cur.y + (meta_font->top - meta_font->bottom);
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.y = end.y + sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->ymin > box->ymax) {
	 temp.y = box->ymax;
	 box->ymax = box->ymin + meta_font->bottom;
	 box->ymin = temp.y + meta_font->bottom;
      } else {
	 box->ymin = meta_font->bottom;
	 box->ymax += meta_font->bottom;
      }
      cpt->y = cur.y;
      box->xmax = meta_font->width * 0.5 * expP ;
      box->xmin = - box->xmax;
      ALIGN_PT_PATH_UP( meta_font, attrs->align, box, cpt, align_pt)
      } else {	/* No valid chars. */
	 box->xmin = box->xmax = box->ymin = box->ymax = 0.0;
	 cpt->x = cpt->y = align_pt->x = align_pt->y = 0.0;
      }
   return cnt;
}




static Xgl_sgn32
box_path_down(char		*str,
	      Xgl_Att_stext	*attrs,
	      Xgl_Meta_font	*meta_font,
	      Xgl_bounds_f2d	*box,
	      Xgl_pt_f2d	*align_pt,
	      Xgl_pt_f2d	*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		cur, end, temp;
   
TRACE("box_path_down");
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   box->ymax = 0.0;
   box->ymin = 0.0;
   cur.y = 0.0;
   end.y = 0.0;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    end.y = cur.y - (meta_font->top - meta_font->bottom);
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.y = end.y - sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE(str,attrs->rend.font,char_data);
	 if ( char_data) {
	    end.y = cur.y - (meta_font->top - meta_font->bottom);
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.y = end.y - sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->ymax < box->ymin) {
	 temp.y = box->ymax;
	 box->ymax = box->ymin;
	 box->ymin = temp.y;
      } else {
	 box->ymin += meta_font->top;
	 box->ymax = meta_font->top;
      }
      box->xmax = meta_font->width * 0.5 * exp ;
      box->xmin = - box->xmax;
      cpt->y = cur.y;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_DOWN( meta_font, attrs->align, box, cpt, align_pt)
      } else {	/* No valid chars. */
	 box->xmin = box->xmax = box->ymin = box->ymax = 0.0;
	 cpt->x = cpt->y = align_pt->x = align_pt->y = 0.0;
      }
   return cnt;
}

static Xgl_sgn32
box_path_left(char		*str,
	      Xgl_Att_stext	*attrs,
	      Xgl_Meta_font	*meta_font,
	      Xgl_bounds_f2d	*box,
	      Xgl_pt_f2d	*align_pt,
	      Xgl_pt_f2d	*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		cur, end;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   box->xmin = 0.0;
   box->xmax = 0.0;
   cur.x = 0.0;
   end.x = 0.0;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    end.x = cur.x - char_data->right * exp;
	    if ( cur.x > box->xmax )
	       box->xmax = cur.x;
	    if ( cur.x < box->xmin )
	       box->xmin = cur.x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cur.x = end.x - sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE(str,attrs->rend.font,char_data);
	 if ( char_data) {
	    end.x = cur.x - char_data->right * exp;
	    if ( cur.x > box->xmax )
	       box->xmax = cur.x;
	    if ( cur.x < box->xmin )
	       box->xmin = cur.x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cur.x = end.x - sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->xmax < box->xmin) {
	 end.x = box->xmin;
	 box->xmin = box->xmax;
	 box->xmax = end.x;
      }
      cpt->x = cur.x;
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_LEFT( meta_font, attrs->align, box, cpt, align_pt)
      } else {	/* No valid chars. */
	 box->xmin = box->xmax = box->ymin = box->ymax = 0.0;
	 cpt->x = cpt->y = align_pt->x = align_pt->y = 0.0;
      }
   return cnt;
}




static Xgl_sgn32
box_path_right(char		*str,
	       Xgl_Att_stext	*attrs,
	       Xgl_Meta_font	*meta_font,
	       Xgl_bounds_f2d	*box,
	       Xgl_pt_f2d	*align_pt,
	       Xgl_pt_f2d	*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		cur, end, temp;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   box->xmax = 0.0;
   box->xmin = 0.0;
   cur.x = 0.0;
   end.x = 0.0;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    end.x = cur.x + char_data->right * exp;
	    if ( cur.x > box->xmax )
	       box->xmax = cur.x;
	    if ( cur.x < box->xmin )
	       box->xmin = cur.x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cur.x = end.x + sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE(str,attrs->rend.font,char_data);
	 if ( char_data) {
	    end.x = cur.x + char_data->right * exp;
	    if ( cur.x > box->xmax )
	       box->xmax = cur.x;
	    if ( cur.x < box->xmin )
	       box->xmin = cur.x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cur.x = end.x + sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0 ) {
      if (box->xmin > box->xmax) {
	 temp.x = box->xmax;
	 box->xmax = box->xmin;
	 box->xmin = temp.x;
      }
      cpt->x = cur.x;
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_RIGHT( meta_font, attrs->align, box, cpt, align_pt)
      } else {	/* No valid chars. */
	 box->xmin = box->xmax = box->ymin = box->ymax = 0.0;
	 cpt->x = cpt->y = align_pt->x = align_pt->y = 0.0;
      }
   return cnt;
}




static Xgl_sgn32
multi_box_path_up(char		*str,
		  Xgl_Att_stext		*attrs,
		  Xgl_Meta_font		*meta_font,
		  Xgl_bounds_f2d	*box,
		  Xgl_pt_f2d		*align_pt,
		  Xgl_pt_f2d		*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		end, temp;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    end.y = cpt->y + (meta_font->top - meta_font->bottom);
	    if ( cpt->y > box->ymax )
	       box->ymax = cpt->y;
	    if ( cpt->y < box->ymin )
	       box->ymin = cpt->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cpt->y = end.y + sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while(*str) {
	 MULTI_EUC_DECODE(str,attrs->rend.font[0],char_data);
	 if ( char_data) {
	    end.y = cpt->y + (meta_font->top - meta_font->bottom);
	    if ( cpt->y > box->ymax )
	       box->ymax = cpt->y;
	    if ( cpt->y < box->ymin )
	       box->ymin = cpt->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cpt->y = end.y + sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->ymin > box->ymax) {
	 temp.y = box->ymax;
	 box->ymax = box->ymin + meta_font->bottom;
	 box->ymin = temp.y + meta_font->bottom;
      } else {
	 box->ymin = meta_font->bottom;
	 box->ymax += meta_font->bottom;
      }
      box->xmax = meta_font->width * 0.5 * exp ;
      box->xmin = - box->xmax;
      ALIGN_PT_PATH_UP( meta_font, attrs->align, box, cpt, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_box_path_down(char		*str,
		    Xgl_Att_stext	*attrs,
		    Xgl_Meta_font	*meta_font,
		    Xgl_bounds_f2d	*box,
		    Xgl_pt_f2d	*align_pt,
		    Xgl_pt_f2d	*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		end, temp;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    end.y = cpt->y - (meta_font->top - meta_font->bottom);
	    if ( cpt->y > box->ymax )
	       box->ymax = cpt->y;
	    if ( cpt->y < box->ymin )
	       box->ymin = cpt->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cpt->y = end.y - sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 MULTI_EUC_DECODE(str,attrs->rend.font[0],char_data);
	 if ( char_data) {
	    end.y = cpt->y - (meta_font->top - meta_font->bottom);
	    if ( cpt->y > box->ymax )
	       box->ymax = cpt->y;
	    if ( cpt->y < box->ymin )
	       box->ymin = cpt->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cpt->y = end.y - sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->ymax < box->ymin) {
	 temp.y = box->ymax;
	 box->ymax = box->ymin;
	 box->ymin = temp.y;
      } else {
	 box->ymin += meta_font->top;
	 box->ymax = meta_font->top;
      }
      box->xmax = meta_font->width * 0.5 * exp ;
      box->xmin = - box->xmax;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_DOWN( meta_font, attrs->align, box, cpt, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_box_path_left(char		*str,
		    Xgl_Att_stext	*attrs,
		    Xgl_Meta_font	*meta_font,
		    Xgl_bounds_f2d	*box,
		    Xgl_pt_f2d	*align_pt,
		    Xgl_pt_f2d	*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		end;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    end.x = cpt->x - char_data->right * exp;
	    if ( cpt->x > box->xmax )
	       box->xmax = cpt->x;
	    if ( cpt->x < box->xmin )
	       box->xmin = cpt->x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cpt->x = end.x - sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 MULTI_EUC_DECODE(str,attrs->rend.font[0],char_data);
	 if ( char_data) {
	    end.x = cpt->x - char_data->right * exp;
	    if ( cpt->x > box->xmax )
	       box->xmax = cpt->x;
	    if ( cpt->x < box->xmin )
	       box->xmin = cpt->x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cpt->x = end.x - sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0) {
      if (box->xmax < box->xmin) {
	 end.x = box->xmin;
	 box->xmin = box->xmax;
	 box->xmax = end.x;
      }
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_LEFT( meta_font, attrs->align, box, cpt, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_box_path_right(char		*str,
		     Xgl_Att_stext	*attrs,
		     Xgl_Meta_font	*meta_font,
		     Xgl_bounds_f2d	*box,
		     Xgl_pt_f2d		*align_pt,
		     Xgl_pt_f2d		*cpt)
{
   register Xgl_sfont_ch	*char_data;
   register float	sp, exp;	/* space, and expansion */
   register Xgl_sgn32	cnt = 0;
   Xgl_pt_f2d		end, temp;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    end.x = cpt->x + char_data->right * exp;
	    if ( cpt->x > box->xmax )
	       box->xmax = cpt->x;
	    if ( cpt->x < box->xmin )
	       box->xmin = cpt->x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cpt->x = end.x + sp;
	    ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 MULTI_EUC_DECODE(str,attrs->rend.font[0],char_data);
	 if ( char_data) {
	    end.x = cpt->x + char_data->right * exp;
	    if ( cpt->x > box->xmax )
	       box->xmax = cpt->x;
	    if ( cpt->x < box->xmin )
	       box->xmin = cpt->x;
	    if ( end.x > box->xmax )
	       box->xmax = end.x;
	    if ( end.x < box->xmin )
	       box->xmin = end.x;
	    cpt->x = end.x + sp;
	    ++cnt;
	 }
	 ++str;
      }
   }
   
   if (cnt > 0 ) {
      if (box->xmin > box->xmax) {
	 temp.x = box->xmax;
	 box->xmax = box->xmin;
	 box->xmin = temp.x;
      }
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      /* Place the concatenation point correctly w.r.t the text extent. */
      ALIGN_PT_PATH_RIGHT( meta_font, attrs->align, box, cpt, align_pt)
      }
   return cnt;
}


static Xgl_sgn32
xgl_tx_extent(char		*str,
	      Xgl_Att_stext	*attrs,
	      Xgl_bounds_f2d	*box,
	      Xgl_pt_f2d	*align,
	      Xgl_pt_f2d	*cpt)
{
   Xgl_sgn32		count;
   Xgl_Meta_font		meta_font_place;
   Xgl_Meta_font		*meta_font = &meta_font_place;
   
   TRACE("xgl_tx_extent()");
   /* TODO: Generate an implementation warning if a font
    * can't be loaded.  Use font 1 in that case, just as
    * would be done at traversal, but return the warning also.
    */
   
   meta_font->top = -infinity();
   meta_font->bottom = infinity();
   meta_font->width = 0.0;
   tx_font_data_use( attrs->rend.font[0], meta_font);
   tx_font_data_use( attrs->rend.font[1], meta_font);
   tx_font_data_use( attrs->rend.font[2], meta_font);
   tx_font_data_use( attrs->rend.font[3], meta_font);
   
   
   switch ( attrs->path) {
    case XGL_STEXT_PATH_RIGHT:
      count = box_path_right(str, attrs, meta_font,
			     box, align, cpt);
      break;
    case XGL_STEXT_PATH_LEFT:
      count = box_path_left(str, attrs, meta_font,
			    box, align, cpt);
      break;
    case XGL_STEXT_PATH_UP:
      count = box_path_up(str, attrs, meta_font,
			  box, align, cpt);
      break;
    case XGL_STEXT_PATH_DOWN:
      count = box_path_down(str, attrs, meta_font,
			    box, align, cpt);
      break;
   }
   return count;
}


static Xgl_sgn32
xgl_tx_multi_extent(char	    *str,
		    Xgl_Att_stext   *attrs,
		    Xgl_bounds_f2d  *box,
		    Xgl_pt_f2d	    *align,
		    Xgl_pt_f2d	    *cpt)
{
   Xgl_sgn32		count;
   Xgl_Meta_font		meta_font_place;
   Xgl_Meta_font		*meta_font = &meta_font_place;
   
   TRACE("xgl_tx_multi_extent()");
   /* TODO: Generate an implementation warning if a font
    * can't be loaded.  Use font 1 in that case, just as
    * would be done at traversal, but return the warning also.
    */
   
   meta_font->top = -infinity();
   meta_font->bottom = infinity();
   meta_font->width = 0.0;
   tx_font_data_use( attrs->rend.font[0], meta_font);
   
   switch ( attrs->path) {
    case XGL_STEXT_PATH_RIGHT:
      count = multi_box_path_right(str, attrs, meta_font,
				   box, align, cpt);
      break;
    case XGL_STEXT_PATH_LEFT:
      count = multi_box_path_left(str, attrs, meta_font,
				  box, align, cpt);
      break;
    case XGL_STEXT_PATH_UP:
      count = multi_box_path_up(str, attrs, meta_font,
				box, align, cpt);
      break;
    case XGL_STEXT_PATH_DOWN:
      count = multi_box_path_down(str, attrs, meta_font,
				  box, align, cpt);
      break;
   }
   return count;
}


/****
 *
 * Name: 	xgli_ctx_2d_stroke_text_extent
 * Synopsis:	Determines extent of 2d stroke text.
 *
 ****/
void
xgli_ctx_2d_stroke_text_extent(XglContext *ctx,
			       void		*txt_str,
			       Xgl_bounds_f2d 	*rect,
			       Xgl_pt_f2d	*catpt)
{
   XglSfont 	*sfont_obj;
   void			draw_box(), draw_paths();
   Xgl_sgn32		count;
   Xgl_bounds_f2d	box;
   Xgl_pt_f2d		align, cpt;
   Xgl_stextobj		tobj;
   Xgl_Att_stext		attrs;
   //   Xgl_obj_type		obj_type;
   float			ht_scale;
   Xgl_pt_f2d UpVec;
   XglSysState *  sys_state = ctx->getSysState();
   
   TRACE("xgli_ctx_2d_stroke_text_extent");
   if (sys_state->getErrorDetection()) {
      if (!ctx) {
	 XGLI_DI_ERROR(sys_state, "di-106", XGL_2D_CTX, NULL, NULL);
	 return;
      }
      if (!txt_str) {
	 XGLI_DI_ERROR(sys_state, "di-138", XGL_2D_CTX, NULL, NULL);
	 return;
      }
      if (!rect) {
	 XGLI_DI_ERROR(sys_state, "di-143", XGL_2D_CTX, NULL, NULL);
	 return;
      }
      if (!catpt) {
	 XGLI_DI_ERROR(sys_state, "di-144", XGL_2D_CTX, NULL, NULL);
	 return;
      }
   }
   
   tobj.data.pt.x = 0.0;
   tobj.data.pt.y = 0.0;
   tobj.data.pt.z = 0.0;
   tobj.cache.paths = NULL;
   
   attrs.type           = ctx->getStextCharEncoding();
   attrs.rend.precision = ctx->getStextPrecision();
   attrs.rend.exp       = ctx->getStextCharExpansionFactor();
   attrs.rend.space     = ctx->getStextCharSpacing();
   attrs.height         = ctx->getStextCharHeight();
   UpVec                = ctx->getStextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y;
   attrs.slant_angle    = ctx->getStextCharSlantAngle();
   attrs.path           = ctx->getStextPath(); // prob wrong
   attrs.align.hor      = ctx->getStextAlignHoriz();
   attrs.align.ver      = ctx->getStextAlignVert();
   attrs.orient         = ctx->getVdcOrientation();
   
   count = 0;
   if (!(attrs.type & XGL_MULTI_STR)) {
      char	*str;
      
      str = (char *)txt_str;
      tobj.data.string = str;
      tobj.data.length = strlen(str);
      if (!tobj.data.length)
	 return;
      
      if (!(attrs.type & XGL_CHAR_ISO)) {
	 /*
	  * EUC encoded text
	  */
	 if (xgli_check_charsets(ctx->getSfont0(),
				  ctx->getSfont1(),
				  ctx->getSfont2(),
				  ctx->getSfont3(),
				  &attrs)) {
	    count = xgl_tx_extent(str, &attrs, &box, &align, &cpt);
	 }
      } else {
	 /*
	  * Single string, ISO encoded text
	  */
	 if (xgli_check_font(ctx->getSfont0(), &attrs)) {
	    count = xgl_tx_extent(str, &attrs, &box, &align, &cpt);
	 }
      }
   } else {
      /*
       * Multi string, EUC/ISO-encoded text
       */
      register Xgl_mono_text_list	*mono_text;
      register Xgl_mono_text	*mono_txt;
      register char		*str;
      register Xgl_usgn32		num_txt, i;
      
      mono_text = (Xgl_mono_text_list *)txt_str;
      if (num_txt = mono_text->mono_num) {
	 box.xmin = 0.0;
	 box.xmax = 0.0;
	 box.ymin = 0.0;
	 box.ymax = 0.0;
	 cpt.x = 0.0;
	 cpt.y = 0.0;
	 mono_txt  = mono_text->mono_list;
	 for (i = 0; i < num_txt; i++, mono_txt++) {
	    sfont_obj = (XglSfont *)mono_txt->font_obj;
	    str       = mono_txt->text;
	    /*
	     * check the font
	     */
	    if (xgli_check_font(sfont_obj, &attrs)) // wrong?
	    { 
	       tobj.data.string = str;
	       if (tobj.data.length = strlen(str)) 
	       {
		  count += xgl_tx_multi_extent(str, &attrs, &box, &align,&cpt);
	       }
	    }
	 }
      }
   }
   ht_scale = attrs.height / XGL_HEIGHT;
   /*
    * We don't want the up vector applied to the text extent so just
    * apply the alignment and scaling.
    */
   if (count > 0) {
      rect->xmin = ht_scale * (box.xmin - align.x); 
      rect->ymin = ht_scale * (box.ymin - align.y); 
      rect->xmax = ht_scale * (box.xmax - align.x); 
      rect->ymax = ht_scale * (box.ymax - align.y); 
      catpt->x   = ht_scale * (cpt.x - align.x);
      catpt->y   = ht_scale * (cpt.y - align.y);
   }
}



/****
 *
 * Name: 	xgli_ctx_3d_stroke_text_extent
 * Synopsis:	Determines extent of 3D stroke text.
 *
 ****/
void
xgli_ctx_3d_stroke_text_extent(XglContext	*ctx,
			       void		*txt_str,
			       Xgl_bounds_f2d 	*rect,
			       Xgl_pt_f2d	*catpt)
{
   XglSfont		*sfont_obj;
   void			draw_box(), draw_paths();
   Xgl_sgn32		count;
   Xgl_bounds_f2d	box;
   Xgl_pt_f2d		align, cpt;
   Xgl_stextobj		tobj;
   Xgl_Att_stext	attrs;
   float		ht_scale;
   Xgl_pt_f2d           UpVec;
   XglSysState *  sys_state = ctx->getSysState();

   TRACE("xgli_ctx_3d_stroke_text_extent()");   
   if (sys_state->getErrorDetection()) {
      if (!ctx) {
	 XGLI_DI_ERROR(sys_state, "di-106", XGL_3D_CTX, NULL, NULL);
	 return;
      }
      if (!txt_str) {
	 XGLI_DI_ERROR(sys_state, "di-138", XGL_3D_CTX, NULL, NULL);
	 return;
      }
      if (!rect) {
	 XGLI_DI_ERROR(sys_state, "di-143", XGL_3D_CTX, NULL, NULL);
	 return;
      }
      if (!catpt) {
	 XGLI_DI_ERROR(sys_state, "di-144", XGL_3D_CTX, NULL, NULL);
	 return;
      }
   }

   tobj.data.pt.x   = 0.0;
   tobj.data.pt.y   = 0.0;
   tobj.data.pt.z   = 0.0;
   tobj.cache.paths = NULL;
   
   attrs.type           = ctx->getStextCharEncoding();
   attrs.rend.precision = ctx->getStextPrecision();
   attrs.rend.exp       = ctx->getStextCharExpansionFactor();
   attrs.rend.space     = ctx->getStextCharSpacing();
   attrs.height         = ctx->getStextCharHeight();
   UpVec                = ctx->getStextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y;
   attrs.slant_angle    = ctx->getStextCharSlantAngle();
   attrs.path           = ctx->getStextPath(); // prob wrong
   attrs.align.hor      = ctx->getStextAlignHoriz();
   attrs.align.ver      = ctx->getStextAlignVert();
   attrs.orient         = ctx->getVdcOrientation();


   
   count = 0;
   if (!(attrs.type & XGL_MULTI_STR)) {
      char	*str;
      
      str = (char *)txt_str;
      tobj.data.string = str;
      tobj.data.length = strlen(str);
      if (!tobj.data.length)
	 return;
      
      if (!(attrs.type & XGL_CHAR_ISO)) {
	 /*
	  * single string, EUC encoded text
	  */
	 if (xgli_check_charsets(ctx->getSfont0(),
				  ctx->getSfont1(),
				  ctx->getSfont2(),
				  ctx->getSfont3(),
				  &attrs)) {
	    count = xgl_tx_extent(str, &attrs, &box, &align, &cpt);
	 }
      } else {
	 /*
	  * single string, ISO encoded text
	  */
	 if (xgli_check_font(ctx->getSfont0(), &attrs)) {
	    count = xgl_tx_extent(str, &attrs, &box, &align, &cpt);
	 }
      }
   } else {
      /*
       * Multi string, EUC/ISO-encoded text
       */
      register Xgl_mono_text_list *mono_text;
      register Xgl_mono_text	  *mono_txt;
      register char		  *str;
      register Xgl_usgn32	  num_txt, i;
      
      mono_text = (Xgl_mono_text_list *)txt_str;
      if (num_txt = mono_text->mono_num) {
	 box.xmin = 0.0;
	 box.xmax = 0.0;
	 box.ymin = 0.0;
	 box.ymax = 0.0;
	 cpt.x = 0.0;
	 cpt.y = 0.0;
	 mono_txt  = mono_text->mono_list;
	 for (i = 0; i < num_txt; i++, mono_txt++) {
	    sfont_obj = (XglSfont *)mono_txt->font_obj;
	    str       = mono_txt->text;
	    /*
	     * check the font
	     */
	    if (xgli_check_font(sfont_obj, &attrs)) // wrong?
	    {  
	       tobj.data.string = str;
	       if (tobj.data.length = strlen(str)) {
		  count += xgl_tx_multi_extent(str, &attrs, &box, &align,&cpt);
	       }
	    }
	 }
      }
   }

   ht_scale = attrs.height / XGL_HEIGHT;
   /*
    * We don't want the up vector applied to the text extent so just
    * apply the alignment and scaling.
    */
   if (count > 0) {
      rect->xmin = ht_scale * (box.xmin - align.x); 
      rect->ymin = ht_scale * (box.ymin - align.y); 
      rect->xmax = ht_scale * (box.xmax - align.x); 
      rect->ymax = ht_scale * (box.ymax - align.y); 
      catpt->x   = ht_scale * (cpt.x - align.x);
      catpt->y   = ht_scale * (cpt.y - align.y);
   }
}


static Xgl_sgn32
path_up(char		*str,
	Xgl_Att_stext		*attrs,
	Xgl_Meta_font		*meta_font,
	Xgl_Text_path	*paths,
	Xgl_pt_f2d		*align_pt,
	Xgl_pt_f2d		*cpt)
{
   Xgl_bounds_f2d		extent_box;
   
   register Xgl_sfont_ch		*char_data;
   register Xgl_bounds_f2d	*box = &extent_box;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   register float		dx, dy;
   Xgl_pt_f2d			cur, end, temp;
   
   exp = attrs->rend.exp / 2.0;
   sp  = attrs->rend.space * XGL_HEIGHT;
   
   box->xmax    = 0.0;
   box->ymax    = 0.0;
   box->ymin    = 0.0;
   cur.x = 0.0;
   cur.y = 0.0;
   end.x = 0.0;
   end.y = 0.0;
   
   
   dy = meta_font->top - meta_font->bottom;
   dx = - (float) (tan(attrs->slant_angle));
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= -char_data->right * exp;
	    end.x = cur.x + dy * dx;
	    end.y = cur.y + dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.x = end.x + sp * dx;
	    cur.y = end.y + sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= -char_data->right * exp;
	    end.x = cur.x + dy * dx;
	    end.y = cur.y + dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.x = end.x + sp * dx;
	    cur.y = end.y + sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   
   paths->path = NULL;
   if (cnt > 0) {
      if (box->ymin > box->ymax) {
	 temp.y = box->ymax;
	 box->ymax = box->ymin + meta_font->bottom;
	 box->ymin = temp.y + meta_font->bottom;
      } else {
	 box->ymin = meta_font->bottom;
	 box->ymax += meta_font->bottom;
      }
      box->xmax = box->xmax * exp ;
      box->xmin = -box->xmax;
      ALIGN_PT_PATH_UP(meta_font, attrs->align, box, &cur, align_pt)
      }
   cpt->x = cur.x;
   cpt->y = cur.y; 
   return cnt;
}

static Xgl_sgn32
path_down(char		*str,
	  Xgl_Att_stext	*attrs,
	  Xgl_Meta_font	*meta_font,
	  Xgl_Text_path	*paths,
	  Xgl_pt_f2d	*align_pt,
	  Xgl_pt_f2d	*cpt)
{
   Xgl_bounds_f2d	extent_box;
   
   register Xgl_sfont_ch		*char_data;
   register Xgl_bounds_f2d	*box = &extent_box;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   register float		dx, dy;
   Xgl_pt_f2d			cur, end, temp;
   
   exp = attrs->rend.exp / 2.0;
   sp  = attrs->rend.space * XGL_HEIGHT;
   box->xmax = 0.0;
   box->ymax = 0.0;
   box->ymin = 0.0;
   cur.x = 0.0;
   cur.y = 0.0;
   end.x = 0.0;
   end.y = 0.0;
   
   dy = meta_font->top - meta_font->bottom;
   dx = - (float) (tan(attrs->slant_angle));
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= -char_data->right * exp;
	    end.x = cur.x - dy * dx;
	    end.y = cur.y - dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.x = end.x - sp * dx;
	    cur.y = end.y - sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= -char_data->right * exp;
	    end.x = cur.x - dy * dx;
	    end.y = cur.y - dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur.y > box->ymax )
	       box->ymax = cur.y;
	    if ( cur.y < box->ymin )
	       box->ymin = cur.y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur.x = end.x - sp * dx;
	    cur.y = end.y - sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   paths->path = NULL;
   if (cnt > 0) {
      if (box->ymax < box->ymin) {
	 temp.y = box->ymin;
	 box->ymin = box->ymax + meta_font->top;
	 box->ymax = temp.y + meta_font->top;
      } else {
	 box->ymin += meta_font->top;
	 box->ymax = meta_font->top;
      }
      box->xmax = meta_font->width * exp;
      box->xmin = -box->xmax;
      ALIGN_PT_PATH_DOWN( meta_font, attrs->align, box, &cur, align_pt)
      }
   cpt->x = cur.x;
   cpt->y = cur.y; 
   return cnt;
}

static Xgl_sgn32
path_left(char		*str,
	  Xgl_Att_stext		*attrs,
	  Xgl_Meta_font		*meta_font,
	  Xgl_Text_path	*paths,
	  Xgl_pt_f2d		*align_pt,
	  Xgl_pt_f2d		*cpt)
{
   Xgl_bounds_f2d	extent_box;
   
   register Xgl_sfont_ch		*char_data;
   register Xgl_bounds_f2d	*box = &extent_box;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   Xgl_pt_f2d			cur;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   cur.x = 0.0;
   cur.y = 0.0;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 SINGLE_ISO_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x -= char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    cur.x -= char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x -= sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   paths->path = NULL;
   
   if ( cnt > 0 ) {
      box->xmin = (cur.x + sp);
      box->xmax = 0.0;
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      ALIGN_PT_PATH_LEFT( meta_font, attrs->align, box, &cur, align_pt)
      }
   cpt->x = cur.x;
   cpt->y = cur.y;
   return cnt;
}

static Xgl_sgn32
path_right(char		*str,
	   Xgl_Att_stext		*attrs,
	   Xgl_Meta_font		*meta_font,
	   Xgl_Text_path	*paths,
	   Xgl_pt_f2d		*align_pt,
	   Xgl_pt_f2d		*cpt)
{
   Xgl_bounds_f2d		extent_box;
   
   register Xgl_sfont_ch		*char_data;
   register Xgl_bounds_f2d	*box = &extent_box;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   Xgl_pt_f2d			cur;
   char c;

   TRACE("path_right()");
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT ;
   
   cur.x = 0.0;
   cur.y = 0.0;
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 c = *str;
	 if((unsigned char)c>(attrs->rend.font[0]->font->num_ch)) { 
	    char_data = attrs->rend.font[0]->font->
	      ch_data[attrs->rend.font[0]->font->default_char];
	 }  else  {
	    char_data = attrs->rend.font[0]->font->ch_data[(unsigned char)c];
	 }
	 
	 if ( char_data)  {
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x += (char_data->right * exp + sp);
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 SINGLE_EUC_DECODE( str, attrs->rend.font, char_data);
	 if ( char_data) {
	    paths->path = &char_data->strokes;
	    paths->trans = cur;
	    cur.x += (char_data->right * exp + sp);
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   
   paths->path = NULL;
   if ( cnt > 0 ) {
      box->xmin = 0.0;
      box->xmax = (cur.x - sp);
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      ALIGN_PT_PATH_RIGHT( meta_font, attrs->align, box, &cur, align_pt)
      }
   cpt->x = cur.x;
   cpt->y = cur.y; 
   return cnt;
}

static Xgl_sgn32
multi_path_up(char		*str,
	      Xgl_Att_stext		*attrs,
	      Xgl_Meta_font		*meta_font,
	      Xgl_Text_path	*paths,
	      Xgl_pt_f2d		*align_pt,
	      Xgl_bounds_f2d		*box,
	      Xgl_pt_f2d		*cur)
{
   register Xgl_sfont_ch		*char_data;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   register float		dx, dy;
   Xgl_pt_f2d			end;
   
   exp = attrs->rend.exp / 2.0;
   sp  = attrs->rend.space * XGL_HEIGHT;
   
   dy = meta_font->top - meta_font->bottom;
   dx = - (float) (tan(attrs->slant_angle));
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    cur->x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= -char_data->right * exp;
	    end.x = cur->x + dy * dx;
	    end.y = cur->y + dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur->y > box->ymax )
	       box->ymax = cur->y;
	    if ( cur->y < box->ymin )
	       box->ymin = cur->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur->x = end.x + sp * dx;
	    cur->y = end.y + sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 MULTI_EUC_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    cur->x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= -char_data->right * exp;
	    end.x = cur->x + dy * dx;
	    end.y = cur->y + dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur->y > box->ymax )
	       box->ymax = cur->y;
	    if ( cur->y < box->ymin )
	       box->ymin = cur->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur->x = end.x + sp * dx;
	    cur->y = end.y + sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   
   paths->path = NULL;
   if (cnt > 0) {
      if (box->ymin > box->ymax) {
	 end.y = box->ymax;
	 box->ymax = box->ymin + meta_font->bottom;
	 box->ymin = end.y + meta_font->bottom;
      } else {
	 box->ymin = meta_font->bottom;
	 box->ymax += meta_font->bottom;
      }
      box->xmax = box->xmax * exp ;
      box->xmin = -box->xmax;
      ALIGN_PT_PATH_UP(meta_font, attrs->align, box, &end, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_path_down(char		*str,
		Xgl_Att_stext	*attrs,
		Xgl_Meta_font	*meta_font,
		Xgl_Text_path	*paths,
		Xgl_pt_f2d	*align_pt,
		Xgl_bounds_f2d	*box,
		Xgl_pt_f2d	*cur)
{
   register Xgl_sfont_ch		*char_data;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   register float		dx, dy;
   Xgl_pt_f2d			end;
   
   exp = attrs->rend.exp / 2.0;
   sp  = attrs->rend.space * XGL_HEIGHT;
   
   dy = meta_font->top - meta_font->bottom;
   dx = - (float) (tan(attrs->slant_angle));
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    cur->x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= -char_data->right * exp;
	    end.x = cur->x - dy * dx;
	    end.y = cur->y - dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur->y > box->ymax )
	       box->ymax = cur->y;
	    if ( cur->y < box->ymin )
	       box->ymin = cur->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur->x = end.x - sp * dx;
	    cur->y = end.y - sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while( *str) {
	 MULTI_EUC_DECODE(str, attrs->rend.font[0], char_data);
	 if (char_data) {
	    cur->x += -char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= -char_data->right * exp;
	    end.x = cur->x - dy * dx;
	    end.y = cur->y - dy;
	    if ( char_data->right > box->xmax)
	       box->xmax = char_data->right;
	    if ( cur->y > box->ymax )
	       box->ymax = cur->y;
	    if ( cur->y < box->ymin )
	       box->ymin = cur->y;
	    if ( end.y > box->ymax )
	       box->ymax = end.y;
	    if ( end.y < box->ymin )
	       box->ymin = end.y;
	    cur->x = end.x - sp * dx;
	    cur->y = end.y - sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   
   paths->path = NULL;
   if (cnt > 0) {
      if (box->ymax < box->ymin) {
	 end.y = box->ymin;
	 box->ymin = box->ymax + meta_font->top;
	 box->ymax = end.y + meta_font->top;
      } else {
	 box->ymin += meta_font->top;
	 box->ymax = meta_font->top;
      }
      box->xmax = meta_font->width * exp;
      box->xmin = -box->xmax;
      ALIGN_PT_PATH_DOWN(meta_font, attrs->align, box, &end, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_path_left(char		*str,
		Xgl_Att_stext		*attrs,
		Xgl_Meta_font		*meta_font,
		Xgl_Text_path	*paths,
		Xgl_pt_f2d		*align_pt,
		Xgl_bounds_f2d		*box,
		Xgl_pt_f2d		*cur)
{
   register Xgl_sfont_ch		*char_data;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   Xgl_pt_f2d			end;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    cur->x -= char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while(*str) {
	 MULTI_EUC_DECODE(str, attrs->rend.font[0], char_data);
	 if (char_data) {
	    cur->x -= char_data->right * exp;
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x -= sp;
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   paths->path = NULL;
   
   if (cnt > 0) {
      box->xmin = (cur->x + sp);
      box->xmax = 0.0;
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      ALIGN_PT_PATH_LEFT( meta_font, attrs->align, box, &end, align_pt)
      }
   return cnt;
}

static Xgl_sgn32
multi_path_right(char		*str,
		 Xgl_Att_stext	*attrs,
		 Xgl_Meta_font	*meta_font,
		 Xgl_Text_path	*paths,
		 Xgl_pt_f2d	*align_pt,
		 Xgl_bounds_f2d	*box,
		 Xgl_pt_f2d	*cur)
{
   register Xgl_sfont_ch		*char_data;
   register float		sp, exp;	/* space, and expansion */
   register Xgl_sgn32		cnt = 0;
   Xgl_pt_f2d			end;
   
   exp = attrs->rend.exp;
   sp = attrs->rend.space * XGL_HEIGHT ;
   
   if (attrs->type & XGL_CHAR_ISO) {
      while( *str) {
	 MULTI_ISO_DECODE(str, attrs->rend.font[0], char_data);
	 if ( char_data) {
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x += (char_data->right * exp + sp);
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   } else {
      while(*str) {
	 MULTI_EUC_DECODE(str, attrs->rend.font[0], char_data);
	 if (char_data) {
	    paths->path = &char_data->strokes;
	    paths->trans = *cur;
	    cur->x += (char_data->right * exp + sp);
	    ++paths; ++cnt;
	 }
	 ++str;
      }
   }
   paths->path = NULL;
   
   if (cnt > 0) {
      box->xmin = 0.0;
      box->xmax = (cur->x - sp);
      box->ymin = meta_font->bottom;
      box->ymax = meta_font->top;
      ALIGN_PT_PATH_RIGHT( meta_font, attrs->align, box, &end, align_pt)
      }
   return cnt;
}

static void
text_xform(Xgl_pt_f3d		*pos,
	   Xgl_Att_stext	*attrs,
	   Xgl_pt_f2d		*align,
	   Xgl_matrix_f3d	xf)
{
   float			inv_mag;
   register Xgl_pt_f2d	*vup = &attrs->up_vec;
   register float	ch, sh;
   register float	tan_slan, slant_ang;
   /*
    * Ok, some explanations on this weird code...
    *
    * We compute here the matrix to build the polylines of the text.
    *
    * The matrix is:
    *
    *  (1 0 px) (ch -sh 0) (1 0 0 ) (1 0 -ax) (1 t 0)
    *  (1 0 py) (sh  ch 0) (0 K 0 ) (0 1 -ay) (0 1 0)
    *  (1 0  1) (0   0  1) (0 0 1 ) (0 0  1 ) (0 0 1)
    *
    * with: px, py : the position of the text.
    *       ax, ay : the alignment for the text.
    *       ch, sh : cosine & sine of the angle of rotation. If the orientation
    *                of the device is Y_UP, they represent the cosine and sine
    *                of the oposit angle of rotation.
    *       K      : +1 if Y_UP, -1 if Y_DOWN.
    *       t      : the tangent of the inclination angle.
    */
   
   inv_mag  = attrs->height / XGL_HEIGHT / sqrt( vup->x*vup->x + vup->y*vup->y);
   ch = vup->y * inv_mag;
   if (attrs->orient == XGL_Y_UP_Z_TOWARD) {
      sh = -vup->x * inv_mag;
   } else {
      sh = vup->x * inv_mag;
   }
   slant_ang = attrs->slant_angle;
   tan_slan = (float)(tan(slant_ang));
   
   xf[0][2] = xf[1][2]
      = xf[2][0] = xf[2][1] = xf[2][3]
	 = xf[3][0] = xf[3][1] = xf[3][2] = 0.0;
   xf[2][2] = xf[3][3] = 1.0;
   
   xf[0][0] = ch;
   xf[1][0] = sh;
   
   if (attrs->orient == XGL_Y_UP_Z_TOWARD) {
      xf[0][1] = ch * tan_slan - sh;
      xf[1][1] = sh * tan_slan + ch;
      xf[0][3] = pos->x - ch * align->x + sh * align->y;
      xf[1][3] = pos->y - ch * align->y - sh * align->x;
   } else {
      xf[0][1] = ch * tan_slan + sh;
      xf[1][1] = sh * tan_slan - ch;
      xf[0][3] = pos->x - ch * align->x - sh * align->y;
      xf[1][3] = pos->y + ch * align->y - sh * align->x;
   }
}

static void
text3_xform(Xgl_pt_f3d		*pos,
	    Xgl_pt_f3d	*u,
	    Xgl_pt_f3d	*v,
	    Xgl_Att_stext		*attrs,
	    Xgl_pt_f2d		*align,
	    Xgl_matrix_f3d	xf)
{
   float			inv_mag;
   Xgl_pt_f2d		*vup = &attrs->up_vec;
   Xgl_pt_f3d		e_one, e_two, e_three;
   register float	ch, sh;
   register Xgl_pt_f3d	*e3 = &e_three, *e2 = &e_two, *e1 = &e_one;
   register float	tan_slan, slant_ang;
   
   inv_mag  = attrs->height / XGL_HEIGHT / sqrt( vup->x*vup->x + vup->y*vup->y);
   ch = vup->y * inv_mag;
   sh = -vup->x * inv_mag;
   slant_ang = attrs->slant_angle;
   tan_slan = (float)(tan(slant_ang));
   
   xf[3][0] = xf[3][1] = xf[3][2] = 0.0;
   xf[3][3] = 1.0;
   
   e3->x = u->y * v->z - u->z * v->y;
   e3->y = u->z * v->x - u->x * v->z;
   e3->z = u->x * v->y - u->y * v->x;
   inv_mag = (float)sqrt(e3->x * e3->x + e3->y * e3->y + e3->z * e3->z);
   
   /* See if the direction is valid or if we can get by with a 2D transform.
    */
   if ( XGL_ZERO_MAG( inv_mag) ) {
      xf[0][2] = xf[1][2] = xf[2][0] = xf[2][1] = 0.0;
      
      if (attrs->orient != XGL_Y_UP_Z_TOWARD) {
	 sh = -sh;
      }
      
      xf[0][0] = ch;
      xf[1][0] = sh;
      
      if (attrs->orient == XGL_Y_UP_Z_TOWARD) {
	 xf[0][1] = ch * tan_slan - sh;
	 xf[1][1] = sh * tan_slan + ch;
	 xf[0][3] = pos->x - ch * align->x + sh * align->y;
	 xf[1][3] = pos->y - ch * align->y - sh * align->x;
      } else {
	 xf[0][1] = ch * tan_slan + sh;
	 xf[1][1] = sh * tan_slan - ch;
	 xf[0][3] = pos->x - ch * align->x - sh * align->y;
	 xf[1][3] = pos->y + ch * align->y - sh * align->x;
      }
      
      xf[2][2] = 1.0;
      xf[2][3] = pos->z;
      
   } else {	/* Build a 3D transform. */
      register float a = sh * align->y - ch * align->x;
      register float b = sh * align->x + ch * align->y;
      
      inv_mag = 1.0 / inv_mag;
      e3->x *= inv_mag; e3->y *= inv_mag; e3->z *= inv_mag;
      
      inv_mag = 1.0 / (float)sqrt(u->x * u->x + u->y * u->y + u->z * u->z);
      e1->x = u->x * inv_mag;
      e1->y = u->y * inv_mag;
      e1->z = u->z * inv_mag;
      
      e2->x = e3->y * e1->z - e3->z * e1->y;
      e2->y = e3->z * e1->x - e3->x * e1->z;
      e2->z = e3->x * e1->y - e3->y * e1->x;
      inv_mag = 1.0/(float)sqrt(e2->x * e2->x+e2->y * e2->y+e2->z * e2->z);
      e2->x *= inv_mag; e2->y *= inv_mag; e2->z *= inv_mag;
      
      xf[0][0] = e1->x * ch + e2->x * sh;
      xf[0][1] = e2->x * (tan_slan * sh + ch) + e1->x * (ch * tan_slan - sh);
      xf[0][2] = e3->x;
      xf[0][3] = e1->x * a - e2->x * b + pos->x;
      
      xf[1][0] = e1->y * ch + e2->y * sh;
      xf[1][1] = e2->y * (tan_slan * sh + ch) + e1->y * (ch * tan_slan - sh);
      xf[1][2] = e3->y;
      xf[1][3] = e1->y * a - e2->y * b + pos->y;
      
      xf[2][0] = e1->z * ch + e2->z * sh;
      xf[2][1] = e2->z * (tan_slan * sh + ch) + e1->z * (ch * tan_slan - sh);
      xf[2][2] = e3->z;
      xf[2][3] = e1->z * a - e2->z * b + pos->z;
   }
}



Xgl_sgn32
xgl_tx_obj_to_path(Xgl_stextobj	 *text_obj, 
		   Xgl_stexttype eltype, 
		   Xgl_Att_stext *attrs, 
		   Xgl_pt_f2d	 *cpt)
/* Builds a path and translation vector for each character in the text
 * element, and a transform to orient and locate the entire string.
 * The path pointer of the entry after the last character path in the
 * array of paths will be NULL, i.e., the entry corresponding to the
 * null byte in the string.
 * 
 * This function returns a non-zero value if there are any paths for
 * the element.
 */
{
   Xgl_pt_f2d	align;
   Xgl_sgn32	count;
   Xgl_Meta_font	meta_font_place;
   Xgl_Meta_font	*meta_font = &meta_font_place;
   
   TRACE("xgl_tx_obj_to_path()");
   
   if ( text_obj->data.length <= 0 )
      return 0;
   
   // malloc
   if (text_obj->cache.paths)  MY_XGLI_FREE(text_obj->cache.paths); // free??
   text_obj->cache.paths 
      = (Xgl_stext_path_20 *)
      MY_MALLOC_ARRAY(Xgl_stext_path_20,(text_obj->data.length+1));
   if ( !text_obj->cache.paths ) {
       XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL); 
       return 0;
   }
   
   meta_font->top = -infinity();
   meta_font->bottom = infinity();
   meta_font->width = 0.0;
   
   tx_font_data_use(attrs->rend.font[0], meta_font);
   if (!(attrs->type & XGL_CHAR_ISO)) {
      tx_font_data_use( attrs->rend.font[1], meta_font);
      tx_font_data_use( attrs->rend.font[2], meta_font);
      tx_font_data_use( attrs->rend.font[3], meta_font);
   }
   
   
   switch ( attrs->path) {
    case XGL_STEXT_PATH_RIGHT:
      count = path_right( text_obj->data.string, attrs, meta_font, 
			 text_obj->cache.paths, &align, cpt);
      break;
    case XGL_STEXT_PATH_LEFT:
      count = path_left( text_obj->data.string, attrs, meta_font, 
			text_obj->cache.paths, &align, cpt);
      break;
    case XGL_STEXT_PATH_UP:
      count = path_up( text_obj->data.string, attrs, meta_font, 
		      text_obj->cache.paths, &align, cpt);
      break;
    case XGL_STEXT_PATH_DOWN:
      count = path_down( text_obj->data.string, attrs, meta_font, 
			text_obj->cache.paths, &align, cpt);
      break;
   }
   
   if ( count > 0 ) {
      if ( eltype == XGL_STEXT )
	 text_xform( &text_obj->data.pt, attrs, &align,
		    text_obj->cache.xform );
      else
	 text3_xform( &text_obj->data.pt, 
		     &text_obj->data.dir[0],
		     &text_obj->data.dir[1], 
		     attrs, 
		     &align, 
		     text_obj->cache.xform);
   }
   
   return count;
}


/* Builds a path and translation vector for each character in the text
 * element, and a transform to orient and locate the entire string.
 * The path pointer of the entry after the last character path in the
 * array of paths will be NULL, i.e., the entry corresponding to the
 * null byte in the string.
 * 
 * This function returns a non-zero value if there are any paths for
 * the element.
 */
Xgl_sgn32
xgl_tx_obj_to_multi_path(Xgl_stextobj	*text_obj,
			 Xgl_stext_path_20	*paths,
			 Xgl_stexttype	eltype,
			 Xgl_Att_stext	*attrs,
			 Xgl_bounds_f2d	*extent,
			 Xgl_pt_f2d	*cpt)
{
   Xgl_pt_f2d	align;
   Xgl_sgn32	count;
   Xgl_Meta_font	meta_font_place;
   Xgl_Meta_font	*meta_font = &meta_font_place;
   
   TRACE("xgl_tx_obj_to_multi_path");  
   if (text_obj->data.length <= 0)
      return 0;
   
   meta_font->top = -infinity();
   meta_font->bottom = infinity();
   meta_font->width = 0.0;
   
   tx_font_data_use( attrs->rend.font[0], meta_font);
   
   switch (attrs->path) {
    case XGL_STEXT_PATH_RIGHT:
      count = multi_path_right(text_obj->data.string, attrs, meta_font, 
			       paths, &align, extent, cpt);
      break;
    case XGL_STEXT_PATH_LEFT:
      count = multi_path_left(text_obj->data.string, attrs, meta_font, 
			      paths, &align, extent, cpt);
      break;
    case XGL_STEXT_PATH_UP:
      count = multi_path_up(text_obj->data.string, attrs, meta_font, 
			    paths, &align, extent, cpt);
      break;
    case XGL_STEXT_PATH_DOWN:
      count = multi_path_down(text_obj->data.string, attrs, meta_font, 
			      paths, &align, extent, cpt);
      break;
   }
   if (count > 0) {
      if (eltype == XGL_STEXT )
	 text_xform(&text_obj->data.pt, attrs, &align, text_obj->cache.xform);
      else
	 text3_xform(&text_obj->data.pt, 
		     &text_obj->data.dir[0],
		     &text_obj->data.dir[1], 
		     attrs, &align, 
		     text_obj->cache.xform);
   }
   return count;
}
















// really just checks to see if the font is loaded !?!

Xgl_sgn32
xgli_check_font(XglSfont *f0, Xgl_Att_stext *attrs) 
{
   char       *fname;
   
   TRACE("xgli_check_font()");
   
   attrs->rend.font[0] = NULL;
   attrs->rend.font[1] = NULL;
   attrs->rend.font[2] = NULL;
   attrs->rend.font[3] = NULL;
   
   if (!f0)
   {
      TRACE("xgli_check_font():  parameter f0 == NULL");
      // TODO   error reporting?
      return(0);
   }
   
   /*
    * Has font data been loaded?
    */
   if (!(f0->getIsFontLoaded())) { 
      TRACE("font wasn't loaded, trying to");
      // not loaded, try to load
      fname = f0->getName();
      f0->loadSfont(fname);
      /*
       * Could font be loaded?
       */
      if (!(f0->getIsFontLoaded())) {
	 XGLI_DI_ERROR((XglSysState *) NULL,"di-5", XGL_SFONT, NULL, NULL);
	 return (0);
      }
   }
   
   attrs->rend.font[0] = f0->getSfontInst();
   TRACE("xgli_check_font() success");
   
   return (1);
}









Xgl_sgn32
xgli_check_charsets(XglSfont *f0,   // returns 1 if OK, 0 if not
		    XglSfont *f1, 
		    XglSfont *f2, 
		    XglSfont *f3 , 
		    Xgl_Att_stext *attrs)
{
//   Sfont_inst    *sfont_inst;
   char          *fname;
   
   attrs->rend.font[0] = NULL;
   attrs->rend.font[1] = NULL;
   attrs->rend.font[2] = NULL;
   attrs->rend.font[3] = NULL;
   
   /* Does instance of stroke font exist? */
   if (f0) 
   {
      /* Has font data been loaded? */
      if (!(f0->getIsFontLoaded())) { 
	 fname = f0->getName();
	 f0->loadSfont( fname );
	 /* Could font be loaded? */
	 if (!(f0->getIsFontLoaded())) {
	     XGLI_DI_ERROR((XglSysState *) NULL,"di-5", XGL_SFONT, NULL, NULL);
	     return (0);
	 }
	 
      }
      attrs->rend.font[0] = f0->getSfontInst();
   }
   else 
   {
      TRACE("xgli_check_charsets:  f0 NULL\n");
      return(0);
   }
   
   if (f1) 
   {
      //XGLI_OM_GET_INST_DATA(f1, CL_STROKE_FONT, Sfont_inst *, sfont_inst);
      
      /* Has font data been loaded? */
      if (!(f1->getIsFontLoaded())) { 
	 fname = f1->getName();
	 f1->loadSfont( fname );
	 /* Could font be loaded? */
	 if (!(f1->getIsFontLoaded())) {
	    /* Cannot load font */
	     XGLI_DI_ERROR((XglSysState *) NULL,"di-5", XGL_SFONT, NULL, NULL);
	     return (0); 
	 }  
	 
      }  
      attrs->rend.font[1] = f1->getSfontInst();

   }
   else
   {
      // keep going - f1 is optional, but record that it doesn't exist
      //TRACE("xgli_check_charsets:  f1 NULL\n");
   }
   
   
   
   if (f2) 
   {
      /* Does instance of stroke font exist? */ 
      
      /* Has font data been loaded? */ 
      if (!(f2->getIsFontLoaded())) 
      {  // try to load the font 
	 fname = f2->getName();
	 f2->loadSfont( fname ); 
	 /* Could font be loaded? */ 
	 if (!(f2->getIsFontLoaded())) { 
	    /* Cannot load font */ 
	     XGLI_DI_ERROR((XglSysState *) NULL,"di-5", XGL_SFONT, NULL, NULL);
	     return (0);
	 }   
      }   
      attrs->rend.font[2] = f2->getSfontInst();
   } 
   else 
   {
      // keep going - f2 is optional, but record that it doesn't exist
      //TRACE("xgli_check_charsets:  f2 NULL\n");
   }
   
   
   if (f3) 
   {
      /* Has font data been loaded? */ 
      
      if (!(f3->getIsFontLoaded())) { 
	 fname = f3->getName();
	 f3->loadSfont( fname ); 
	 /* Could font be loaded? */ 
	 if (!(f3->getIsFontLoaded())) { 
	    /* Cannot load font */ 
	     XGLI_DI_ERROR((XglSysState *) NULL,"di-5", XGL_SFONT, NULL, NULL);
	     return (0);    
	 }   
	 
      }   
      attrs->rend.font[3] = f3->getSfontInst();
   } 
   else
   {
      // keep going - f3 is optional, but record that it doesn't exist
   }
   
   TRACE("xgli_check_charsets:  all check out OK\n");
   return (1); 
}


int
xgli_stroketext_to_mpline3d(XglContext3d* ctx, 
			   void      * txt_str,
			   Xgl_pt_f3d* spot,
			   Xgl_pt_f3d* dir, 
			   Xgli_plm    plm)  
{
   XglSfont       *sfont_obj;
   Xgl_sgn32       count;
   Xgl_pt_f2d      cpt;
   Xgl_stextobj    tobj;
   Xgl_Att_stext   attrs;
   Xgl_pt_f2d      UpVec; 
   Xgl_usgn32      status;

   tobj.cache.paths = NULL; // protection from delete tobj.cache.paths below

   attrs.type             = ctx->getStextCharEncoding();
   attrs.rend.precision   = ctx->getStextPrecision();
   attrs.rend.exp         = ctx->getStextCharExpansionFactor();
   attrs.rend.space       = ctx->getStextCharSpacing();
   attrs.height           = ctx->getStextCharHeight();
   UpVec                  = ctx->getStextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y;

   attrs.slant_angle      = ctx->getStextCharSlantAngle();
   attrs.path             = ctx->getStextPath(); // prob wrong
   attrs.align.hor        = ctx->getStextAlignHoriz();
   attrs.align.ver        = ctx->getStextAlignVert();
   attrs.orient           = ctx->getVdcOrientation();

   attrs.rend.font[0] = ctx->getSfont0()->getSfontInst();
   attrs.rend.font[1] = ctx->getSfont1()->getSfontInst();
   attrs.rend.font[2] = ctx->getSfont2()->getSfontInst();
   attrs.rend.font[3] = ctx->getSfont3()->getSfontInst();
   
   if (!(attrs.type & XGL_MULTI_STR)) {
      char           *str;
      
      str = (char *) txt_str;
      tobj.data.length = strlen(str);
      if (!tobj.data.length) 	 return 0;  // nothing to draw
      tobj.data.string = str;
      tobj.data.pt.x = spot->x;
      tobj.data.pt.y = spot->y;
      tobj.data.pt.z = spot->z;
      tobj.data.dir[0].x = dir[0].x;
      tobj.data.dir[0].y = dir[0].y;
      tobj.data.dir[0].z = dir[0].z;
      tobj.data.dir[1].x = dir[1].x;
      tobj.data.dir[1].y = dir[1].y;
      tobj.data.dir[1].z = dir[1].z;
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
				  &attrs)) 
	 { 
	    // error reporting done inside xgli_check_charsets
	    return 0; 
	 }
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
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-141", XGL_3D_CTX, NULL, NULL);
	  return 0;
      }
      
      count = xgl_tx_obj_to_path(&tobj, XGL_STEXT3, &attrs, &cpt);
   } else {
      /*
       * Multi string
       */
      register Xgl_mono_text_list *mono_text;
      register Xgl_mono_text *mono_txt;
      register char  *str;
      register Xgl_usgn32 num_txt, i, length;
      Xgl_bounds_f2d  extent;
      
      TRACE("Multi string");
      mono_text = (Xgl_mono_text_list *) txt_str;
      
      if ((num_txt = mono_text->mono_num) <= 0) {
	 return 0;  // no text to draw 
      }
      
      // done above UpVec = ctx->getStextCharUpVector();
      if (UpVec.y == 0.0 && UpVec.x == 0.0) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-141", XGL_3D_CTX, NULL, NULL);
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
      if (!length)
	 return 0; // no text to draw 
      
      extent.xmin = 0.0;
      extent.xmax = 0.0;
      extent.ymin = 0.0;
      extent.ymax = 0.0;
      cpt.x = 0.0;
      cpt.y = 0.0;
      tobj.data.pt.x = spot->x;
      tobj.data.pt.y = spot->y;
      tobj.data.pt.z = spot->z;
      tobj.data.dir[0].x = dir[0].x;
      tobj.data.dir[0].y = dir[0].y;  
      tobj.data.dir[0].z = dir[0].z;
      tobj.data.dir[1].x = dir[1].x;
      tobj.data.dir[1].y = dir[1].y;  
      tobj.data.dir[1].z = dir[1].z;
      tobj.cache.paths= (Xgl_stext_path_20 *)
	MY_MALLOC_ARRAY(Xgl_stext_path_20,(unsigned int)(length+1)); // malloc

      if (!tobj.cache.paths) {
	 XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_3D_CTX, NULL, NULL);
	 return 0;
      }

      mono_txt = mono_text->mono_list;
      length = 0;
      for (i = 0; i < num_txt; i++, mono_txt++) {
	 sfont_obj = (XglSfont *)mono_txt->font_obj;
	 str = mono_txt->text;
	 /*
	  * check the font
	  */
	 if (xgli_check_font(sfont_obj, &attrs)) 
         {
	    tobj.data.string = str;
	    tobj.data.length = strlen(str);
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
       * total lenght in it.
       */
      count = length;
   }
   

   status = sfont_paths_to_mpline_3d(tobj.cache.paths, 
				     count, 
				     &attrs,
				     tobj.cache.xform, 
				     plm);

   //delete tobj.cache.paths; // free
   if (tobj.cache.paths) MY_XGLI_FREE(tobj.cache.paths); // free

   return(status);
}



Xgl_usgn32
xgli_stroketext_to_mpline2d(XglContext2d * ctx, 
			    void         * txt_str, 
			    Xgl_pt_f2d   * spot,
			    Xgl_pt_f3d   * dir,
			    Xgli_plm     plm)  

{
   Xgl_Att_stext   attrs;
   Xgl_usgn32	   status;
   Xgl_pt_f2d      UpVec; 
   XglSfont       *sfont_obj;
   Xgl_sgn32       count;
   Xgl_pt_f2d      cpt;
   Xgl_stextobj    tobj;

   TRACE("xgli_stroketext_to_mpline2d enter");
   tobj.cache.paths = NULL;

   attrs.type           = ctx->getStextCharEncoding();
   attrs.rend.precision = ctx->getStextPrecision();
   attrs.rend.exp       = ctx->getStextCharExpansionFactor();
   attrs.rend.space     = ctx->getStextCharSpacing();
   attrs.height         = ctx->getStextCharHeight();
   UpVec                = ctx->getStextCharUpVector();
   attrs.up_vec.x = UpVec.x;
   attrs.up_vec.y = UpVec.y;
   attrs.slant_angle    = ctx->getStextCharSlantAngle();
   attrs.path           = ctx->getStextPath();           // prob wrong
   attrs.align.hor      = ctx->getStextAlignHoriz();
   attrs.align.ver      = ctx->getStextAlignVert();
   attrs.orient         = ctx->getVdcOrientation();
   
   attrs.rend.font[0] = ctx->getSfont0()->getSfontInst();
   attrs.rend.font[1] = ctx->getSfont1()->getSfontInst();
   attrs.rend.font[2] = ctx->getSfont2()->getSfontInst();
   attrs.rend.font[3] = ctx->getSfont3()->getSfontInst();
   
   if (!(attrs.type & XGL_MULTI_STR))      // single string 
   {
      char           *str;
      
      str = (char *) txt_str;
      tobj.data.length = strlen(str);
      if (!tobj.data.length)	 return 0;
      
      tobj.data.string = str;
      tobj.data.pt.x = spot->x;
      tobj.data.pt.y = spot->y;
      tobj.data.pt.z = 0.0;
      tobj.cache.paths = NULL;  // repeat of above
      
      if (!(attrs.type & XGL_CHAR_ISO)) 
      {
	 /*** single string, EUC encoded text ***/
	 if (!xgli_check_charsets(ctx->getSfont0(),
				  ctx->getSfont1(),
				  ctx->getSfont2(),
				  ctx->getSfont3(),
				  &attrs)) 
	 { 
	    return 0;
	 }
      } 
      else 
      {
	 /*** single string, ISO encoded text ***/
	 if (!xgli_check_font(ctx->getSfont0(), &attrs)) return 0;
      }
      
      
      if (UpVec.y == 0.0 && UpVec.x == 0.0) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-141", XGL_2D_CTX, NULL, NULL);
	  return 0;
      }
      count = xgl_tx_obj_to_path(&tobj, XGL_STEXT, &attrs, &cpt);
   } 
   else    /************Multi Strings****************/
   {
      /*
       * multi strings, EUC/ISO-encoded text
       */
      register Xgl_mono_text_list *mono_text;
      register Xgl_mono_text *mono_txt;
      register char  *str;
      register Xgl_usgn32 num_txt, i, length;
      Xgl_bounds_f2d  extent;
      
      
      mono_text = (Xgl_mono_text_list *) txt_str;
      
      if ((num_txt = mono_text->mono_num) <= 0) {
	 return 0;
      }
      
      
      if (UpVec.y == 0.0 && UpVec.x == 0.0) {
	  XGLI_DI_ERROR((XglSysState *)NULL, "di-141", XGL_2D_CTX, NULL, NULL);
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
      
      if (!length) return 0;
      extent.xmin = 0.0;
      extent.xmax = 0.0;
      extent.ymin = 0.0;
      extent.ymax = 0.0;
      cpt.x = 0.0;
      cpt.y = 0.0;
      tobj.data.pt.x = spot->x;
      tobj.data.pt.y = spot->y;
      tobj.data.pt.z = 0.0;
      tobj.cache.paths = NULL;

      tobj.cache.paths= (Xgl_stext_path_20 *)
	MY_MALLOC_ARRAY(Xgl_stext_path_20,(unsigned int)(length+1));// malloc
      if (!tobj.cache.paths) {
	 XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SFONT, NULL, NULL);
	 return 0;
      }
      
      mono_txt = mono_text->mono_list;
      length = 0;
      for (i = 0; i < num_txt; i++, mono_txt++) {
	 sfont_obj = (XglSfont *)mono_txt->font_obj;

	 str       = mono_txt->text;
	 /*
	  * check the font (to see if it is loaded)
	  */

	 if (xgli_check_font(sfont_obj, &attrs))  
	 {  
	    tobj.data.string = str;
	    tobj.data.length = strlen(str);
	    count = xgl_tx_obj_to_multi_path(&tobj, 
					     &tobj.cache.paths[length],
					     XGL_STEXT, 
					     &attrs, 
					     &extent, 
					     &cpt);
	    if (count > 0) {
	       length += count;
	    }
	 }
      }
      /* the call to sfont_paths_to_mpline_2d below uses "count"; so put the
       * total lenght in it.
       */
      count = length;
   }

 
   
   status = sfont_paths_to_mpline_2d(tobj.cache.paths, 
				     count, 
				     &attrs,
				     tobj.cache.xform, 
				     plm);
   
   //delete tobj.cache.paths; // free 
   if (tobj.cache.paths) MY_XGLI_FREE(tobj.cache.paths); // free 

   TRACE("xgli_stroketext_to_mpline2d leave");
   return(status);
   
}








void
delete_xgl_pt_list(Xgl_pt_list pl)
{
   if (pl.bbox)    MY_XGLI_FREE(pl.bbox);
   pl.bbox = NULL;
   if (pl.pts.f2d) MY_XGLI_FREE(pl.pts.f2d);
   pl.pts.f2d = NULL;
}

void
delete_xgl_subpath(Xgl_subpath subp)
{
   delete_xgl_pt_list(subp.pts);
}

void
delete_xgl_spath(Xgl_spath sp)
{
   int i;

   for(i=0; i<sp.n_subpaths; i++)  {
      delete_xgl_subpath(sp.subpaths[i]);
   }
   if (sp.n_subpaths) MY_XGLI_FREE(sp.subpaths);
   sp.subpaths = NULL;
   
}

void
delete_xgl_sfont_ch(Xgl_sfont_ch *ch)
{
   delete_xgl_spath(ch->strokes);
}


void
delete_sfont_data(Xgl_sfont_data *sd)
{
   
   int i, nd;
   Xgl_sfont_ch  *cd;
   
   if (!sd) return;
   
   nd = sd->num_ch;
   for (i=0; i<nd; i++)   {
      cd = sd->ch_data[i];
      if (cd)   {
	 delete_xgl_sfont_ch(cd);
	 delete sd->ch_data[i];
	 sd->ch_data[i] = NULL;
      }
   }
}


