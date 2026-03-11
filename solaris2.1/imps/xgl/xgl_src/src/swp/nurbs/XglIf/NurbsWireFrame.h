/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSWIREFRAME_H
#define _XGLI_NURBSWIREFRAME_H

#pragma ident	"@(#)NurbsWireFrame.h	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "NuWireFrame.h"

class XglPrimData;

static const int PTS_BUFFER_SIZE = 1000;
static const int PLIST_SIZE = 100;

class XglSwpNurbsMpl : public XglNuWireFrame{

 public:

   // constructors
   XglSwpNurbsMpl();
   virtual ~XglSwpNurbsMpl();
   
   // Set dimensions
   virtual void init (int num);

   // send iso-param point
   virtual void send (XglNuOutPoint& out_pt);

   // send NURBS curve polyline
   virtual void send_array (int num,             // # points
                            Xgl_pt_f3d *array,
			    float *u_vals,
			    XglNuWireGcache *gcache = NULL);     
			// array of object-space points

   // Send 2d NURBS curve polyline
   virtual void send_array2d (int num,             // # points
                              Xgl_pt_f2d *array,
			      XglNuWireGcache *gcache = NULL);  
			// array of object points

   virtual void flush();

   virtual XglNuWireGcache *new_gcache (Xgl_boolean owner_tess);

   static Xgl_curve_color_spline* color_spline;
   
 protected:

   Xgl_usgn32           vertex_count;
   Xgl_usgn32           plist_count;
   unsigned int         oview_flags;
   Xgl_pt_f3d 		tess_pt;
   Xgl_pt_list*		plist;
   XglPrimData* 	ldata;
   int 			dim;
   char* 		buffer;
   void evalColor(int, float*, Xgl_pt_color_f3d*);
   int			count;
   
};


#endif  /* _XGLI_NURBSWIREFRAME_H */
