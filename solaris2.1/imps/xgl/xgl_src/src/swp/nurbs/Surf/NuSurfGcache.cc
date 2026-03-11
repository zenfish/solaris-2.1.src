/************************************************************************
 *
 * File: NuSurfGcache.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Aug 20 14:07:28 1992 by Leon Shirman
 * Last Modified: Fri Oct  2 14:09:42 1992 by Srikanth Subramaniam
 *
 * Implementation of surface gcaches
 *
 ************************************************************************/

#pragma ident "@(#)NuSurfGcache.cc	1.1 92/08/26 SMI"

#include "NuSurfGcache.h"
#include "NuPcPatch.h"
#include "NuPointArr.h"
#include "ArrTp.h"
#include "NuContext.h"
#include "NuTessGcache.h"



//
// Constructors
//

XglNuSurfGcache::XglNuSurfGcache (Xgl_gcache_nurbs_mode gc_mode1, // cache type
			 int u_order, int v_order,      // orders
			 XglNuPointArr *deboor,         // DeBoor control pts
			 XglFloatArr *u_fknots,         // knot vectors in U,V
			 XglFloatArr *v_fknots,
			 XglNuTrimLoopList *trim_loops, // List of trim loops
			 XglNuSurfPrim *surf_prim,      // Special surface info
			 Xgl_boolean from_gcache)       // Called from gcache?
   
   : gcache (NULL)
{

   // Set the proper gcache type
   if (from_gcache)
      // Need to do explicit enum type casting here
      gc_mode = (Xgl_nu_gcache_mode) gc_mode1;
   else
      gc_mode = XGL_NU_GCACHE_NONE;

   CONTEXT->set_gc_mode (gc_mode);

   // Create a tessellation cache for STATIC mode
   gcache = (gc_mode == XGL_NU_GCACHE_STATIC) ?
       new XglNuTessGcache : NULL;

   // Create a view-independent cache
   piecepatch = new XglNuPcPatch (gc_mode, gcache,
				  u_order, v_order, deboor,
				  u_fknots, v_fknots,
				  trim_loops, surf_prim);

   // If static gcaching is used, tessellate the piecepatch
   // and then delete it
   if (gc_mode == XGL_NU_GCACHE_STATIC) {
      piecepatch->tessellate (gc_mode, gcache);

#ifndef XGL_DBG_NURBS      
      DELETE (piecepatch);
#endif /*XGL_DBG_NURBS*/
      
   } // if (STATIC)

}


XglNuSurfGcache::~XglNuSurfGcache ()
{
   DELETE (piecepatch);
   DELETE (gcache);
}



//
// Tessellate.  If gcache mode is static, just display gcache, else
// call piecespan's tessellate.
//

void
XglNuSurfGcache::tessellate ()
{
   
   if (gc_mode == XGL_NU_GCACHE_STATIC)
       gcache->tessellate (XGLI_PROCESS_FLAG_ALL);
   else
       piecepatch->tessellate (gc_mode, gcache);
}				  


