/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPLIB_H
#define _XGLI_SWPLIB_H

#pragma ident	"@(#)SwpLib.h	1.8	92/10/23 SMI"

#include "xgl/xgl.h"
#include "xgli/PipeLib.h"

class XglContext;
class XglContext2d;
class XglContext3d;
class XglSwpCtx2d;
class XglSwpCtx3d;
class XglNurbsCurveData;
class XglNurbsSurfData;

//
// SwpLib class:
//	Base class of derived SwpLib class in the software pipeline.  No 
//	object will be created directly from this class.  The object 
//	created, by a call to xgl_create_PipeLib() after loading of the 
//	shared library of the software pipeline through the GlobalState 
//	object, are an instance of its derived class defined in the 
//	software pipeline, and is unique in the XGL environment.
//
// Purpose:
//	1. represent the unique software pipeline shared library;
//	2. responsible for the creation of software-context objects.
//	3. can be used to store unique states information that can
//	   be shared by all software-context objects.
//


class XglSwpLib : public XglPipeLib {
    friend XglGlobalState;
private:
  //  
  // Software-pipeline Dependent Functions - Redefine in Software Pipeline
  //     Default to errors
  //
    // create and return a handle to a corresponding XglSwpCtx object
    // for the Context, called during Context creation
    virtual XglSwpCtx2d* createSwpCtx(XglContext2d*);
    virtual XglSwpCtx3d* createSwpCtx(XglContext3d*);
    virtual void*        createNurbsCurveGcache(XglContext*, void*,
                                Xgl_gcache_nurbs_mode, XglNurbsCurveData*);
    virtual void*        createNurbsSurfGcache(XglContext3d*, void*,
                                Xgl_gcache_nurbs_mode, XglNurbsSurfData*);
    virtual void         destroyNurbsCurveGcache(void*);
    virtual void         destroyNurbsSurfGcache(void*);

public:
    // Empty funciton: force virtual destruction and prevent static definition 
    virtual ~XglSwpLib();
};


#endif  /* _XGLI_SWPLIB_H */
