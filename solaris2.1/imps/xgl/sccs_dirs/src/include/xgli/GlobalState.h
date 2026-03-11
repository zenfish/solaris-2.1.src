/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GLOBALSTATE_H
#define _XGLI_GLOBALSTATE_H

#ifdef XGL_CORE

//
//	This file should be used by XGL core only!!
//

#ident	"@(#)GlobalState.h	1.32	92/10/23 SMI"

#include <strings.h>
#include <dlfcn.h>
#include "xgli/DbgObject.h"
#include "xgli/SwpLib.h"
#include "xgli/DpMgr.h"

class XglContext2d;
class XglContext3d;
class XglPipeLib;
class XglDpLib;
class XglDpDev;
class XglSwpCtx2d;
class XglSwpCtx3d;
class XglSysState;
class XglDrawable;


class XglGlobalState : public XglDbgObject {
    friend XglSysState;
public:
  //
  // Wrapper to Device and Software-pipeline Dependent Functions
  //
    static const char*  getXglHome();
    Xgl_inquire*        inquire(Xgl_obj_desc*);
    XglDpDev*           createDpDev(XglDevice*,
                                    Xgl_obj_desc* bkstore_desc = NULL);
    inline XglSwpCtx2d* createSwpCtx(XglContext2d*);
    inline XglSwpCtx3d* createSwpCtx(XglContext3d*);

    inline void*	createNurbsCurveGcache(XglContext*, void*,
                            Xgl_gcache_nurbs_mode, XglNurbsCurveData*);
    inline void*	createNurbsSurfGcache(XglContext3d*, void*,
                            Xgl_gcache_nurbs_mode, XglNurbsSurfData*);
    inline void		destroyNurbsCurveGcache(void*);
    inline void		destroyNurbsSurfGcache(void*);

    inline void         addSysState(XglSysState* sys_state);
    inline XglSysState* getSysState();

private:
    XglGlobalState();
    virtual ~XglGlobalState();

  //
  // Internal Functions
  // 
  // Local class for list of XglDpType objects
    class XglPipeLibList {
        friend XglGlobalState;
    private:
        char*           pipeName;    	// correspond to the .so
        XglPipeLib*     pipeLib;
        void*           soHandle;       // handle to the shared object
        XglPipeLibList* next;

        XglPipeLibList(const char*,XglPipeLib*,void*);
        ~XglPipeLibList();
    };

    // handle pipeline loading
    void                getLibName(XglDrawable*, char*);
    XglDpLib*           getDpLib(const char*);
#ifdef XGL_NODL
    XglPipeLibList*     loadPipeLib(const char*, char* = "xgl_create_PipeLib");
#else
    XglPipeLibList*     loadPipeLib(const char*);
#endif
    XglPipeLibList*     loadSwpLib();

    XglPipeLibList*     dpLibList;	// list of XglDpLib objects
    XglPipeLibList*     swpLibNode;

    // Note: if we ever have multiple systeme states,
    //       this will become a list.
    XglSysState*        uniqueSysState;
};



//  
// Software-pipeline Dependent Functions - Redefine in Software Pipeline
//  

XglSwpCtx2d* XglGlobalState::createSwpCtx (XglContext2d* context) 
{
    TRACE("XglGlobalState::createSwpCtx");

    return ((XglSwpLib*)(swpLibNode->pipeLib))->createSwpCtx(context);
}
 
XglSwpCtx3d* XglGlobalState::createSwpCtx (XglContext3d* context) 
{
    TRACE("XglGlobalState::createSwpCtx");

    return ((XglSwpLib*)(swpLibNode->pipeLib))->createSwpCtx(context);
}

void* XglGlobalState::createNurbsCurveGcache (XglContext* context, void* vg,
                        Xgl_gcache_nurbs_mode gm, XglNurbsCurveData* cd)
{
    TRACE("XglGlobalState::createNurbsCurveGcache");
 
    return ((XglSwpLib*)(swpLibNode->pipeLib))->createNurbsCurveGcache(context,
                     vg, gm, cd);
}

void* XglGlobalState::createNurbsSurfGcache (XglContext3d* context, void* vg,
                        Xgl_gcache_nurbs_mode gm, XglNurbsSurfData* sd)
{
    TRACE("XglGlobalState::createNurbsSurfGcache");
 
    return ((XglSwpLib*)(swpLibNode->pipeLib))->createNurbsSurfGcache(context,
                     vg, gm, sd);
}

void XglGlobalState::destroyNurbsCurveGcache(void* gcache)
{
    TRACE("XglGlobalState::destroyNurbsCurveGcache");

    ((XglSwpLib*)(swpLibNode->pipeLib))->destroyNurbsCurveGcache(gcache);
}

void XglGlobalState::destroyNurbsSurfGcache(void* gcache)
{
    TRACE("XglGlobalState::destroyNurbsSurfGcache");

    ((XglSwpLib*)(swpLibNode->pipeLib))->destroyNurbsSurfGcache(gcache);
}

void XglGlobalState::addSysState(XglSysState* sys_state)
{
    uniqueSysState = sys_state;
}

XglSysState* XglGlobalState::getSysState()
{
    return uniqueSysState;
}


#endif  /* XGL_CORE */

#endif  /* _XGLI_GLOBALSTATE_H */
