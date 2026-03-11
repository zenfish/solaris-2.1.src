#ifndef XGLI_NUQUADGCACHE_H
#define XGLI_NUQUADGCACHE_H

/************************************************************************
 *
 * File: NuQuadGcache.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Aug 21 10:13:59 1992 by Leon Shirman
 * Last Modified: Sun Oct 18 16:19:28 1992 by Leon Shirman
 *
 * This class caches the output of the XglNuQuadMesh object. ie: it
 * caches NURBS tessellation. This is an abstract class. There could be
 * several implementations of it by creating derived classes.
 *
 ************************************************************************/

#pragma ident "@(#)NuQuadGcache.h	1.10 92/10/23 SMI"

// includes
#include "NuGeomUtil.h"


class XglNuQuadGcache {

 public:

   XglNuQuadGcache (Xgl_boolean owner_tess = TRUE)
       : owner_of_tess (owner_tess) {};
   
   virtual ~XglNuQuadGcache ();

   // Init (with # Bezier patches/pieces for which cache is being created).
   // Should be called before a group of add_tess or add_gcache calls.
   virtual void init (int num) = 0;

   // Construct a cache by combining n caches
   virtual void add_gcache  (XglNuQuadGcache *gcache) = 0;

   // Derived class should define:
   // void add_tess (<specific tess data structures>)
   
   // Indicate no more data coming 
   virtual void done () = 0;

   // Draw it!
   virtual void tessellate (int view_flags) = 0;

 protected:

   Xgl_boolean owner_of_tess;    // Does this gcache own the tessellation
                                 // stored in it? If not, the derived class
                                 // should not destroy any tessellation.
};

#endif /* XGLI_NUQUADGCACHE_H */


