/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTessGcache.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTessGcache.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Aug 26 16:28:40 1992 by Srikanth Subramaniam
 * Last Modified: Sun Oct 18 16:19:42 1992 by Leon Shirman
 *
 * Implementation of XglNuTessGcache
 *
 ************************************************************************/

#pragma ident "@(#)NuTessGcache.cc	1.9 92/10/23 SMI"


#include "NuTessGcache.h"
#include "NuWireGcache.h"
#include "NuQuadGcache.h"
#include "NuTriGcache.h"
#include "NuWireFrame.h"
#include "NuQuadMesh.h"
#include "NuGenTriStrip.h"
#include "NuThresholds.h"



// 
// Ctrs
// 

XglNuTessGcache::XglNuTessGcache (Xgl_boolean owner_tess /* = TRUE */)
   : wcache (NULL), qcache (NULL), tcache (NULL)
{
   wcache = WIREFRAME->new_gcache (owner_tess);
   qcache = QUADMESH->new_gcache (owner_tess);
   tcache = GENTRISTRIP->new_gcache (owner_tess);
}


XglNuTessGcache::~XglNuTessGcache ()
{
   DELETE (wcache);
   DELETE (qcache);
   DELETE (tcache);
}



// 
// Dump to screen
// 

void
XglNuTessGcache::tessellate (int view_flags)
{
   wcache->tessellate(view_flags);
   qcache->tessellate(view_flags);
   tcache->tessellate(view_flags);
}



void
XglNuTessGcache::init (int num_patches)
{
   // There will be at most one quadmesh per patch
   qcache->init (num_patches);

   // NuGenTriStrip tries to put all caches into triangle list!
   tcache->init (1);

   // Very rough guess at the # of iso-lines
   // Totally hackish. But tess cache memory management should
   // take care of creating right # ptrs.
   
   int ave_eval_num = (XGL_NU_MAX_EVAL_NUM / 2);
   int estim_num_iso_lines = num_patches * ave_eval_num * ave_eval_num;
   
   wcache->init (estim_num_iso_lines);

}


// 
// Combine many gcaches into one gcache (for static tessellation)
// 

void
XglNuTessGcache::add_gcache (XglNuTessGcache *gcache)
{
   wcache->add_gcache (gcache->wcache);
   qcache->add_gcache (gcache->qcache);
   tcache->add_gcache (gcache->tcache);
}



// 
// Right-size tess caches (called after tessellation is done)
// 

void
XglNuTessGcache::done ()
{
   wcache->done ();

// TODO: uncomment   
//   qcache->done ();
//   tcache->done ();
   
}

   

// 
// Set the current caches for sub-primitives. The cache may be NULL.
// Sub-primitives are WIREFRAME, QUADMESH, and GENTRISTRIP
// 

//static
void
XglNuTessGcache::set_curr_gcache (XglNuTessGcache *gcache)
{
   
   if (gcache) {

      WIREFRAME->set_curr_gcache   (gcache->wcache);
      QUADMESH->set_curr_gcache    (gcache->qcache);
      GENTRISTRIP->set_curr_gcache (gcache->tcache);
   }
   else {

      WIREFRAME->set_curr_gcache   (NULL);
      QUADMESH->set_curr_gcache    (NULL);
      GENTRISTRIP->set_curr_gcache (NULL);
   }

}
   

