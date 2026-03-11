/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_TRIMBEZBASIS_H
#define _XGLI_TRIMBEZBASIS_H

#ident	"@(#)NuBasisTrim.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBasisTrim.h	1.2	92/05/22 SMI"
//


/************************************************************************
 *
 * File: NuBasisTrim.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Feb  3 14:54:32 1992 by Srikanth Subramaniam
 * Last Modified: Thu Mar 19 15:08:25 1992 by Srikanth Subramaniam
 *
 * This class represents a trimming curve in Bezier form. It is a
 * univariate Bezier basis, in U-V space. Among other things, it boasts of
 * an illustrious lineage of ancestors :-)
 *
 * XglArr--->XglNuPointArr--->XglNuBasis---
 *       --->XglNuBasisUni--->XglNuBasisUniBez--->XglNuBasisTrim
 *
 * This class handles the mathematics of compile-time operations involving
 * compilation of trimming loops into U-V monotone lists of Bezier segments
 * per patch by identifying U/V extremes and border crossings,
 * Vregionization of the patch into simple Vregions, and the
 * splitting of Vregions (bcos of degenracies, or patch subdivision).
 *
 * At the heart of all these operations is a root solver for Bezier curves.
 * A combination of control polygon properties, and the root solver is
 * used for finding U/V extrema of the Bezuer curve, patch border
 * crossings, intersections with iso-lines and other such problems.
 *
 * Files:
 * TrimBezBasis.cc: implementation, higher-level math
 * TrimBezRoot.cc:  root solver algorithm
 *
 ************************************************************************/
 
// includes 
#include "NuBasisUniBez.h" 

 
// Tolerance for root-solver 
static const float XGL_NU_ROOT_TOL = XGL_NU_EPSILON;
 
 
class XglNuBasisTrim : public XglNuBasisUniBez {

 public:

   // Constructors

   XglNuBasisTrim() {};
   XglNuBasisTrim (const int pt_dim,
		      const Xgl_nu_rat pt_rat, const int order)
      : XglNuBasisUniBez (pt_dim, pt_rat, order) {};
   XglNuBasisTrim (XglNuPointArr& points)
      : XglNuBasisUniBez (points) {};

   virtual ~XglNuBasisTrim() {};


   // To find intersections of the Bezier trim curve with U/V iso-lines
   // using the Bezier root algorithm. Return FALSE if no intersection.
   // If TRUE, subdivide at xsection point.

   Xgl_boolean split_u (float u_line,                    // iso line
			XglNuBasisTrim *& sub_basis1, // Output: sub-segs
			XglNuBasisTrim *& sub_basis2)
      { return split (XGL_NU_U_DIR, 0, u_line, sub_basis1, sub_basis2); }
		    
   Xgl_boolean split_v (float v_line, XglNuBasisTrim *& sub_seg1,
			XglNuBasisTrim *& sub_seg2)
      { return split (XGL_NU_V_DIR, 0, v_line, sub_seg1, sub_seg2); }


   // Subdivide a Bezier curve at an iso line, given the index of ctrl pt
   // after which iso-line cuts ctrl polygon
   Xgl_boolean split (Xgl_nu_uv_dir uv_dir, int ctrl_ix, float iso_line,
		      XglNuBasisTrim *& sub_basis1,
		      XglNuBasisTrim *& sub_basis2);

		      
   // To find the first U/V extreme within the Bezier trim curve, and if
   // there is one, subdivide at the extreme. Given extreme ctrl pt, and
   // whether it a U and/or V extreme		    
   Xgl_boolean find_extreme_within (int ctrl_ix, Xgl_boolean is_u_extreme,
				    Xgl_boolean is_v_extreme,
				    XglNuBasisTrim *& sub_basis1,
				    XglNuBasisTrim *& sub_basis2);
				

 protected:
		  

   // Compare control polygon with iso-line. Return -1, 0, 1 depending on
   // whether it is left-bot-of/intersects/top-right-of iso-line.
   // If 0, also return index of ctrl point just after which crossing occurs.
   int compare_iso (Xgl_nu_uv_dir uv_dir, float iso_line, int& ctrl_ix);
   
 
   // Find first root of the univariate Bezier curve. If no root, return FALSE
   Xgl_boolean find_root (int ctrl_ix,   // 0-crossing bet. this ctrl
					 // pt and next
			  float& root);	 // first root

   // A helper function to get univariate U or V coords
   void get_coord_values (Xgl_nu_uv_dir uv_dir,
			  float isoline,
			  XglNuBasisTrim& result);
		    
};


#endif  /* _XGLI_TRIMBEZBASIS_H */
