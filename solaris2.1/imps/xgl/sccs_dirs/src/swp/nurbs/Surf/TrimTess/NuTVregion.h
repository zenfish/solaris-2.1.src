/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVREGION_H
#define _XGLI_NUTVREGION_H

#pragma ident	"@(#)NuTVregion.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVregion.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 11:25:00 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 20:07:44 1992 by Srikanth Subramaniam
 *
 * A XglNuTVregion is a general traversal Vregion.
 * Each input XglNuVregion consists of:
 * A top and bottom base, each classified as REGULAR, KNOT or GAP.
 * A left and right side, each of which is a UV monotone sequence of linear
 * segments.
 * Step sizes in U and V for the whole patch.
 * A classification depending on whether the left and right sides are
 * decreasing in U, increasing in U, or patch boundaries.
 * A XglNuTVregion contains all the general methods for traversing Vregions,
 * as well as some special case routines, various combinations of which
 * are called by the derived classes.
 * The class hierarchy is based on the types (INC in U, DEC in U, or
 * left/right BORder) of the left and right sides.
 *
 *    XglNuTVregion ---> XglNuTVBorBor                     (Border-Border)
 * 
 *             ---> XglNuTVLinBor ---> XglNuTVDecBor (dec in U, Border)
 *                                 ---> XglNuTVIncBor
 * 
 *             ---> XglNuTVBorLin ---> XglNuTVBorDec
 * 				   ---> XglNuTVBorInc
 * 
 *             ---> XglNuTVLinLin ---> XglNuTVLinSame ---> XglNuTVDecDec
 * 						        ---> XglNuTVIncInc
 * 
 * 				   ---> XglNuTVLinDiff ---> XglNuTVDecInc
 * 						        ---> XglNuTVIncDec
 *
 * The first level of classes (BorBor, LinBor) provide special methods to
 * process the strip (which call combinations of methods defined in the base
 * class).
 * LinSame and LinDiff provide special ways of handling doubly trimmed cells.
 * The leaf-node classes specify which combination of methods to call.
 *
 * Files:
 * NuTVregion.cc:    General methods for TVregion
 * NuTVregnTess.cc:  tessellate and eval_row_points methods
 * NuTVregnCells.cc: Special methods for INC/DEC left/right trimmed cells
 * NuTVregnSplit.cc: Splitting TVregions based on an iso-line
 *
 ************************************************************************/

// includes
#include "NuGeomUtil.h"
#include "NuTVSide.h"
class XglNuTVRow;
class XglNuTrimPatch;
class XglNuVregion;
class XglNuOutPoint;
class XglNuOutPtArr;
class XglNuPatch;
class XglNuSegLin;
class XglNuTVBase;



class XglNuTVregion {

   public:

      // constructors
      XglNuTVregion ();
      ~XglNuTVregion ();

      // Compile: Create and initialize a derived class instance
      static XglNuTVregion *new_instance (Xgl_nu_tv_side_tp left_type,
				     Xgl_nu_tv_side_tp right_type);

      // Compile & PhaseI: Create a new copy of this TVregion
      XglNuTVregion *new_copy ();

      // Create copy of XglNuTVregion, and initialize with new sides and bases
      XglNuTVregion *new_instance (XglNuTVSide *left_side,
				   XglNuTVSide *right_side,
				   XglNuTVBase *bot_base,
				   XglNuTVBase *top_base);

      // Initialize fields of an allocated TVregion
      void init (XglNuTVSide *left_side, XglNuTVSide *right_side,
		 XglNuTVBase *bot_base, XglNuTVBase *top_base,
		 Xgl_boolean has_degeneracy_flag,
		 Xgl_boolean is_zero_height_flag, XglNuPatch *patch);
      
      // Compile: evaluate trimming points and normals in MC
      void mc_eval ();
      
      // Phase II: Tessellate a TVregion
      virtual Xgl_boolean do_tessellate();
      virtual void tessellate (XglNuTVRow *& bot_row,
			      XglNuTVRow *& top_row);

      // Inquire and set
      void inq_sides (XglNuTVSide *& left, XglNuTVSide *& right)
	  { left = left_side; right = right_side; }
      void inq_bases (XglNuTVBase *& bot, XglNuTVBase *& top)
	  { bot = bot_base; top = top_base; }
      Xgl_boolean has_degeneracy ()
	  { return has_degeneracy_flag; };
      void set_has_degeneracy (Xgl_boolean flag)
	  { has_degeneracy_flag = flag; }
      Xgl_boolean is_zero_height() { return is_zero_height_flag; }
      
      // Will the tessellation potentially involve complex DT cells?
      virtual Xgl_boolean may_involve_complex_dt ();
      
      // Compile time and Phase I: splitting a Vregion
      
      // Return -1, 0, or 1 depending on whether XglNuVregion is to the
      // left/bottom, intersects, or is to the right/top of isoline
      int compare_u (float u_line);
      int compare_v (float v_line);

      // Split a XglNuVregion along a iso-line into (upto) four sub-Vregions.

      Xgl_boolean split_v (float v_line,                  // iso-line
			   XglNuTVregion *& bot, XglNuTVregion *& top);
				                          // sub-vregions
      
      Xgl_boolean split_u (float u_line,    // iso-line
			   XglNuTVregion *& left1, XglNuTVregion *& left2,
			   XglNuTVregion *& right1, XglNuTVregion *& right2);
				            // upto 4 sub-Vregions 

      // Transform the region according to subdivision
      void xform_subdiv (int u_loc, int v_loc, XglNuPatch *parent);

      
   protected:

      // Functions

      // Set up for tessellation
      void init_tessellation ();

      virtual void process_gap_pt (XglNuTVRow& iso_pts,
				   XglNuOutPoint& gap_pt,
				   Xgl_boolean is_top_row);

      
      // Evaluating a row of points
      virtual Xgl_boolean eval_row_points (XglNuTVRow *new_row,
				       XglNuTVRow *old_row = NULL);

      // Evaluate a stand-alone point
      virtual void eval_point (Xgl_pt_f2d& param_pt, XglNuOutPoint& out_pt);
      virtual void eval_point_from_mc (XglNuOutPoint& mc_out_pt,
				       XglNuOutPoint& lc_out_pt);

      
      // This is provided by the derived classes
      
      virtual void process_strip () = 0;

      
      // Various combinations of these routines are called by the
      // derived classes triangulation methods
      
      // Triangulating a strip
      void untrimmed_cells (int start_cell, int end_cell);
      void left_trimmed_cells (int start_cell, int end_cell,
			       XglNuSegLin *& curr_seg);
      void right_trimmed_cells (int, int, XglNuSegLin *&);

      
      // Different cases of split_u method

      Xgl_boolean split_u_no_xsect (float, XglNuTVregion *&, XglNuTVregion *&);
      Xgl_boolean split_u_one_xsect_a (Xgl_nu_border_tp, float,
				       XglNuTVregion *&, XglNuTVregion *&,
				       XglNuTVregion *&, XglNuTVregion *&);
      Xgl_boolean split_u_one_xsect_b (Xgl_nu_border_tp, float,
				       XglNuTVregion *&, XglNuTVregion *&,
				       XglNuTVregion *&, XglNuTVregion *&);
      Xgl_boolean split_u_two_xsect (Xgl_nu_border_tp, float,
				     XglNuTVregion *&, XglNuTVregion *&,
				     XglNuTVregion *&, XglNuTVregion *&);
			     
			       
      // Data

      XglNuPatch *patch;                // Parent patch
      
      XglNuTVSide *left_side;           // Left and right sides
      XglNuTVSide *right_side;

      XglNuTVBase *top_base;            // top and bottom base
      XglNuTVBase *bot_base;
      
      Xgl_boolean has_degeneracy_flag;   // has a patch degeneracy
      Xgl_boolean is_zero_height_flag;   // bot & top bases have same V

      static XglNuTVRow *top_row;       // Pts to two static rows of points
      static XglNuTVRow *bot_row;

      
      //friends
      friend XglNuVregion;
      friend XglNuDevice;
};


#endif  /* _XGLI_NUTVREGION_H */
