/************************************************************************
 *
 * File: NuCurveGcache.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Aug 18 10:43:53 1992 by Leon Shirman
 * Last Modified: Fri Oct  2 14:09:28 1992 by Srikanth Subramaniam
 *
 * Implementation of curve gcaches
 *
 ************************************************************************/

#pragma ident "@(#)NuCurveGcache.cc	1.12 92/10/23 SMI"

#include "NuCurveGcache.h"
#include "NuPcSpanNurb.h"
#include "NuPointArr.h"
#include "ArrTp.h"
#include "NuWireFrame.h"
#include "NuWireGcache.h"


//
// Constructors
//

XglNuCurveGcache::XglNuCurveGcache (Xgl_gcache_nurbs_mode gc_mode1, // type
				    const int order1, 		 // order
				    XglNuPointArr *deboor1,	 // deBoor pts
				    XglFloatArr *fknots1, 	 // Knot seq.
				    float tstart1,	         // Param range
				    float tend1,
				    Xgl_boolean from_gcache)
   : gcache (NULL)
{

   // Set the proper gcache type
   if (from_gcache)
      // Need to do explicit enum type casting here
      gc_mode = (Xgl_nu_gcache_mode) gc_mode1;
   else
      gc_mode = XGL_NU_GCACHE_NONE;
   
   // Create tessellation cache if needed
   // If static, this gcache will be the owner, and the Spans will simply
   // add to this. In case of combined, each patch maintains a separate
   // gcache. At rendering time, these gcaches are combined into one
   // (without copying).
   
   if (gc_mode == XGL_NU_GCACHE_STATIC)
       gcache = WIREFRAME->new_gcache (TRUE);
   else if (gc_mode == XGL_NU_GCACHE_COMBINED)
       gcache = WIREFRAME->new_gcache (FALSE);
   else
       gcache = NULL;

   
   // Create a view-independent PieceSpan class
   piecespan = new XglNuPcSpanNurb (gc_mode, gcache,
				    order1, deboor1, fknots1,
				    tstart1, tend1);

   
   // If static gcaching is used, tessellate piecespan, consolidate
   // the tessellation into a WireGcache, and then delete the piecespan
   
   if (gc_mode == XGL_NU_GCACHE_STATIC) {

      piecespan->tessellate (gc_mode, gcache);

#ifndef XGL_DBG_NURBS      
      DELETE (piecespan);
#endif /*XGL_DBG_NURBS*/
      
   } // if STATIC
   
}



XglNuCurveGcache::~XglNuCurveGcache ()
{
   DELETE (piecespan);
   DELETE (gcache);
}



//
// Tessellate.  If gcache mode is static, just display polylines; else
// call piecespan's tessellate.
//

void
XglNuCurveGcache::tessellate ()
{
   
   if (gc_mode == XGL_NU_GCACHE_STATIC)
       gcache->tessellate (XGLI_PROCESS_FLAG_ALL);
   else
       piecespan->tessellate (gc_mode, gcache);

}
      
