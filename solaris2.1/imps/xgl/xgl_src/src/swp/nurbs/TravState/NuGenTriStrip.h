/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUGENTRISTRIP_H
#define _XGLI_NUGENTRISTRIP_H

#pragma ident	"@(#)NuGenTriStrip.h	1.14	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGenTriStrip.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 15:02:58 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 19:43:41 1992 by Srikanth Subramaniam
 *
 * This is an abtract class for a generalized triangle strip. The derived
 * class will implement the actual functionality
 *
 * The generalized triangle strip works as follows:
 *
 * We label the two piecewise linear lines that define the region to be
 * triangulated, as the "A" and the "B" lines. The implementation has three
 * registers, A, B and C. During traversal, we traverse the two lines and
 * generates call into routines {Init and Send(A/B)}. Init is to initiate a
 * complex triangle strip. Send is to send points on line "A" or line "B".
 * The control routine must not generate more than two consecutive SendA or
 * SendB calls, as a consequence no triangle is generated with all of its
 * three points on line "A" or on line "B". 
 * 
 * The mechanism works as follows for sendA. SendB is similar
 *    Init (a_b_new_cw_flag): COUNT <--- 0;
 *    Send (SEND_A, Pnt, edge_flag,other_edge_flag):
 *       COUNT++;
 *       RegC <--- Pnt;
 *       If COUNT >= 3, 
 *          form triangle (RegA, RegB, RegC);
 *       draw_edge (RegC, RegA, edge_flag);
 *       draw_edge (RegC, RegB, other_edge_flag);
 *       RegA <--- RegC;
 *
 * The a_b_new_cw_flag is used to indicate which side of the triangle is
 * the "outside". If this flag is set, then it is the side in which
 * the vertices A, B and C are clockwise. Along with every sendA/B, edge
 * flags are sent saying whether there are edges between the new point, and
 * the one it is replacing (register A or B), and between the new point, and
 * the one it is  replacing.
 * The triangle code will then do the right thing depending on the
 * global edge attributes and surface interior style.
 *
 * The base class does some initial processing before sending a point to
 * the above mechanism
 * 1. Process invalid normals due to patch degeneracies.
 * 2. Process for silhouette edges
 *
 ************************************************************************/

// includes
#include "NuPrimitive.h"
#include "NuGeomUtil.h"
#include "NuOutPoint.h"
class XglNuTriGcache;


#ifndef XGLI_PROCESS_FLAG_ALL
# define XGLI_PROCESS_FLAG_ALL 0xff
#endif



class XglNuGenTriStrip {

 public:

   // constructors
   XglNuGenTriStrip();
   virtual ~XglNuGenTriStrip();

   
   // Start a strip. Flag tells whether A, B and the new point are clockwise.
   // If not, facet normals have to be reversed
   // Base class:
   void init_proc (Xgl_boolean a_b_new_cw_flag1);
   // Derived class:
   virtual void init (Xgl_boolean a_b_new_cw_flag1) = 0;

   // Send tessellated point, and texture U-V coordinates
   // Base class:
   inline void send_proc (Xgl_nu_gts_op op,         // sendA or sendB
			  XglNuOutPoint& out_pt,    // object-space point
			  Xgl_pt_f2d& uv_pt,        // U-V B-spline coords
			  Xgl_nu_edge_flag edge_flag
			     = XGL_NU_EDGE_INTERNAL,
			  Xgl_nu_edge_flag other_edge_flag
			     = XGL_NU_EDGE_INTERNAL);

   // Derived class:
   virtual void send (Xgl_nu_gts_op op,         // sendA or sendB
		      XglNuOutPoint& out_pt,    // object-space point
		      Xgl_pt_f2d& uv_pt,        // U-V B-spline coordinates
		      Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		      Xgl_nu_edge_flag other_edge_flag = XGL_NU_EDGE_INTERNAL)
       = 0;

   
   // Submit (needed only if the funcitonaliyt is implemented using
   // triangle strips/stars)
   // Base class:
   void submit_proc ();
   // Derived class:
   virtual void submit() = 0;

   // Flush: signal that all is done for the B-spline
   virtual void flush () = 0;

   // Return a new tessellation cache instance
   virtual XglNuTriGcache *new_gcache (Xgl_boolean owner_tess = TRUE) = 0;

   // Set curr tessellation cache to store to
   void set_curr_gcache (XglNuTriGcache *gcache1) { gcache = gcache1; }
   
   // Set the view flags
   void set_viewflags (unsigned int view_flags1)
       { view_flags = view_flags1; };

   
 protected:

   unsigned int view_flags;        // View flags hints for performance
   XglNuTriGcache *gcache;         // current tess cache to store to

   Xgl_boolean a_b_new_cw_flag;

   
 private:

   // Silhouettes and degeneracies
   
   void send_silh_or_degen (Xgl_nu_gts_op, XglNuOutPoint&,
			    Xgl_pt_f2d&,
			    Xgl_nu_edge_flag, Xgl_nu_edge_flag);
   void save_pt (Xgl_nu_gts_op, XglNuOutPoint&,
		 Xgl_pt_f2d&, Xgl_nu_edge_flag, Xgl_nu_edge_flag);

   void send_silh (Xgl_nu_gts_op, XglNuOutPoint& out_pt,
		   Xgl_pt_f2d& uv_pt,
		   Xgl_nu_edge_flag, Xgl_nu_edge_flag);
   Xgl_boolean process_silh (XglNuOutPoint *pt[3], Xgl_pt_f2d *uv_pt[3],
			     Xgl_boolean edge_on[3],
			     Xgl_nu_gts_op first_op);

   static Xgl_boolean silh_interp (XglNuOutPoint& out_pt1,
				   XglNuOutPoint& out_pt2,
				   XglNuOutPoint& result,
				   Xgl_pt_f2d& uv_pt1, Xgl_pt_f2d& uv_pt2,
				   Xgl_pt_f2d& uv_res);
   
   void send_degen (Xgl_nu_gts_op, XglNuOutPoint& out_pt,
		    Xgl_pt_f2d& uv_pt,
		    Xgl_nu_edge_flag, Xgl_nu_edge_flag);
   Xgl_boolean compute_facet_normal (XglNuOutPoint& out_pt,
				     Xgl_pt_f3d& facet_norm);


   // Temporary variables for silhouette and degeneracy processing

   int count;
   Xgl_boolean do_silh;
   Xgl_boolean do_degen;
   Xgl_boolean do_silh_or_degen;

   Xgl_nu_gts_op last_op[2];         // Last two sendA/B ops
   XglNuOutPoint last_pt[2];         // last A and B points
   Xgl_pt_f2d last_uv[2];            // uv coords of last A and B points
   Xgl_nu_edge_flag last_a_b_edge;   // last edge flag

   XglNuOutPoint sil_pt[3];          // sil edge crossing points on edges
                                     //   A-B, A-New, B-New
   Xgl_pt_f2d sil_uv[3];             // its uv coords
   Xgl_boolean sil_cross[3];         // are there edge crossings?
   Xgl_boolean prev_silh;

};


// More readable code
#define GENTRISTRIP (XglNuGlobal::primitive->gen_tristrip)

inline void
XglNuGenTriStrip::send_proc (Xgl_nu_gts_op op,         // sendA or sendB
			     XglNuOutPoint& out_pt,    // object-space point
			     Xgl_pt_f2d& uv_pt,        // U-V B-spline coords
			     Xgl_nu_edge_flag edge_flag,
			     Xgl_nu_edge_flag other_edge_flag)
{
   if (do_silh_or_degen)
       send_silh_or_degen (op, out_pt, uv_pt, edge_flag, other_edge_flag);
   else
       send (op, out_pt, uv_pt, edge_flag, other_edge_flag);
}


#endif  /* _XGLI_NUGENTRISTRIP_H */
