/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUQUADMESH_H
#define _XGLI_NUQUADMESH_H

#pragma ident	"@(#)NuQuadMesh.h	1.11	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuQuadMesh.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 15:28:13 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 19:43:41 1992 by Srikanth Subramaniam
 *
 * Abstract class for a quadrilateral mesh primitive. Derived class is
 * responsible for implementing functionality.
 *
 * Operation is as follows:
 *
 * init (num_u, num_v, border_edge[4])
 *   - Set dimension of mesh BEFORE sending points. Also say whether one or
 *     more boundaries of the quadmesh is an edge of the B-spline
 *
 * send (point)   - Send num_u X num_v points row by row
 *
 ************************************************************************/


// includes

#include "NuPrimitive.h"
#include "NuGeomUtil.h"
#include "NuOutPtArr.h"
#include "ArrTp.h"
class XglNuQuadGcache;

#ifndef XGLI_PROCESS_FLAG_ALL 
# define XGLI_PROCESS_FLAG_ALL 0xff 
#endif 


class XglNuQuadMesh {

 public:

   // constructors
   XglNuQuadMesh();
   virtual ~XglNuQuadMesh();

   // Initialize a quadmesh
   virtual void init (int num_u1,                // dimensions
		      int num_v1,
		      Xgl_nu_edge_flag border_edge1[4])
          	      // XGL_NU_LEFT, XGL_NU_RIGHT, XGL_NU_TOP, XGL_NU_BOTTOM
       = 0;

   // Wrapper
   void init_proc (int num_u1,
		   int num_v1,
		   Xgl_nu_edge_flag border_edge1[4]);
   
   // send a point to the initialized quadmesh (usual case)
   virtual void send (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt)
       = 0;

   // Special silhouette processing
   void send_silh (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt);

   // Wrapper
   inline void send_proc (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt);

   // Return a new tessellation cache instance
   virtual XglNuQuadGcache *new_gcache (Xgl_boolean owner_tess = TRUE) = 0;
   
   // Set curr tessellation cache to store to
   void set_curr_gcache (XglNuQuadGcache *gcache1) { gcache = gcache1; }
   
   // set the view flags
   void set_viewflags (unsigned int view_flags1)
       { view_flags = view_flags1; };

 protected:

   unsigned int view_flags;        // View flag hints for performance
   XglNuQuadGcache *gcache;        // current tess cache to store to

 private:

   // Temporary variables for silhouette edge processing
   Xgl_boolean do_silh;
   int num_u, num_v;
   Xgl_nu_edge_flag border_edge[4];
   int count;
   int row_count;
   XglNuOutPtArr row_pts;
   XglNuPtF2dArr uv_pts;

};



// More readable code
#define QUADMESH (XglNuGlobal::primitive->quadmesh)


inline void
XglNuQuadMesh::send_proc (XglNuOutPoint& out_pt, Xgl_pt_f2d& uv_pt)
{
   if (do_silh)
      send_silh (out_pt, uv_pt);
   else
      send (out_pt, uv_pt);
}

#endif  /* _XGLI_NUQUADMESH_H */
