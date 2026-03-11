/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSGENTRISTRIP_H
#define _XGLI_NURBSGENTRISTRIP_H

#pragma ident	"@(#)NurbsGenTriStrip.h	1.12	92/10/23 SMI"	/* SOURCE	*/


#include "xgl/xgl.h"
#include "NuGenTriStrip.h"
#include "NuGeomOps.h"

static const int GTS_BUFFER_SIZE = 1000;
class XglPrimData;

class XglSwpNurbsTlist : public XglNuGenTriStrip {

 public:

   // constructors
   XglSwpNurbsTlist ();
   virtual ~XglSwpNurbsTlist ();

   // Start a strip
   virtual void init (Xgl_boolean a_b_new_cw_flag);

   // Send point and normal
   virtual void send (Xgl_nu_gts_op op,
		      XglNuOutPoint& 	out_pt,
		      Xgl_pt_f2d& 	uv_pt,
		      Xgl_nu_edge_flag 	edge_flag = XGL_NU_EDGE_INTERNAL,
		      Xgl_nu_edge_flag 	other_edge_flag = XGL_NU_EDGE_INTERNAL);

   // call li1TriangleList()
   virtual void submit ();

   virtual void flush();

   virtual XglNuTriGcache *new_gcache (Xgl_boolean owner_tess);

   static Xgl_boolean light_on;
   static Xgl_surf_color_spline* color_spline; 
   static Xgl_surf_data_spline_list* data_spline;

 protected:
   Xgl_usgn32 		vertex_count;
   Xgl_usgn32           send_count;
   Xgl_usgn32		vertex_flag;
   Xgl_boolean		overflow;

   Xgl_pt_list		plist;
   XglPrimData		tdata;
   Xgl_nu_gts_op 	last_op, sec_last_op;
   unsigned int		oview_flags;
   void			evalColor(Xgl_pt_f2d&, Xgl_color*);
   Xgl_pt_color_normal_flag_f3d* pts_buffer;
};

#endif  /* _XGLI_NURBSGENTRISTRIP_H */
