
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _SWPLIBDEF_H
#define _SWPLIBDEF_H

#pragma ident	"@(#)SwpLibDef.h	1.10	92/10/23 SMI"

#include "xgli/SwpLib.h"

class XglContext2d;
class XglContext3d;
class XglSwpCtx2d;
class XglSwpCtx3d;

#ifdef XGL_NODL
extern "C" XglPipeLib* xgl_create_SwpLib();
#else
extern "C" XglPipeLib* xgl_create_PipeLib();
#endif


class XglSwpLibDef : public XglSwpLib {
#ifdef XGL_NODL
    friend XglPipeLib* xgl_create_SwpLib();
#else
    friend XglPipeLib* xgl_create_PipeLib();
#endif
    virtual ~XglSwpLibDef();
private:
  //  
  // Software-pipeline Dependent Functions - Redefine in Software Pipeline
  //
    virtual XglSwpCtx2d* createSwpCtx(XglContext2d*);
    virtual XglSwpCtx3d* createSwpCtx(XglContext3d*);
    virtual void*	 createNurbsCurveGcache(XglContext*, void*,
			 	Xgl_gcache_nurbs_mode, XglNurbsCurveData*);
    virtual void*	 createNurbsSurfGcache(XglContext3d*, void*,
				Xgl_gcache_nurbs_mode, XglNurbsSurfData*);
    virtual void         destroyNurbsCurveGcache(void*);
    virtual void         destroyNurbsSurfGcache(void*);
};

#endif  /* _SWPLIBDEF_H */
