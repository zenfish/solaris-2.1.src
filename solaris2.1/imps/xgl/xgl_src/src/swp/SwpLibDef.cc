
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)SwpLibDef.cc 1.15     92/10/23 SMI"
 
#include "xgli/utils.h"
#include "SwpLibDef.h" 
#include "SwpCtx3dDef.h"
#include "SwpCtx2dDef.h"
#include "nurbs/XglIf/Nurbs.h"
#include "nurbs/TravState/NuGlobal.h"

#ifdef XGL_NODL
extern "C" XglPipeLib* xgl_create_SwpLib();
#else
extern "C" XglPipeLib* xgl_create_PipeLib();
#endif


//
// Interface routine called after pipeline loading
//

#ifdef XGL_NODL
XglPipeLib* xgl_create_SwpLib()
#else
XglPipeLib* xgl_create_PipeLib()
#endif
{
#ifdef XGL_NODL
    TRACE("xgl_create_SwpLib() - XglSwpLibDef");
#else
    TRACE("xgl_create_PipeLib() - XglSwpLibDef");
#endif

    return new XglSwpLibDef;
}

XglSwpLibDef::~XglSwpLibDef()
{
    XglNuGlobal::close();
}

XglSwpCtx2d* XglSwpLibDef::createSwpCtx(XglContext2d* context)
{
    TRACE("XglSwpLibDef::createSwpCtx(XglContext2d*)");

    return new XglSwpCtx2dDef(context);
}

XglSwpCtx3d* XglSwpLibDef::createSwpCtx(XglContext3d* context)
{
    TRACE("XglSwpLibDef::createSwpCtx(XglContext3d*)");

    return new XglSwpCtx3dDef(context);
}

void* XglSwpLibDef::createNurbsCurveGcache(XglContext* context, void* viewGrp,
			Xgl_gcache_nurbs_mode gm, XglNurbsCurveData* cd)
{
    TRACE("XglSwpLibDef::createNurbsCurveGcache(XglContext3d*...)");

    Xgl_boolean is_3d = (context->getObjType() == XGL_3D_CTX) ? TRUE : FALSE;
    XglSwpNurbs* nurbs;

    if(is_3d)
        nurbs = new XglSwpNurbs(context, (XglViewGrp3dItf*)viewGrp, is_3d);
    else 
        nurbs = new XglSwpNurbs(context, (XglViewGrp2dItf*)viewGrp, is_3d);

    return (nurbs->setUsrData(cd, gm, TRUE));
}

void* XglSwpLibDef::createNurbsSurfGcache(XglContext3d* context, void* viewGrp,
			Xgl_gcache_nurbs_mode gm, XglNurbsSurfData* sd)
{
    TRACE("XglSwpLibDef::createNurbsSurfGcache(XglContext3d*...)");

    XglSwpNurbs nurbs(context, (XglViewGrp3dItf*)viewGrp, TRUE);

    return (nurbs.setUsrData(sd, gm, TRUE)); 
}

void
XglSwpLibDef::destroyNurbsCurveGcache(void* gcache)
{
    XglSwpNurbs::destroyGcacheCurve(gcache);
}

void
XglSwpLibDef::destroyNurbsSurfGcache(void* gcache)
{
    XglSwpNurbs::destroyGcacheSurf(gcache);
}
