/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSTRIGCACHE_H
#define _XGLI_NURBSTRIGCACHE_H

#pragma ident	"@(#)NurbsTriGcache.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "NuTriGcache.h"

class XglPrimData;

class XglNurbsTriGcache : public XglNuTriGcache{

public:
    XglNurbsTriGcache (Xgl_boolean owner_tess);

    virtual ~XglNurbsTriGcache();

    virtual void init(int num_gcaches);

    virtual void add_gcache  (XglNuTriGcache *gcache);

    // Indicate no more data coming 
    virtual void done ();

    // Draw it!
    virtual void tessellate (int view_flags);

    void add_tess(int num_pts, Xgl_pt_type ptype, void* pts);

private:
    int count;
    Xgl_pt_list plist;
    XglPrimData tdata;
};

#endif  /* _XGLI_NURBSTRIGCACHE_H */
