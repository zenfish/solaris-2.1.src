/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVSIDETRIM_H
#define _XGLI_NUTVSIDETRIM_H

#pragma ident	"@(#)NuTVSideTrim.h	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVSideTrim.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Feb 12 13:57:01 1992 by Srikanth Subramaniam
 * Last Modified: Fri Mar 20 11:45:21 1992 by Srikanth Subramaniam
 *
 * Trimming XglNuTVregion side.
 *
 * XglNuTVSide ---> XglNuTVSideTrim ---> XglNuTVSideLin
 *
 * Consists of an array of TrimSegments created at compile-time.
 * These TrimSegments may be linear or Bezier segments
 *
 * This is again an abstract class. In Phase I, these TrimSegments are
 * tessellated into LinSegments, which leong to LinTVregionSide
 *
 ************************************************************************/

// includes
#include "NuTVSide.h"
class XglNuSegTrim;
class XglNuPatch;
typedef XglNuSegTrim *Xgl_nu_trim_segment_ptr;


class XglNuTVSideTrim : public XglNuTVSide {

 public:

   // constructors
   XglNuTVSideTrim ();
   XglNuTVSideTrim (int num_trim_segments,
		    Xgl_nu_trim_segment_ptr *trim_segments,
		    Xgl_nu_tv_side_tp type);

   // This is is used for XglNuVregion splitting
   XglNuTVSideTrim (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt,
		     Xgl_nu_tv_side_tp type,
		     Xgl_nu_edge_flag edge_flag /*= XGL_NU_EDGE_INTERNAL*/);
   
   XglNuTVSideTrim (const XglNuTVSideTrim& other);

   virtual XglNuTVSide *new_copy() = 0;
   virtual XglNuTVSide *new_instance(int num_trim_segments,
				      Xgl_nu_trim_segment_ptr *trim_segments,
				      Xgl_nu_tv_side_tp type) = 0;
   
   virtual ~XglNuTVSideTrim ();
   
   
   // Compile/PhaseI/PhaseII: inquire limits

   virtual Xgl_boolean is_border ();
		    
   virtual Xgl_boolean is_complete (Xgl_nu_edge_flag& edge_flag);
   virtual void inq_limits (Xgl_pt_f2d& bot_pt, Xgl_pt_f2d& top_pt);
   virtual void inq_v_limits (float& bot_v, float& top_v);

   // Compile/Phase I:
   // Inquire whether XglNuTVSide is to left/bottom, intersects, or is
   // to the right/top of iso-line. Return -1, 0, 1 respectively.
   virtual int compare_u (float u_line);
   virtual int compare_v (float v_line);

   // Compile/Phase I: Split into two based on a U or V line. Return -1, 0, 1.
   virtual Xgl_boolean split_u (float u_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt);
   virtual Xgl_boolean split_v (float v_line, XglNuTVSide *& bot_side,
				XglNuTVSide *& top_side,
				Xgl_pt_f2d& xsect_pt);

   // Evaluate trimming points (and normals) in MC
   virtual void mc_eval (XglNuPatch *patch);
		    
   // Phase I: Transform param space points according to subdivision
   void xform_subdiv (int u_loc, int v_loc);

   // Tessellate into linear segments
   virtual void tessellate (XglNuSegLinArr *, XglNuPatch *,
			    Xgl_boolean = TRUE);

   Xgl_boolean is_zero_height() { return zero_height_flag; }

		     
 protected:

   // Functions
   void split_segments (Xgl_nu_trim_segment_ptr *,
			XglNuSegTrim *, XglNuSegTrim *,
			XglNuTVSide *&, XglNuTVSide *&);
   
   // Data
   int num_trim_segments;                        // Pointers to 
   Xgl_nu_trim_segment_ptr *trim_segments;       //  TrimSegments

   Xgl_boolean zero_height_flag;

   Xgl_boolean is_border_flag;                   // Lies on border?
   Xgl_boolean mc_eval_flag;                     // Have ALL segments
		                                 // been MC-evaled?
		    
}; // TrimTVregionSide



#endif  /* _XGLI_NUTVSIDETRIM_H */
