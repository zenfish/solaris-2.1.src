/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVSIDELIN_H
#define _XGLI_NUTVSIDELIN_H

#pragma ident	"@(#)NuTVSideLin.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTVSideLin.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan 13 16:48:25 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 11 18:13:11 1992 by Srikanth Subramaniam
 *
 * Linear XglNuTVregion side
 *
 * TVregionSIde ---> XglNuTVSideTrim ---> XglNuTVSideLin
 *
 * Consists of an array of UV monotone linear segments (from bottom to top).
 * The side may be XGL_NU_STATE_INC or XGL_NU_STATE_DEC in U.
 *
 * The base class consists of an array of TrimSegments (Bezier/linear) which
 * are tessellated in Phase I into the array of LinSegments, which is used
 * in Phase II.
 *
 ************************************************************************/

#include "NuTVSideTrim.h"


class XglNuTVSideLin : public XglNuTVSideTrim {

 public:

   // Constructors

   XglNuTVSideLin ();
   XglNuTVSideLin (int num_trim_segments,
		   Xgl_nu_trim_segment_ptr *trim_segments,
		   Xgl_nu_tv_side_tp type);

   // This is is used for XglNuVregion splitting
   XglNuTVSideLin (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt,
		   Xgl_nu_tv_side_tp type,
		   Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL);
   
   XglNuTVSideLin (const XglNuTVSideLin& other);

   virtual XglNuTVSide *new_copy();
   virtual XglNuTVSide *new_instance (int num_trim_segments,
				      Xgl_nu_trim_segment_ptr *trim_segments,
				      Xgl_nu_tv_side_tp type);
   
   virtual ~XglNuTVSideLin ();

   
   // Tessellate into linear segments, given the patch step sizes
   virtual void tessellate (XglNuSegLinArr *lin_segment_array,
			   XglNuPatch *patch,
			    Xgl_boolean do_eval_in_lc = TRUE);

   // Phase II: Intersect with a V line
   virtual void xsect (float v_line,         // V iso-line
		       XglNuRowEnd *row_end,      // Intersection with V line
		       XglNuRowEnd *old_row_end,  // Previous xsect (or NULL)
		       Xgl_boolean is_top_line);
   // Inquire
   virtual void inq_segments (int& num_segments, XglNuSegLin *& segments);

   
 protected:

   int num_lin_segments;
   XglNuSegLin *lin_segments;              // Segments from bottom to top
                                           // This is temporary data
   
};


#endif  /* _XGLI_NUTVSIDELIN_H */
