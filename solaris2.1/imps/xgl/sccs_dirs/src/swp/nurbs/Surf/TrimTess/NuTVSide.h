/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVSIDE_H
#define _XGLI_NUTVSIDE_H

#pragma ident	"@(#)NuTVSide.h	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSide.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 11:29:52 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 20:08:25 1992 by Srikanth Subramaniam
 *
 * Side (Left or Right) of a TVregion
 *
 * XglNuTVSide ---> XglNuTVSideBor (patch-border XglNuTVregion side)
 *
 *                   ---> XglNuTVSideTrim ---> XglNuTVSideLin
 *                       (Bezier/linear)         (Linear)
 *
 * XglNuTVSideBor consists only of a bottom and top point
 * XglNuSideTrim consists of an array of TrimSegments form bottom to top.
 * XglNuTVSideLin is a Phase II class that consists of tessellated 
 * linear segments
 *
 ************************************************************************/


// includes
#include "NuGeomUtil.h"
struct XglNuRowEnd;
class XglNuSegLin;
class XglNuMonotone;
class XglNuSegLinArr;
class XglNuPatch;


// Type of trim side

enum Xgl_nu_tv_side_tp {

   XGL_NU_SIDE_DEC = 0,		// Decreasing / Increasing in U
   XGL_NU_SIDE_INC = 1,
   XGL_NU_SIDE_BORDER = 2,      // LEFT/RIGHT border
   XGL_NU_SIDE_UNKNOWN = 3
};



class XglNuTVSide {
   
 public:
   
   // constructors
   XglNuTVSide ()
       : type (XGL_NU_SIDE_UNKNOWN) {};
   XglNuTVSide (Xgl_nu_tv_side_tp type1)
       : type (type1) {};
   virtual ~XglNuTVSide ();


   // Inquiry
   Xgl_nu_tv_side_tp inq_type ()
       { return type; };

   // These are all provided by the derived classes

   virtual Xgl_boolean is_border () = 0;
   virtual Xgl_boolean is_complete (Xgl_nu_edge_flag& edge_flag) = 0;

       
   // Inquire the limits
   virtual void inq_limits (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt) = 0;
   virtual void inq_v_limits (float& bot_v, float& top_v) = 0;

   // Inquire whether iso-line is to left/bottom, intersects, or is
   // to the right/top of TVregionSide. Return -1, 0, 1 respectively.
   virtual int compare_u (float u_line) = 0;
   virtual int compare_v (float v_line) = 0;

   // Split into two based on a U or V line.
   virtual Xgl_boolean split_u (float u_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt) = 0;
   virtual Xgl_boolean split_v (float v_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt) = 0;

   // Create a copy of the instance 
   virtual XglNuTVSide *new_copy() = 0;

   // Evaluate trim points and normals in MC
   virtual void mc_eval (XglNuPatch * /*patch*/) = 0;
   
   // Transform the param space points according to subdivision
   virtual void xform_subdiv (int u_loc, int v_loc) = 0;

   
   // Intersect with a V line. This is called iteratively.
   // (provided by derived classes)
   virtual void xsect (float /*v_line*/,              // V iso-line
		       XglNuRowEnd * /*row_end*/,     // Xsect with V line
		       XglNuRowEnd * /*old_row_end*/, // Previous Xsection
		       Xgl_boolean /*is_top_line*/) = 0;

   // Tessellate into linear segments
   virtual void tessellate (XglNuSegLinArr *, XglNuPatch *,
			    Xgl_boolean = TRUE) = 0;
   
   
 protected:

   
   Xgl_nu_tv_side_tp type;
   
};



#endif  /* _XGLI_NUTVSIDE_H */
