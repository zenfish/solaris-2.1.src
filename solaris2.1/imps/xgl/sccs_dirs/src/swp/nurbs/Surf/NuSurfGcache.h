#ifndef XGLI_NUSURFGCACHE_H
#define XGLI_NUSURFGCACHE_H

/************************************************************************
 *
 * File: NuSurfGcache.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Aug 20 13:55:05 1992 by Leon Shirman
 * Last Modified: Fri Oct  2 14:09:33 1992 by Srikanth Subramaniam
 *
 * Surface gcache object
 *
 ************************************************************************/

#pragma ident "@(#)NuSurfGcache.h	1.6 92/10/23 SMI"

#include "NuGeomUtil.h"

class XglNuPointArr;
class XglFloatArr;
class XglNuTrimLoopList;
class XglNuSurfPrim;
class XglNuPcPatch;
class XglNuPatch;
class XglNuTessGcache;



class XglNuSurfGcache {

 public:

   // Constructors

   XglNuSurfGcache (Xgl_gcache_nurbs_mode gc_mode1,    // cache type
		    int u_order, int v_order,          // orders
	            XglNuPointArr *deboor,             // DeBoor control points
		    XglFloatArr *u_fknots,             // knot vectors in U,V
		    XglFloatArr *v_fknots,
		    XglNuTrimLoopList *trim_loops = NULL,// List of trim loops
		    XglNuSurfPrim *surf_prim = NULL,   // Special surface info
		    Xgl_boolean from_gcache = TRUE);   // Called from gcache?

   virtual ~XglNuSurfGcache ();

   
   // tessellate
   void tessellate ();

   // inquire piecepatch
   XglNuPcPatch *inq_piecepatch () { return piecepatch; };

 protected:

   Xgl_nu_gcache_mode gc_mode;                    // type of gcache

   XglNuPcPatch *piecepatch;                      // PiecePatch
   XglNuTessGcache *gcache;                       // tessellation cache

   friend class XglNuDevice;
};

#endif /* XGLI_NUSURFGCACHE_H */
