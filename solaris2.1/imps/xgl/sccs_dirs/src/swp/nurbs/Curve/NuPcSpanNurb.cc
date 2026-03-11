/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcSpanNurb.cc	1.20	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuPcSpanNurb.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 17:02:34 PDT 1990 by Subramaniam Srikanth
 * Last Modified: Sun Oct 18 17:37:41 1992 by Leon Shirman
 *
 * Implementation of NuPcSpanNurb
 *
 ************************************************************************/

// includes
#include "NuPcSpanNurb.h"
#include "NuSpanNurb.h"
#include "NuKnotArr.h"
#include "ArrTp.h"
#include "NuPointArr.h"
#include "NuThresholds.h"
#include "NuCtrlPhaseI.h"
#include "NuWireFrame.h"
#include "NuWireGcache.h"
#include "NuContext.h"


//
//Constructors
//

XglNuPcSpanNurb::XglNuPcSpanNurb (Xgl_nu_gcache_mode gc_mode1,
				  XglNuWireGcache *gcache,
				  int order1,           // order
				  XglNuPointArr *deboor1,
				                        // deBoor ctrl pts
				  XglFloatArr *fknots1, // knot sequence
				  float tstart1,        // parameter range
				  float tend1)

  : XglNuPcSpan (order1, deboor1, fknots1, tstart1, tend1),
    gc_mode (gc_mode1)

{
   int i;

   // Check whether knot sequence is non-decreasing
   XglNuKnotArr::check_non_dec (*fknots1, XGL_NE_CURV_KNOT_DEC);
   if (ERROR->occured()) goto OVER;
   
   // Check the input
   check_input ();
   if (ERROR->occured()) goto OVER;
   
   // Set up the Bezier pieces
   XglNuPcSpan::set_up_pieces ();
   for (i = 0; i < npieces; i++) 
       pieces[i] = new XglNuSpanNurb;
   
   // Compile the information for traversal
   compile ();
   
   // Set the gcaches for each Bezier piece. If STATIC, set all caches
   // to that one bucket. If combined, each piece has its own cache
   
   if (gc_mode == XGL_NU_GCACHE_STATIC) {
      for (i=0; i < npieces; i++)
	  ((XglNuSpanNurb *) pieces[i])->set_gcache (gcache);
   }
   else if (gc_mode == XGL_NU_GCACHE_COMBINED) {
      for (i=0; i < npieces; i++)
	  ((XglNuSpanNurb *) pieces[i])->set_gcache
	  (WIREFRAME->new_gcache());
   }

   
 OVER:
   
   error_status = ERROR->inq_status();
   ERROR->init_tessellation();
       
}




XglNuPcSpanNurb::~XglNuPcSpanNurb()
{
   // Free up per-patch gcaches
   if (gc_mode == XGL_NU_GCACHE_COMBINED) {
      for (int i=0; i < npieces; i++)
         delete (((XglNuSpanNurb *)pieces[i])->inq_gcache());
   }
}




void
XglNuPcSpanNurb::check_input ()
{
   
   // Check if order is consistent with  # ctrl points and knots

   check_order (order, deboor->inq_dim(),
		knots->sum_multiplicities(),
		XGL_NE_CURV_NCTRL, XGL_NE_CURV_ORDER_INCONSISTENT);


   // Check the validity of parameter range
   check_param_range (XGL_NE_CURV_PARAM_INCONSISTENT);

   // Check whether all rational weights have proper sign
   deboor->check_sign_weights (XGL_NE_CURV_SIGN_WEIGHTS);

   // Check the minimum order
   if (order < 1)
       ERROR->error (XGL_NE_CURV_ORDER_LT_1,
		     "XglNuPcSpanNurb::check_input");

   // Check the maximum order
   if (deboor->inq_rat()) {

      if (order > XGL_NU_MAX_CURV_RAT_ORD)
	 ERROR->error (XGL_NE_CURV_MAX_RAT_ORDER_EXCEEDED,
		       "XglNuPcSpanNurb::check_input");
   }
   else {

      if (order > XGL_NU_MAX_CURV_POLY_ORD)
	 ERROR->error (XGL_NE_CURV_MAX_POLY_ORDER_EXCEEDED,
		       "XglNuPcSpanNurb::check_input");
   }
}






void
XglNuPcSpanNurb::compile ()
{
   // Set up static arrays for CC and LC ctrl points
   STATIC_ARRAY (XglNuCtrlP1Arr, phaseI_arr);

   phaseI_arr.set_curve_surf_dim (FALSE, npieces);

   // General compile
   XglNuPcSpan::compile ();

   
   // Compile each of the pieces (compute derivative bounds)

   phaseI_arr.goto_first();
   for (int i = 0; i < npieces; i++) {
      
      // Set CC and LC storage
      ((XglNuSpanNurb *)pieces[i])->set_cc_lc_ctrl (
			      (XglNuBasisUniBez *) phaseI_arr().cc_ctrl,
			      (XglNuBasisUniBez *) phaseI_arr().lc_ctrl);
			      
      // compile each piece
      ((XglNuSpanNurb *)pieces[i])->compile ();
      if (ERROR->occured()) return;

      // Tell each piece about its position in the B-spline
      float min = (*knots)(i).val;
      float max = (*knots)(i+1).val;
      ((XglNuSpanNurb *)pieces[i])->set_xform (min, max);

      phaseI_arr.goto_next();
   }

}




//
// Tessellate the PcSpan -- tessellate each Bezier piece
//

void
XglNuPcSpanNurb::tessellate (Xgl_nu_gcache_mode gc_mode,
			     XglNuWireGcache *gcache)

{
   
   if (error_status == XGL_NE_NONRECOVERABLE) return;
   
#ifdef XGL_DBG_NURBS
   // Compile the information that changed
   compile();
   if (ERROR->occured()) return;
#endif 
   
   // Find out whether we are dealing with 2d or 3d curves
   Xgl_boolean is_3d = CONTEXT->is_3d();

   XglNuGlobal::init_tessellation ();

   // Initialize tessellation gcaches
   if (gcache) gcache->init (npieces);
   
   // For each piece:
   // Get the step size per Bezier piece, and also whether the
   // piece is trivially clipped
   // Then tessellate if not trivially clipped
   
   for (int i=0; i < npieces; i++) {
      
      XglNuSpanNurb *nspan = (XglNuSpanNurb *) pieces[i];

      // Initialize the tess_chaged flag
      nspan->init_tess_changed ();

      XglNuSpanNurb *left_span = NULL;
      if (i > 0) {
	 
	 if (pieces[i-1]->inq_disjoint() == FALSE)
	    left_span = (XglNuSpanNurb *) pieces[i-1];
      }

      int nsteps;
      Xgl_boolean is_rejected;
	          
      if (is_3d)
	  is_rejected = nspan->pipeline (nsteps, left_span, gc_mode);
      else
	  is_rejected = nspan->pipeline2d (nsteps, left_span, gc_mode);
	  
      nspan->set_num_steps (nsteps, is_rejected);
      nspan->tessellate (is_3d, gc_mode);
	 
   }

   // We are done!

   switch (gc_mode) {

    case XGL_NU_GCACHE_NONE:
    case XGL_NU_GCACHE_DYNAMIC:
      // Flush any polylines to display
      WIREFRAME->flush ();
      break;

    case XGL_NU_GCACHE_COMBINED:
      // Everything has already been done
      break;

    case XGL_NU_GCACHE_STATIC:
      // Shrink-wrap gcache to right size
      gcache->done (); 
      break;

   } // switch
   
}


// 
// Take the wire caches for each span, and create a combined cache 
// (for storage and display)
//
/*
void
XglNuPcSpanNurb::create_combined_gcache (XglNuWireGcache *combined_gcache)

{

   for (int i=0; i < npieces; i++) {

      XglNuSpanNurb *nspan = (XglNuSpanNurb *)pieces[i];

      if (! nspan->inq_rejected())
	  combined_gcache->add_gcache (nspan->inq_gcache());
   }
   
}
*/
   

