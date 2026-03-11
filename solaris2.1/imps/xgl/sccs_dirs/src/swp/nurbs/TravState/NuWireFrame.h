/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUWIREFRAME_H
#define _XGLI_NUWIREFRAME_H

#pragma ident	"@(#)NuWireFrame.h	1.14	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuWireFrame.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 15:33:02 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 11 11:06:23 1992 by Srikanth Subramaniam
 *
 * Abstract class for drawing lines. This class may be used both for drawing
 * NURBS curves, as well as for isoparametric lines on NURBS surfaces.
 *
 * The derived class is responsible for implementing the functionality
 *
 * Operation:
 *
 * init (num)   -- set dimension of polyline to be sent
 * send (point) -- Send num points
 *
 * One may specify that a Z offset be applied to the points in lighting
 * coordinates before displaying. This is to avoid Z-buffer problems for
 * primitives that have the same Z value (eg: iso-parametric lines lying
 * "on top of" triangles.
 *
 ************************************************************************/


// includes
					  
#include "NuGeomUtil.h"
#include "NuPrimitive.h"
class XglNuOutPoint;
class XglNuWireGcache;
					  
#ifndef XGLI_PROCESS_FLAG_ALL 
#define XGLI_PROCESS_FLAG_ALL 0xff 
#endif 

class XglNuWireFrame {

 public:

   // constructors
   XglNuWireFrame()
       : view_flags (XGLI_PROCESS_FLAG_ALL) {};

   // Set dimensions
   virtual void init (int num) = 0;

   
   // Add a point, or an array of points

   // Send iso-param point
   virtual void send (XglNuOutPoint& out_pt)
       = 0;

   // Send 3d NURBS curve polyline
   // If gcache is non-NULL, only store into the tessellation cache
   virtual void send_array (int num,             // # points
			    Xgl_pt_f3d *array,   // array of object points
			    float *u_vals,       // array of U values
			    XglNuWireGcache *gcache = NULL)
       = 0;
   
   // Send 2d NURBS curve polyline
   // If gcache is non-NULL, only store into the tessellation cache
   virtual void send_array2d (int num,             // # points
			      Xgl_pt_f2d *array,   // array of object points
			      XglNuWireGcache *gcache = NULL)
       = 0;

   // Flush - signal that everthing is done for B-spline
   virtual void flush () = 0;

   // Return new tessellation cache instance
   virtual XglNuWireGcache *new_gcache (Xgl_boolean owner_tess = TRUE) = 0;

   // Set curr tessellation cache to store to
   void set_curr_gcache (XglNuWireGcache *gcache1) { gcache = gcache1; }
   
   // Set the view flags
   void set_viewflags (unsigned int view_flags1)
       { view_flags = view_flags1; };


 protected:

   unsigned int     view_flags;    // View flags for performance hints
   XglNuWireGcache *gcache;        // current tess cache to store to
   
};

					  
// Use for more readable code					  
#define WIREFRAME (XglNuGlobal::primitive->wireframe)
   
#endif  /* _XGLI_NUWIREFRAME_H */
