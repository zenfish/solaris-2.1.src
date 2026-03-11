/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPcPatch.cc	1.22	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPcPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 15:32:12 1992 by Srikanth Subramaniam
 * Last Modified: Thu Oct 15 18:20:13 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuPcPatch (B-spline class)
 * (compilation and other misc functions)
 *
 * This file also has the member functions of PiecePatchList
 *
 ************************************************************************/


#include "NuPcPatch.h"
#include "NuInPcPatch.h"
#include "NuTrimPcPatch.h"
#include "NuKnotArr.h"
#include "NuPatchArr.h"
#include "NuPcPatchList.h"
#include "NuParamPatch.h"
#include "NuCtrlPatch.h"
#include "NuCtrlCompile.h"
#include "NuBasisBiBez.h"
#include "NuTrimPatch.h"
#include "NuStickyLines.h"
#include "NuStitch.h"
#include "NuSurfPrim.h"
#include "NuSurfGcache.h"
#include "NuTessGcache.h"



// 
// Constructors
// 

XglNuPcPatch::XglNuPcPatch (Xgl_nu_gcache_mode gc_mode1,
			    XglNuTessGcache *gcache,
			    int u_order, int v_order,
			    XglNuPointArr *deboor,
			    XglFloatArr *u_fknots,
			    XglFloatArr *v_fknots,
			    XglNuTrimLoopList *trim_loops, /* = NULL */
			    XglNuSurfPrim *surf_prim1      /* = NULL */
			    )

   : input (NULL), trim (NULL), patches (NULL),
     u_knots (NULL), v_knots (NULL),
     is_trimmed (trim_loops != NULL),
     u_wraparound (FALSE), v_wraparound (FALSE),
     error_status (XGL_NE_NONE),
     iso_param (NULL),
     gc_mode (gc_mode1)

{

   XglNuGlobal::set_curr_piecepatch (this);

   
   // Create the components: knots, input, patches, trim

   XglNuKnotArr::check_non_dec (*u_fknots, XGL_NE_SURF_KNOT_DEC);
   XglNuKnotArr::check_non_dec (*v_fknots, XGL_NE_SURF_KNOT_DEC);
   if (ERROR->occured()) goto OVER;
   
   u_knots = new XglNuKnotArr (u_fknots);
   v_knots = new XglNuKnotArr (v_fknots);

   // Copy the surface primitive info (if it is valid)
   if (surf_prim1 && surf_prim1->is_valid() )
      surf_prim = surf_prim1->new_copy();
   else
      surf_prim = NULL;

   
   // Create components
   
   input = new XglNuInPcPatch (u_order, v_order, deboor,
			       u_knots, v_knots, surf_prim);
      
   trim = new XglNuTrimPcPatch (trim_loops);
   
   patches = new XglNuPatchArr;

   if (ERROR->occured()) goto OVER;

   // Compile the information
   compile ();
   if (ERROR->occured()) goto OVER;
   
   // Set the gcaches for each Bezier patch. If STATIC, set all caches
   // to that one bucket. If combined, each patch has its own cache
   
   if (gc_mode == XGL_NU_GCACHE_STATIC) {
       FOR_ARRAY ((*patches)) 
 	 (*patches)().set_gcache (gcache);
       END_FOR_ARRAY
   }
   else if (gc_mode == XGL_NU_GCACHE_COMBINED) { 
       FOR_ARRAY ((*patches)) 
 	 (*patches)().set_gcache (new XglNuTessGcache);
       END_FOR_ARRAY
   }      

   
OVER:

   // If an error occured during compilation, record the error status in
   // the compiled form of the B-spline.
   error_status = ERROR->inq_status();
   ERROR->init_tessellation();

}



XglNuPcPatch::~XglNuPcPatch ()
{
   
   // Delete PiecePatch components
   DELETE (input);
   DELETE (trim);

   // Delete per-patch tess caches, and the patches themselves

   if (gc_mode == XGL_NU_GCACHE_COMBINED) {
       FOR_ARRAY ((*patches))
          delete (*patches)().inq_gcache();
       END_FOR_ARRAY
   }
   DELETE (patches);

   
   // Delete knot sequences
   DELETE (u_knots);
   DELETE (v_knots);

   // Other data members
   DELETE (iso_param);
   DELETE (surf_prim);
}




// 
// Compile a PiecePatch
// Ask XglNuInPcPatch to compile non-trimming information
// Ask XglNuTrimPcPatch to compile trimming information
// The result is an array of Bezier patches
// Throw away the input and trim components of PiecePatch
//

void
XglNuPcPatch::compile ()

{
  
   // Compile the input: split up into Bezier patches
   input->compile (patches);
   if (ERROR->occured()) return;
      

   // Tell each patch about its position in the B-spline
   FOR_ARRAY2 ((*patches), i, j) {

      float umin = (*u_knots)(i).val;
      float umax = (*u_knots)(i+1).val;
      float vmin = (*v_knots)(j).val;
      float vmax = (*v_knots)(j+1).val;

      (*patches)().param->set_xform (umin, umax, vmin, vmax);

   } END_FOR_ARRAY

       
   // Compile the trimming information and put into the Bezier patches
   // If there is an error in trimming compilation, make the PiecePatch
   // untrimmed (warning messages have been generated during compilation)

   is_trimmed = (trim && trim->is_trimmed());       

   if (is_trimmed) {

      trim->compile (u_knots, v_knots, patches);
      
      if (ERROR->occured()) {
	 ERROR->error (XGL_NE_TRIMCURVE_INVALID, "XglNuPcPatch::compile");
	 ERROR->recover (XGL_NE_IGNORE_TRIMMING);

	 FOR_ARRAY ((*patches))
	     (*patches)().make_complete (XGL_NU_EDGE_INTERNAL,
					 XGL_NU_EDGE_INTERNAL,
					 XGL_NU_EDGE_INTERNAL,
					 XGL_NU_EDGE_INTERNAL);
	 END_FOR_ARRAY
	     
	 is_trimmed = FALSE;
      }
   }
   
   // Check for patch wraparound
   check_wraparound ();
       

   // Compile complete patches in a B-spline. This may result in
   // untrimmed patches becoming trimmed (if there is a degeneracy), or
   // trimmed patches becoming untrimmed (if it consists of a single
   // Vregion that spans the whole patch)
   compile_complete (is_trimmed);
   

   // Deallocate memory that is not need after compilation
   FOR_ARRAY ((*patches)) {
      (*patches)().compile_free ();
   } END_FOR_ARRAY

       
#ifndef XGL_DBG_NURBS
   DELETE (input);
   DELETE (trim);
#endif

}


//
// Check the surface for wraparound in U and/or V directions.
// It is done by comparing the first and the last row/column of the
// Bezier pieces
//
void
XglNuPcPatch::check_wraparound ()
{
   int i, k;
   XglNuCtrlCompile *first, *last;
   XglNuBasisBiBez *first_ctrl, *last_ctrl;
   float eps;

   // Get the patch orders
   patches->goto_first();
   int u_order = (*patches)().ctrl->ctrl_compile->inq_mc_ctrl()->u_order();
   int v_order = (*patches)().ctrl->ctrl_compile->inq_mc_ctrl()->v_order();

   // Check for U wraparound
   for (i = 0; i < patches->inq_dim_j(); i++) {

      first = (*patches)(0,i).ctrl->ctrl_compile;
      last = (*patches)(patches->inq_dim_i()-1,i).ctrl->ctrl_compile;
      first_ctrl = first->inq_mc_ctrl();
      last_ctrl = last->inq_mc_ctrl();

      // Get the extent of the patches
      eps = XGL_MIN (first->inq_extent(), last->inq_extent()) * 1e-6;
      
      for (k = 0; k < v_order; k++) {

	 if (! (*first_ctrl)(0,k).is_equal ((*last_ctrl)(u_order-1,k), eps))
	    goto V_wrapcheck;
      }
   }
   u_wraparound = TRUE;

V_wrapcheck:
	 
   // Check for V wraparound
   for (i = 0; i < patches->inq_dim_i(); i++) {

      first = (*patches)(i,0).ctrl->ctrl_compile;
      last = (*patches)(i,patches->inq_dim_j()-1).ctrl->ctrl_compile;
      first_ctrl = first->inq_mc_ctrl();
      last_ctrl = last->inq_mc_ctrl();
      
      // Get the extent of the patches
      eps = XGL_MIN (first->inq_extent(), last->inq_extent()) * 1e-6;
      
      for (k = 0; k < u_order; k++) {

	 if (! (*first_ctrl)(k,0).is_equal ((*last_ctrl)(k,v_order-1), eps))
	    return;
      }
   }
   v_wraparound = TRUE;
}



//
// Compile complete patches in B-spline. This routine basically does 3 things:
//
// 1. For untrimmed patches of untrimmed B-splines, set border edges if they
//    lie on the B-spline boundaries
// 2. For untrimmed patches that have a degeneracy, trim away the degenerate
//    portions (resulting in the patch becoming TRIMMED)
// 3. For trimmed patches that have only one TVregion that spans the entire
//    patch, make the patch UNTRIMMED and set appropriate border edges
//

void
XglNuPcPatch::compile_complete (Xgl_boolean bspline_is_trimmed)

{

   Xgl_nu_edge_flag l_edge, r_edge, t_edge, b_edge;
   
   FOR_ARRAY2 ((*patches), i, j) {

      switch ((*patches)().inq_type()) {

       case XGL_NU_EMPTY: // Do nothing
	 continue;

       case XGL_NU_COMPLETE: { // Set border edges. Trim away degeracies
	 
	 l_edge = r_edge = t_edge = b_edge = XGL_NU_EDGE_INTERNAL;

	 if (! bspline_is_trimmed) {
	    if (i== 0) l_edge = XGL_NU_EDGE_EXTERNAL_ON;
	    if (i == patches->inq_dim_i()-1) r_edge = XGL_NU_EDGE_EXTERNAL_ON;
	    if (j == patches->inq_dim_j()-1) t_edge = XGL_NU_EDGE_EXTERNAL_ON;
	    if (j == 0) b_edge = XGL_NU_EDGE_EXTERNAL_ON;
	 }
      
	 if ((*patches)().ctrl->has_degeneracy())
	    (*patches)().make_trimmed (l_edge, r_edge, t_edge, b_edge);

	 else
	    (*patches)().param->set_border_edges (l_edge, r_edge,
						  t_edge, b_edge);
	 break;
	 
      }; // case XGL_NU_COMPLETE

	 
      case XGL_NU_TRIMMED: { // Make UNTRIMMED if 1 complete TVregion

	 if ((*patches)().trim->is_complete_tvregion (l_edge, r_edge,
						      t_edge, b_edge))
	    (*patches)().make_complete (l_edge, r_edge, t_edge, b_edge);
	 break;
	 
      }; // case XGL_NU_TRIMMED


       case XGL_NU_PATCH_UNKNOWN:
       default:
	 break;
	 
     } // switch (patch type)

      
   } END_FOR_ARRAY // (*patches)

	 
} // compile_complete





//
// Set isoparametric characteristics
// During traversal, the isoparametric characteristics of the surface can be
// set. One can define a given number of iso lines uniformly distributed over
// the entire B-spline or over each patch.
// When this info changes, the XglNuPieceNuPatch.has to transmit to each of its
// Patches, info about the "sticky" lines that pass through it.
//

static float
XgliNuStepCeil (float val, float step)
{
   return step * int (val/step - XGL_NU_EPSILON_X_2 + 1);
}

static float
XgliNuStepFloor (float val, float step)
{
   return step * int (val/step + XGL_NU_EPSILON_X_2);
}

void
XglNuPcPatch::set_iso_param (Xgl_nu_iso_param *iso_param1)

{
   // Initialize all patches to reset tess_changed
   FOR_ARRAY ((*patches))
       if (! (*patches)().inq_type() == XGL_NU_EMPTY)
          (*patches)().param->set_tess_changed (FALSE);
   END_FOR_ARRAY
       
   // Dont have to update if iso-param info did not change

   if (! iso_param && ! iso_param1)
       return;

   if (iso_param && iso_param1) {

      if (iso_param->type == iso_param1->type &&
	  iso_param->u_num == iso_param1->u_num &&
	  iso_param->v_num == iso_param1->v_num)

	  return;
   }
      

   // Set iso-param to new info
   
   DELETE (iso_param);
   if (iso_param1) {
      iso_param = new Xgl_nu_iso_param;
      *iso_param = *iso_param1;
   }
   else
       iso_param = NULL;
       

   // Initialize the sticky lines for each patch

   float u_step, v_step;
   
   if (iso_param) {
      u_step = 1./(iso_param->u_num - 1);
      v_step = 1./(iso_param->v_num - 1);
   }


   FOR_ARRAY2 ((*patches), i, j) {
      if ((*patches)().inq_type() == XGL_NU_EMPTY)
	  continue;
	  
      (*patches)().param->set_tess_changed (TRUE);
      
      XglNuStickyLines *sticky = (*patches)().param->inq_sticky();

      if (! iso_param)
	 sticky->set_exists (FALSE);

      else if (iso_param->type == XGL_ISO_CURVE_BETWEEN_KNOTS) {

	 sticky->set_data (u_step, 0., v_step, 0.);
      }

      else if (iso_param->type == XGL_ISO_CURVE_BETWEEN_LIMITS) {
	 
	 float umin = (*u_knots)(i).val;
	 float umax = (*u_knots)(i+1).val;
	 float vmin = (*v_knots)(j).val;
	 float vmax = (*v_knots)(j+1).val;
	 
	 float sticky_u_first = XgliNuStepCeil (umin, u_step);
	 float sticky_v_first = XgliNuStepCeil (vmin, v_step);
	 
	 float u_scale = 1./(umax - umin);
	 float v_scale = 1./(vmax - vmin);

	 sticky->set_data (u_step * u_scale,
			   (sticky_u_first - umin) * u_scale,
			   v_step * v_scale,
			   (sticky_v_first - vmin) * v_scale);
      }
      

   } END_FOR_ARRAY // patches


} // set_isoparam



// 
// List of PiecePatches
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuPcPatchList, XglNuSurfGcache);



// 
// These functions are used for testing NURBS
// 

#ifdef XGL_DBG_NURBS

XglNuPatch *
XglNuPcPatch::get_patch (int patchnum)
{
    return (&(*patches)(patchnum));
}




//
// Write out a list of XglNuPcPatch's 
//

void
XglNuPcPatchList::sof_write (ofstream& outf, int trim)
{
    FOR_ITEMLIST (THIS)
	THIS()->inq_piecepatch()->sof_write (outf, trim);
    END_FOR_ITEMLIST
}


//
// Write a XglNuPcPatch to a file
//

void
XglNuPcPatch::sof_write (ofstream& outf, int trim_flag)
{
    outf << "{nurbsurface" << endl;

    input->sof_write (outf);
    if (trim_flag) trim->sof_write (outf);

    outf << "}" << endl;
    
}


void
XglNuPcPatch::inq_stats (Xgl_boolean& is_trimmed1, int& npatches)
{
   is_trimmed1 = is_trimmed;
   npatches = patches->inq_dim();
}

#endif /* XGL_DBG_NURBS */
