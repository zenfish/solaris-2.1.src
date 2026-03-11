/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVROW_H
#define _XGLI_NUTVROW_H

#pragma ident	"@(#)NuTVRow.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVRow.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Mar 11 14:12:10 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 17:01:34 1992 by Srikanth Subramaniam
 *
 * Row of evaluation points for a traversal vregion
 *
 * XglArr ---> XglNuOutPtArr ---> XglNuOutPtRow ---> NuTVRow
 *
 * The XglNuNuTVRow.has all the properties of XglNuOutPtRow, and it adds two
 * RowEnds (intersections with left and right trim sides).
 *
 ************************************************************************/

// includes
#include "NuOutPtArr.h"
#include "NuRowEnd.h"
class XglNuPatch;
class XglNuSurfPrim;



class XglNuTVRow : public XglNuOutPtRow {


 public:

   // Constructors
   XglNuTVRow ();
   virtual ~XglNuTVRow();
   
   // Check if current points can be resued (shared between Vregions)
   Xgl_boolean set_reuse (Xgl_boolean do_check, float new_v_line);
   void set_new_patch (Xgl_boolean flag)
       { new_patch_flag = flag; }

		       
   // Evaluate the row
   virtual void eval_pow (XglNuBasisBiPSym& pow_basis);
   virtual void compute_normals_pow (XglNuBasisBiPSym& deriv_u,
				     XglNuBasisBiPSym& deriv_v);
   virtual void set_normals (XglNuSurfPrim *surf_prim);
			     

   // Inquire and set the left and right ends

   XglNuRowEnd *inq_left_end ()       { return & left_end; };
   XglNuRowEnd *inq_right_end ()      { return & right_end; };
   XglNuRowEnd *inq_end (Xgl_nu_border_tp side)
       { return (side == XGL_NU_LEFT) ? inq_left_end() : inq_right_end(); };

   int& inq_left_cell ()         { return left_end.cell; };
   int& inq_right_cell ()        { return right_end.cell; };

   float inq_left_u()            { return left_end.pt.inq_u(); };
   float inq_right_u()           { return right_end.pt.inq_u(); }
   
   void set_ends (Xgl_boolean left_is_border, Xgl_boolean right_is_border);

   
   // Edge flag
   void set_edge_flag (Xgl_nu_edge_flag flag) { edge_flag = flag; }
   Xgl_nu_edge_flag inq_edge_flag()           { return edge_flag; }
   
		  
   // Find which cell, the row end is in
   int find_cell (XglNuRowEnd& row_end);
   int find_cell (float u);
   
   // Sticky lines
   void set_sticky (Xgl_boolean flag)         { is_sticky_flag = flag; };
   Xgl_boolean is_sticky ()                   { return is_sticky_flag; };

   // Send the row as a sticky line
   virtual void send_wireframe_row ();
   virtual void send_wireframe_col (XglNuOutPtRow *other);


   Xgl_boolean can_reuse_iso () { return can_reuse_iso_basis; }

   
 protected:

   XglNuRowEnd left_end;	    // Left and right row ends
   XglNuRowEnd right_end;
   
   Xgl_boolean is_sticky_flag;      // Is the row a sticky line?

   Xgl_nu_edge_flag edge_flag;      // For sending along with triangles

   // Thse fields are used for reusing row (between Vregions)
   
   Xgl_boolean reuse_flag;          // Reuse grid points (between Vregions)
   Xgl_boolean new_patch_flag;      // Is it first row to processed in current
                                    // patch? (In that case, cannot reuse)
   Xgl_boolean can_reuse_iso_basis;
   Xgl_boolean can_reuse_iso_derivs;
      
   int old_start;                   // Retain some info so that row can
   int old_end;                     // be reused across Vregions
   
};


#endif  /* _XGLI_NUTVROW_H */
