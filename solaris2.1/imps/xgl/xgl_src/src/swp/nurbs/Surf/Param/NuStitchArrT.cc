/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuStitchArrT.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStitchArrT.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Nov 26 12:23:28 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 11 11:13:58 1992 by Srikanth Subramaniam
 *
 * Phase II:
 *
 * Triangulate a stitching strip. We are given an array of iso-values
 * along a patch boundary and their stitch-types (A, B or C).
 *    A - iso-value came from patch A
 *    B - iso-value came from patch B
 *    C - iso-value occurs in both sides (duplicate)
 *
 * This algorithm generates sendA/B calls to triangulate
 *
 ************************************************************************/

// includes

#include "NuStitchArr.h"
#include "NuOutPtArr.h"
#include "NuCtrlPatch.h"
#include "NuGenTriStrip.h"
#include "NuDebug.h"



// 
// Tessellate a stitching strip
//
// Points of type STITCH_A are sent using sendA, and STITCH_B using sendB.
// Points of type STITCH_C are sent as sendA or sendB depending on the next
// point. Consecutive STITCH_C points are ignored, bcos the region between
// them does not lie in the significant region
//

void
XglNuStitchArr::tessellate (XglNuPatch *patch)

{

   // Using the float values of the stitching points, set the param space
   // points of the output array. Using these param values, ask the patch to
   // evaluate the array

   XglNuOutPtRowCol *out_pts;
   set_param (out_pts);
   patch->ctrl->eval (out_pts);


   // Now we need to send the points
   
   GENTRISTRIP->init_proc (TRUE);

   
   int i = 0;
   do {
      
      switch (THIS(i).type) {

       // A or B. SendA or sendB
 	 
       case XGL_NU_STITCH_A:
	 (*out_pts)(i).send (XGL_NU_GTS_SEND_A);
	 break;

       case XGL_NU_STITCH_B:
	 (*out_pts)(i).send (XGL_NU_GTS_SEND_B);
	 break;

       // C: duplicate
	 
       case XGL_NU_STITCH_C:

	 // Last one. sendA it, and close off strip.
	 
	 if ( i == inq_dim()-1 ) {

	    (*out_pts)(i).send (XGL_NU_GTS_SEND_A);
	    GENTRISTRIP->submit_proc ();
	    break;
	 }

	 // If next one is also C, close off strip, and start new one.
	 
	 if ( THIS(i+1).type == XGL_NU_STITCH_C ) {

	    (*out_pts)(i).send (XGL_NU_GTS_SEND_A);
	    GENTRISTRIP->submit_proc ();
	    GENTRISTRIP->init_proc (TRUE);
	    
	    // Skip any more consecutive C points
	    
	    do {
	       if ( ++i == inq_dim() - 1 ) break;
	    } while ( THIS(i+1).type == XGL_NU_STITCH_C );

	    if ( i == inq_dim() - 1 ) break;
	 }
	    

	 // Current one is C. Depending on next one, send it as sendA or
	 // sendB
	 
	 if ( THIS(i+1).type == XGL_NU_STITCH_A ) {
	     (*out_pts)(i).send (XGL_NU_GTS_SEND_B);
	     GENTRISTRIP->submit_proc ();
	     GENTRISTRIP->init_proc (TRUE);
	     (*out_pts)(i).send (XGL_NU_GTS_SEND_B);
	 }
	 else {
	     (*out_pts)(i).send (XGL_NU_GTS_SEND_A);
	     GENTRISTRIP->submit_proc ();
	     GENTRISTRIP->init_proc (TRUE);
	     (*out_pts)(i).send (XGL_NU_GTS_SEND_A);
	 }
		     
	 break;
	 
      } // switch (A, B or C)

      
   } while ( ++i < inq_dim() );

   
#ifdef XGL_DBG_NURBS
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_NO);
#endif XGL_DBG_NURBS
   
} // tessellate








// 
// Given an array of stitching points, set the parameter space points for
// an array of evaluation points.
//

void
XglNuStitchHoriArr::set_param (XglNuOutPtRowCol *& out_pts)
{
   // Maintain a static row of outpoints
   STATIC_ARRAY (XglNuOutPtRow, out_row);
   out_pts = & out_row;

   // Set the param point of the array according to the stitching float
   // values
   
   out_pts->set_dim (inq_dim());

   out_pts->goto_first();
   FOR_ARRAY (THIS) {
      (*out_pts)().set_param (THIS().val, 0.);
      out_pts->goto_next();
   } END_FOR_ARRAY
   

#ifdef XGL_DBG_NURBS
   // Used for "stretching" degenerate triangles in the param space window
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_HORIZONTAL);
#endif XGL_DBG_NURBS
   
}



void
XglNuStitchVertArr::set_param (XglNuOutPtRowCol *& out_pts)
{
   // Maintain a static column of outpoints
   STATIC_ARRAY (XglNuOutPtCol, out_col);
   out_pts = & out_col;

   // Set the param point of the array according to the stitching float
   // values
   
   out_pts->set_dim (inq_dim());

   out_pts->goto_first();
   FOR_ARRAY (THIS) {
      (*out_pts)().set_param (0., THIS().val);
      out_pts->goto_next();
   } END_FOR_ARRAY

       
#ifdef XGL_DBG_NURBS
   // Used for "stetching" degenerate triangles in the param space window
   NURBSDEBUG->set_param_stitch (PARAM_STITCH_VERTICAL);
#endif XGL_DBG_NURBS
   
}




