/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVSIDEBOR_H
#define _XGLI_NUTVSIDEBOR_H

#pragma ident	"@(#)NuTVSideBor.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSideBor.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan 13 16:47:21 1992 by Srikanth Subramaniam
 * Last Modified: Fri Mar  6 17:11:28 1992 by Srikanth Subramaniam
 *
 * Border Traversal XglNuVregion side.
 * Consists only of a bottom and top point.
 *
 * XglNuTVSide ---> XglNuTVSideBor
 *
 ************************************************************************/

#include "NuTVSide.h"



class XglNuTVSideBor : public XglNuTVSide {

 public:

   // constructors
   XglNuTVSideBor ();
   XglNuTVSideBor (Xgl_pt_f2d& bot_pt1, Xgl_pt_f2d& top_pt1);

   virtual XglNuTVSide *new_copy();

   virtual ~XglNuTVSideBor ();


   virtual Xgl_boolean is_border();
   virtual Xgl_boolean is_complete (Xgl_nu_edge_flag& edge_flag);

   // Inquire the limits       
   virtual void inq_limits (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt);
   virtual void inq_v_limits (float& bot_v, float& top_v);

   // Inquire whether XglNuTVSide is to left/bottom, intersects, or is
   // to the right/top of isoline. Return -1, 0, 1 respectively.
   virtual int compare_u (float u_line);
   virtual int compare_v (float v_line);

   // Split into two based on a U or V line. Return -1, 0, 1.
   virtual Xgl_boolean split_u (float u_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt);
   virtual Xgl_boolean split_v (float v_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt);

   // Transform param space points according to subdivision
   void xform_subdiv (int u_loc, int v_loc);

   // These 3 are dummy functions. Provided base class is a pure virtual
   // Intersect with a V line. Dummy function
   virtual void xsect (float, XglNuRowEnd *, XglNuRowEnd *, Xgl_boolean);
   virtual void mc_eval (XglNuPatch *);
   virtual void tessellate (XglNuSegLinArr *, XglNuPatch *,
			    Xgl_boolean = TRUE);
   

 protected:

   Xgl_pt_f2d top_pt;                            // Top and bottom
   Xgl_pt_f2d bot_pt;                            // param space points

};


#endif  /* _XGLI_NUTVSIDEBOR_H */
