/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSQUADMESH_H
#define _XGLI_NURBSQUADMESH_H

#pragma ident	"@(#)NurbsQuadMesh.h	1.8	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "NuSmallXgl.h"
#include "NuQuadMesh.h"

static const int QUAD_BUFFER_SIZE = 1000;
class XglPrimData;

class XglSwpNurbsQmesh : public XglNuQuadMesh {
   
 public:
   
   XglSwpNurbsQmesh();
   virtual ~XglSwpNurbsQmesh();
   
   virtual void     init (int i, int j,
			  Xgl_nu_edge_flag border_edge[4]);

   virtual void     send (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt);

   virtual void     submit();

   virtual XglNuQuadGcache *new_gcache (Xgl_boolean owner_tess);

   static Xgl_boolean light_on;
   static Xgl_surf_color_spline* color_spline;
   static Xgl_surf_data_spline_list* data_spline;

 protected:

   int   dim_i, dim_j;
   int   curr_i, curr_j;
   int   curr_v;
   Xgl_boolean  border[4];  // left, right, top, down
   Xgl_pt_list  plist;
   XglPrimData  qdata;
   void  evalColor(Xgl_pt_f2d&, Xgl_color*);
   Xgl_pt_color_normal_flag_f3d* pts_buffer;
   int   num_alloc_pts;
};


#endif  /* _XGLI_NURBSQUADMESH_H */
