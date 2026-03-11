/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVBASE_H
#define _XGLI_NUTVBASE_H

#pragma ident	"@(#)NuTVBase.h	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVBase.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sun Jan 12 14:19:21 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 19:15:22 1992 by Srikanth Subramaniam
 *
 * Top/bottom base of TVregion
 *
 ************************************************************************/

#include "NuGeomUtil.h"
class XglNuOutPoint;
class XglNuPatch;


// Types of XglNuTVregion bases

enum Xgl_nu_tv_base_tp {
   XGL_NU_BASE_REGULAR,             // Regular knot
   XGL_NU_BASE_GAP,		    // Contains gap (concave vertices)
   XGL_NU_BASE_TRIMMED_BORDER,	    // Base is on a knot (patch border)
   XGL_NU_BASE_COMPLETE_BORDER,     // Base is a complete patch border
   XGL_NU_BASE_SPLIT_BORDER,        // Base is a creation of Vregion splitting
   XGL_NU_BASE_UNKNOWN		     
};


class XglNuTVBase {

 public:

   // Constructors
   XglNuTVBase ();
   XglNuTVBase (Xgl_nu_tv_base_tp type,
		      Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		      XglNuOutPoint *gap_pt = NULL);
   XglNuTVBase (const XglNuTVBase& other);
   virtual ~XglNuTVBase();

   // Inquiry
   Xgl_nu_tv_base_tp inq_type ()
       { return type; }
   XglNuOutPoint *inq_gap_pt ()
       { return gap_pt; }
   Xgl_boolean is_border()
       { return (type == XGL_NU_BASE_TRIMMED_BORDER ||
		 type == XGL_NU_BASE_COMPLETE_BORDER ||
		 type == XGL_NU_BASE_SPLIT_BORDER); }
   
	  
   // Split a base along a U line (distribute gap vertices, if any)
   void split (float u_line,
	       XglNuTVBase *& left, XglNuTVBase *& right);

   // Evaluate gap point (if any) in MC
   void mc_eval (XglNuPatch *patch);
   
   // Transform param space points according to subdivision
   void xform_subdiv (int u_loc, int v_loc);

   // Make a TVregionBase of type GAP by introducing a gap point
   void add_gap_point (Xgl_pt_f2d& gap_pt);

   Xgl_nu_edge_flag inq_edge_flag() { return edge_flag; }
   
   
 protected:

   Xgl_nu_tv_base_tp type;
   XglNuOutPoint *gap_pt;            // gap vertex (only if type == GAP)
   Xgl_nu_edge_flag edge_flag;       // draw edge for base?
   
};

	 


#endif  /* _XGLI_NUTVBASE_H */
