#ifndef XGLI_NUCURVEGCACHE_H
#define XGLI_NUCURVEGCACHE_H

/************************************************************************
 *
 * File: NuCurveGcache.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Aug 18 10:34:15 1992 by Leon Shirman
 * Last Modified: Fri Oct  2 14:09:32 1992 by Srikanth Subramaniam
 *
 * Curve gcache object
 *
 ************************************************************************/

#pragma ident "@(#)NuCurveGcache.h	1.9 92/10/23 SMI"

#include "NuGeomUtil.h"

class XglNuPointArr;
class XglFloatArr;
class XglNuPcSpanNurb;
class XglNuWireGcache;


class XglNuCurveGcache {

 public:

   // Constructors

   XglNuCurveGcache (Xgl_gcache_nurbs_mode gc_mode1, // cache type
		     const int order1, 		  // order
		     XglNuPointArr *deboor1,	  // deBoor pts
		     XglFloatArr *fknots1, 	  // Flat knot sequence
		     float tstart1 = 0.0,	  // Parameter range
		     float tend1 = 1.0,
		     Xgl_boolean from_gcache = TRUE);
		     
   ~XglNuCurveGcache ();

   // tessellate
   void tessellate ();

 protected:

   Xgl_nu_gcache_mode gc_mode;            // type of gcache
   XglNuPcSpanNurb *piecespan;            // pointer to PieceSpan
   XglNuWireGcache *gcache;               // pointer to the cache

   friend class XglNuDevice;
};

#endif /* XGLI_NUCURVEGCACHE_H */

