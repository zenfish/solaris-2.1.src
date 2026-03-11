/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSQUADGCACHE_H
#define _XGLI_NURBSQUADGCACHE_H

#pragma ident	"@(#)NurbsQuadGcache.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "NuQuadGcache.h"

class XglPrimData;

class XglNurbsQuadGcache : public XglNuQuadGcache{

public:
    XglNurbsQuadGcache (Xgl_boolean owner_tess);

    virtual ~XglNurbsQuadGcache();

    virtual void init (int num_gcaches);

    virtual void add_gcache  (XglNuQuadGcache *gcache);

    virtual void done ();

    // Draw it!
    virtual void tessellate (int view_flags);

    void add_tess(int dimi, int dimj, Xgl_pt_type ptype, void* pts);
    int count;
    int num_quad;
    Xgl_pt_list* plist;
    int* dim_i;
    int* dim_j;
    XglPrimData qdata;
};

#endif  /* _XGLI_NURBSQUADGCACHE_H */
