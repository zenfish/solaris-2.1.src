/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPatch.cc	1.19	92/10/02 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 10:00:47 1992 by Srikanth Subramaniam
 * Last Modified: Mon Oct 19 10:22:12 1992 by Leon Shirman
 *
 * Implementation of XglNuPatch class
 *
 ************************************************************************/


// includes
#include <new.h>
#include "NuPatch.h"
#include "NuPatchArr.h"
#include "NuCtrlPatch.h"
#include "NuParamPatch.h"
#include "NuTrimPatch.h"
#include "NuTrimCompile.h"
#include "NuSubPatch.h"
#include "NuStitch.h"
#include "NuOutPoint.h"
#include "NuDebug.h"
#include "NuSurfGcache.h"
#include "NuContext.h"
#include "NuTessGcache.h"



// 
// constructor: create the components
// 

XglNuPatch::XglNuPatch ()
   : type (XGL_NU_COMPLETE), 
     ctrl (NULL), param (NULL), trim (NULL),
     gcache (NULL)

{
   // XglNuPatch subdivision
   subpatches = new XglNuSubPatch (this, TRUE);

   // Allocate patch components
   ctrl = new XglNuCtrlPatch (this);
   param = new XglNuParamPatch (this);

   // Trim component is allocated during compilation (only for
   // those patches which are trimmed)
   
}




// 
// Construct a subdivided patch, given the original parent patch
// 

XglNuPatch::XglNuPatch (XglNuPatch *orig)
   : ctrl (NULL), param (NULL), trim (NULL), gcache (NULL)
{
   subpatches = new XglNuSubPatch (this, FALSE);

   // Allocate three components
   ctrl = new XglNuCtrlPatch (this);
   param = new XglNuParamPatch (this);

   if (orig->trim != NULL)
       trim = new XglNuTrimPatch (this);

   set_type (orig->inq_type());
   
}



XglNuPatch::~XglNuPatch()
{
   DELETE (ctrl);
   DELETE (param);
   DELETE (trim);
   DELETE (subpatches);
}



// 
// Set the type of the patch during compilation to one of the following:
//    XGL_NU_EMPTY, XGL_NU_TRIMMED, XGL_NU_COMPLETE
//

void
XglNuPatch::set_type (Xgl_nu_patch_tp type1)
{
   type = type1;

   if (type == XGL_NU_TRIMMED && ! trim)
       trim = new XglNuTrimPatch (this);
}


   

// 
// Make a COMPLETE patch TRIMMED, or vice-versa
// 

void
XglNuPatch::make_trimmed (Xgl_nu_edge_flag l_edge,
			  Xgl_nu_edge_flag r_edge,
			  Xgl_nu_edge_flag t_edge,
			  Xgl_nu_edge_flag b_edge)
{
   if (type != XGL_NU_COMPLETE)
       return;
   
   set_type (XGL_NU_TRIMMED);
   trim->create_complete_tvregion (l_edge, r_edge, t_edge, b_edge);
   trim->compile_tvregions ();
}


void
XglNuPatch::make_complete (Xgl_nu_edge_flag l_edge,
			   Xgl_nu_edge_flag r_edge,
			   Xgl_nu_edge_flag t_edge,
			   Xgl_nu_edge_flag b_edge)
{
   if (type != XGL_NU_TRIMMED)
       return;

   set_type (XGL_NU_COMPLETE);
   DELETE (trim);

   param->set_border_edges (l_edge, r_edge, t_edge, b_edge);
   param->inq_stitch()->reset();

   static const Xgl_nu_patch_tp complete_border_types[4] =
       { XGL_NU_COMPLETE, XGL_NU_COMPLETE,
	 XGL_NU_COMPLETE, XGL_NU_COMPLETE };

   Xgl_nu_patch_tp *border_types = param->get_border_types();
   ARRCPY (Xgl_nu_patch_tp, 4, border_types, complete_border_types);
   
}



// 
// Free up space after compilation of patch
// 

void
XglNuPatch::compile_free ()
{

   switch (type) {

    case XGL_NU_COMPLETE:
      DELETE (trim);
      break;

    case XGL_NU_TRIMMED:
      DELETE (trim->trim_compile);
      break;

    case XGL_NU_EMPTY:

      DELETE (trim);

#ifndef XGL_DBG_NURBS
      DELETE (ctrl);
      DELETE (param);
      DELETE (gcache);
#endif
      break;

    case XGL_NU_PATCH_UNKNOWN:
    default:
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuPatch::compile_free",
		    "unknown patch type");

   } // switch (type)
   
}





// 
// Tessellate a patch. If patch is subdivided, tessellate each subpatch.
// Delegate to XglNuParamPatch if patch is complete, or to
// XglNuTrimPatch if patch
// is trimmed. Then perform stitching (if any)
//
				      
void
XglNuPatch::tessellate ()

{
   Xgl_nu_gcache_mode gc_mode = CONTEXT->inq_gc_mode();
   
   // Empty, rejected, or combined - dont do anything
   if (param->inq_rejected() || inq_type() == XGL_NU_EMPTY ||
       param->inq_combined() )
	   return;


   // Check if the patch has silhouette edges
   // If there are, no COMBINED gcaching will be done
   Xgl_boolean do_silh_edge = (CONTEXT->do_silh_edge() &&
      (ctrl->inq_viewflags() & XGLI_PROCESS_FLAG_SIL_EDGE));
   
   // If gcache mode is COMBINED, and if we can reuse tess gcache, do it
   if ((gcache != NULL) && (gc_mode == XGL_NU_GCACHE_COMBINED) &&
       ! param->inq_tess_changed() && ! do_silh_edge) {

      gcache->tessellate (ctrl->inq_viewflags());
      return;
   }

   
   // No subdivision - Tessellate a trimmed or untrimmed patch

  if (! subpatches->is_subdiv()) {
      
     // Set some global vars - aha
     XglNuOutPoint::set_patch (this);

     // Don't cache if COMBINED and there are silhouette edges
     if (gc_mode == XGL_NU_GCACHE_COMBINED) {
	if (do_silh_edge)
	   XglNuTessGcache::set_curr_gcache (NULL);
	else {
	   if (gcache != NULL)
	      gcache->init (1);
	   XglNuTessGcache::set_curr_gcache (gcache);
	}
     }
     else
	XglNuTessGcache::set_curr_gcache (gcache);
     
     if (inq_type() == XGL_NU_COMPLETE)
	 param->tessellate();
     else
	 trim->tessellate();
     
     // Do the stitching
     param->tessellate_stitch();

     // If a tess cache has been created this time, render it.
     if ((gcache != NULL) && (gc_mode == XGL_NU_GCACHE_COMBINED) &&
	 ! do_silh_edge)
	    gcache->tessellate (ctrl->inq_viewflags());
  }


   // If patch is subdivided, (recursively) tessellate the sub-patches,
   // and perform stitching for the whole patch
   
   else { // if (subpatches->is_subdiv())

      // Cache tess only if STATIC. If COMBINED, not worth caching.
      
      if (gc_mode == XGL_NU_GCACHE_COMBINED)
	  XglNuTessGcache::set_curr_gcache (NULL);
      else
	  XglNuTessGcache::set_curr_gcache (gcache);
	  
      subpatches->tessellate ();

      // initialize the tessellation if stitching exists
      if (param->inq_stitch()->inq_exists()) {
	 XglNuOutPoint::set_patch (this);
	 ctrl->init_tessellation (FALSE, FALSE);
	 param->tessellate_stitch ();
      }
      subpatches->reset ();

   }

   
   // Right-size tessellation caches
   if ((gcache != NULL) && (gc_mode == XGL_NU_GCACHE_COMBINED))
       gcache->done ();
   

#ifdef XGL_DBG_NURBS
   // Draw the yellow lines around the patch
   NURBSDEBUG->patch_bnd_draw (param);
#endif

}





// 
// These are member functions of PatchArray
// 

void
XglNuPatchArr::set_dim (int dim_i, int dim_j)
{

   // Destroy existing elements
   if (store) {
      XglNuPatch *patches = (XglNuPatch *)store;
      DELETE_ARRAY (patches);
      store = NULL;
   }
   
   // Initialize (call constructors for each XglNuPatch)
   store = (char *) new XglNuPatch [dim_i * dim_j];
   nchars = dim_i * dim_j * sizeof (XglNuPatch);

   // Set the array dimensions, but don't allocate (it's already been done)
   XglArr::set_dim (sizeof(XglNuPatch), dim_i, dim_j);
}



XglNuPatchArr::~XglNuPatchArr()
{
   // Destroy the total array of patches
   XglNuPatch *patches = (XglNuPatch *)store;
   DELETE_ARRAY (patches);
   store = NULL;
}





