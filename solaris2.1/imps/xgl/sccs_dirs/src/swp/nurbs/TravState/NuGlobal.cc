/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuGlobal.cc	1.16	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGlobal.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Sep 13 11:14:19 1992 by Srikanth Subramaniam
 * Last Modified: Wed Oct 14 16:16:10 1992 by Srikanth Subramaniam
 *
 * Implementation of NurbsGlobal
 *
 ************************************************************************/

// includes
#include "NuGlobal.h"
#include "NuContext.h"
#include "NuError.h"
#include "NuPrimitive.h"
#include "NuDebug.h"
#include "Arr.h"
#include "Isqrt.h"
#include "NuGenTriStrip.h"
#include "NuWireFrame.h"
#include "NuWireGcache.h"
#include "NuTriGcache.h"
#include "NuQuadGcache.h"


// init static vars

XglNuContext *XglNuGlobal::context = NULL;
XglNuPrimitive *XglNuGlobal::primitive = NULL;
XglNuError *XglNuGlobal::error = NULL;
XglNuPcPatch *XglNuGlobal::curr_piecepatch = NULL;

#ifdef XGL_DBG_NURBS
XglNuDebug *XglNuGlobal::debug = NULL;
#endif XGLDBG_NURBS


// 
// Open NURBS. Basically create an instance of the global classes
// 

void
XglNuGlobal::open (XglNuContext *ctx,
		   XglNuError *err,
		   XglNuGenTriStrip *g, XglNuQuadMesh *q, XglNuWireFrame *w)
		   
{
   context = ctx;
   error = err;
   
   primitive = new XglNuPrimitive (g, q, w);

   // Initialize the inverse square root table
   XglIsqrt::init_inv_sqrt_table(15,16);

} // open



#ifdef XGL_DBG_NURBS
// 
// DEBUG mode. Override global components with instances of respective
// derived classes (which do specialized things for debugging)
//

void
XglNuGlobal::set_components (XglNuContext *context1,
			     XglNuGenTriStrip *g,
			     XglNuQuadMesh *q,
			     XglNuWireFrame *w,
			     XglNuError *error1,
			     XglNuDebug *debug1)
{
   // Delete previous instances, and set to new ones

   DELETE (context);
   context = context1;
   
   DELETE (primitive);
   primitive = new XglNuPrimitive (g, q, w);

   DELETE (error);
   error = error1;

   DELETE (debug);
   debug = debug1;
			     
}			     
#endif XGL_DBG_NURBS


// 
// Set up for tessellation. Call this one for every tessellation
// 

void
XglNuGlobal::init_tessellation (XglNuPcPatch *piecepatch)
{
   set_curr_piecepatch (piecepatch);
   
   context->init_tessellation (piecepatch);
   error->init_tessellation ();
}

void
XglNuGlobal::init_tessellation ()
{
   context->init_tessellation ();
   error->init_tessellation ();
}

void
XglNuGlobal::finish_tessellation ()
{
   GENTRISTRIP->flush();
   WIREFRAME->flush();
}


// 
// Close down NURBS system. Deallocate all global variables.
// 

void
XglNuGlobal::close ()

{
   XglArr::static_delete ();
   
   DELETE (context);
   DELETE (primitive);
   DELETE (error);

#ifdef XGL_DBG_NURBS   
   DELETE (debug);
#endif XGL_DBG_NURBS
   
}


   

// 
// Dtr for cache objects
// 

XglNuWireGcache::~XglNuWireGcache ()
{
}


XglNuTriGcache::~XglNuTriGcache ()
{
}


XglNuQuadGcache::~XglNuQuadGcache ()
{
}
