/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSWIREGCACHE_H
#define _XGLI_NURBSWIREGCACHE_H

#pragma ident	"@(#)NurbsWireGcache.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "NuWireGcache.h"

class XglPrimData;

class XglNurbsWireGcache : public XglNuWireGcache{

public:
    XglNurbsWireGcache (Xgl_boolean owner_tess);
    virtual ~XglNurbsWireGcache();

    // Init (with # Bezier patches/pieces for which cache is being created).
    // Should be called before a group of add_tess or add_gcache calls.
    virtual void init (int num);

    // Construct a cache by combining n caches
    virtual void add_gcache  (XglNuWireGcache *gcache);

    // add a point list for nurbs curve
    void add_tess (Xgl_usgn32 num, Xgl_pt_f3d *pts, float *uvals);

    // add a point list for nurbs curve
    void add_tess (Xgl_usgn32 num, Xgl_pt_f2d *pts);

    // indicate no more points coming for iso-curves.
    virtual void done();

    // Draw it!
    virtual void tessellate (int view_flags);

    int count;
    int num_plines;
    Xgl_pt_list* plist;
    XglPrimData ldata;
};

#endif  /* _XGLI_NURBSWIREGCACHE_H */
