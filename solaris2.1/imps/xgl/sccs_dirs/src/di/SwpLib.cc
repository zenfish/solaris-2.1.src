/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SwpLib.cc	1.8	92/10/23 SMI"

#include "xgli/SwpLib.h"
#include "xgli/SysState.h"

// TODO : error processing : revisit all di-2 (XGL internal) errors

// Empty funciton: force virtual destruction and prevent static definition
XglSwpLib::~XglSwpLib() {}


//
// Software-pipeline Dependent Functions - Redefine in Software Pipeline
//

XglSwpCtx2d* XglSwpLib::createSwpCtx(XglContext2d*) 
{
    TRACE("XglSwpLib::createSwpCtx(XglContext2d*)");

    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_2D_CTX,
		  "XglSwpLib::createSwpCtx()", NULL);
    return (XglSwpCtx2d*)NULL;
}


XglSwpCtx3d* XglSwpLib::createSwpCtx(XglContext3d*) 
{
    TRACE("XglSwpLib::createSwpCtx(XglContext2d*)");

    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_3D_CTX,
		  "XglSwpLib::createSwpCtx()", NULL);
    return (XglSwpCtx3d*)NULL;
}

void* XglSwpLib::createNurbsCurveGcache(XglContext*, void*,
				Xgl_gcache_nurbs_mode, XglNurbsCurveData*) 
{
    TRACE("XglSwpLib::createNurbsCurveGcache(XglContext*)");

    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_OBJ,
		  "XglSwpLib::createNurbsCurveGcache()", NULL);
    return (void*)NULL;
}

void* XglSwpLib::createNurbsSurfGcache(XglContext3d*, void*,
                                Xgl_gcache_nurbs_mode, XglNurbsSurfData*)
{ 
    TRACE("XglSwpLib::createNurbsSurfGcache(XglContext*)");

    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_3D_CTX,
		  "XglSwpLib::createNurbsSurfGcache()", NULL);
    return (void*)NULL;
}

void XglSwpLib::destroyNurbsCurveGcache(void*)
{
    TRACE("XglSwpLib::destroyNurbsCurveGcache(void*)"); 
  
    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_OBJ,
		  "XglSwpLib::destroyNurbsCurveGcache()", NULL);
}

void XglSwpLib::destroyNurbsSurfGcache(void*) 
{ 
    TRACE("XglSwpLib::destroyNurbsSurfGcache(void*)"); 
      XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_OBJ,
		  "XglSwpLib::destroyNurbsSurfGcache()", NULL);
} 
 
