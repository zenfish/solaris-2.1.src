/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuInPcPatch.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuInPcPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 17:05:45 1992 by Srikanth Subramaniam
 * Last Modified: Tue Sep  1 17:47:10 1992 by Leon Shirman
 *
 * Implementation of XglNuInPcPatch: compilation of deBoor points
 *
 ************************************************************************/

// includes

#include "NuInPcPatch.h"
#include "NuPatchArr.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "ArrTp.h"
#include "NuKnotArr.h"
#include "NuPointArr.h"
#include "NuBasisBiBez.h"
#include "NuThresholds.h"
#include "NuSurfPrim.h"
#include "NuCtrlPhaseI.h"



// 
// Constructors
// 

XglNuInPcPatch::XglNuInPcPatch (int u_order1, int v_order1,
				  XglNuPointArr *deboor1,
				  XglNuKnotArr *u_knots1,
				  XglNuKnotArr *v_knots1,
				  XglNuSurfPrim *surf_prim1)
   : u_order (u_order1), v_order (v_order1),
     deboor (deboor1),
     u_knots (u_knots1), v_knots (v_knots1),
     surf_prim (surf_prim1)
{
   u_fknots = new XglFloatArr;
   v_fknots = new XglFloatArr;
   u_knots->flat_sequence (*u_fknots);
   v_knots->flat_sequence (*v_fknots);

#ifdef XGL_DBG_NURBS
   // Need to copy deboor pts for SOF writeout
   deboor = new XglNuPointArr (*deboor1);
#endif

   check_input();
}




XglNuInPcPatch::~XglNuInPcPatch()
{
   DELETE (u_fknots);
   DELETE (v_fknots);

#ifdef XGL_DBG_NURBS
   DELETE (deboor);
#endif
   
}




// 
// Check validity of NURBS input. Generate errors if any
// 

void
XglNuInPcPatch::check_input ()
{

   // Check consistency of order with # ctrl pts and # knots

   if (u_order < 1 || v_order < 1)
      ERROR->error (XGL_NE_SURF_ORDER_LT_1, "XglNuInPcPatch::check_input");

   if (deboor->inq_dim_i() < u_order ||
       deboor->inq_dim_j() < v_order)
       ERROR->error (XGL_NE_SURF_NCTRL, "XglNuInPcPatch::check_input");

   if (u_knots->sum_multiplicities() != deboor->inq_dim_i() + u_order - 2 ||
       v_knots->sum_multiplicities() != deboor->inq_dim_j() + v_order - 2)
       ERROR->error (XGL_NE_SURF_ORDER_INCONSISTENT,
		     "XglNuInPcPatch::check_input");
   
   // Check whether all rational weights have proper sign
   deboor->check_sign_weights (XGL_NE_SURF_SIGN_WEIGHTS);   

   // Check the maximum order
   if (deboor->inq_rat()) {

      if ((u_order > XGL_NU_MAX_SURF_RAT_ORD) || (v_order > XGL_NU_MAX_SURF_RAT_ORD))
	 ERROR->error (XGL_NE_SURF_MAX_RAT_ORDER_EXCEEDED,
		       "XglNuInPcPatch::check_input");
   }
   else {
      if ((u_order > XGL_NU_MAX_SURF_POLY_ORD) || (v_order > XGL_NU_MAX_SURF_POLY_ORD))
	 ERROR->error (XGL_NE_SURF_MAX_POLY_ORDER_EXCEEDED,
		       "XglNuInPcPatch::check_input");
   }

}   




#ifdef XGL_DBG_NURBS


//
// Write the input XglNuPcPatch to a file
//

void
XglNuInPcPatch::sof_write (ofstream& outf)
{
   
   outf << "  {uorder " << u_order << "}" << endl;
   outf << "  {vorder " << v_order << "}" << endl;
   
   // The following information is currently not used by
   // SurfTool.  It is written for compatibility with other
   // sof files
   outf << "  {ustart " << (*u_fknots)(u_order-2) << "}" << endl;
   outf << "  {uend " << (*u_fknots)(u_fknots->inq_dim()-u_order+1)
       << "}" << endl;
   outf << "  {vstart " << (*v_fknots)(v_order-2) << "}" << endl;
   outf << "  {vend " << (*v_fknots)(v_fknots->inq_dim()-v_order+1)
       << "}" << endl;
   
   if (deboor->inq_rat() == XGL_NU_NONRATIONAL)
       outf << "  {non-rational}" << endl;
   else
       outf << "  {rational}" << endl;
   
   // Write out knot vectors
   outf << "  {uknotvector" << endl;
   u_knots->sof_write (outf);
   outf << "  }" << endl;
   outf << "  {vknotvector" << endl;
   v_knots->sof_write (outf);
   outf << "  }" << endl;
   
   // Write out the surface
   outf << "  {controlmesh" << endl;
   deboor->sof_write (outf);
   outf << "  }" << endl;
   
   
}

#endif /* XGL_DBG_NURBS */




void
XglNuInPcPatch::compile (XglNuPatchArr *patches)
{
   
   // Compile the knot sequence
   int u_npatches = 0, v_npatches = 0;
   compile_knots (u_npatches, v_npatches);
   if (ERROR->occured()) return;
   
   // Set up static arrays for CC and LC ctrl points
   STATIC_ARRAY (XglNuCtrlP1Arr, phaseI_arr);
   
   // Set up the array of patches
   
   patches->set_dim (u_npatches, v_npatches);
   phaseI_arr.set_curve_surf_dim (TRUE, u_npatches, v_npatches);
   
   phaseI_arr.goto_first();
   FOR_ARRAY ((*patches))
       (*patches)().ctrl->set_cc_lc_ctrl (
			      (XglNuBasisBiBez *) phaseI_arr().cc_ctrl,
			      (XglNuBasisBiBez *) phaseI_arr().lc_ctrl);
                                          
       (*patches)().ctrl->ctrl_compile->set_order (deboor->inq_pt_dim(),
						   deboor->inq_rat(),
						   u_order, v_order);
       phaseI_arr.goto_next();
   END_FOR_ARRAY
       
       
   // Convert the B-spline into Bezier pieces
   convert_to_pieces (patches);
   if (ERROR->occured()) return;
   

   FOR_ARRAY ((*patches))

       // copy the special surface info to each patch
       (*patches)().ctrl->set_surf_prim (surf_prim);
       
       (*patches)().ctrl->compile ();
       if (ERROR->occured()) return;
   
   END_FOR_ARRAY
  
} // compile




void
XglNuInPcPatch::compile_knots (int& u_npatches, int& v_npatches)
{

   // Find the start and the end indices in the knot vectors

   int i, smult;                                  
   if ((*u_knots)(0).mult < (u_order - 1)) {	  
      i = smult = 0;
      while (smult < u_order - 1)
	  smult += (*u_knots)(i++).mult;
      u_kstart = i;
      u_fkstart = smult - (*u_knots)(u_kstart-1).mult;
   }  
   else
      u_kstart = 1;

   int nknots = u_knots->inq_dim();
   if ((*u_knots)(nknots-1).mult < (u_order - 1)) {
       smult = 0; 
       i = nknots - 1;
       while (smult < u_order - 1)
	   smult += (*u_knots)(i--).mult;
       u_kend = i;
   }
   else
       u_kend = nknots - 2;

   if ((*v_knots)(0).mult < (v_order - 1)) {
      i = smult = 0;
      while (smult < v_order - 1)
	  smult += (*v_knots)(i++).mult;
      v_kstart = i;
      v_fkstart = smult - (*v_knots)(v_kstart-1).mult;
   }  
   else
      v_kstart = 1;

   nknots = v_knots->inq_dim();
   if ((*v_knots)(nknots-1).mult < (v_order - 1)) {
       smult = 0; 
       i = nknots - 1;
       while (smult < v_order - 1)
	   smult += (*v_knots)(i--).mult;
       v_kend = i;
   }
   else
       v_kend = nknots - 2;


   u_npatches = u_kend - u_kstart + 2;
   v_npatches = v_kend - v_kstart + 2;
   
}



	 
