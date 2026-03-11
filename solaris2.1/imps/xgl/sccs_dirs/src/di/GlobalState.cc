/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)GlobalState.cc 1.57     92/10/27 SMI"

#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "xgli/DpLib.h"
#include "xgli/Device.h"
#include "xgli/Drawable.h"
#include "xgli/GlobalState.h"
#include "xgli/SwpLib.h"
#include "xgli/SysState.h"

//
// Constructors
//

XglGlobalState::XglGlobalState()
{
    TRACE("XglGlobalState::XglGlobalState()");

    dpLibList  = NULL;
    swpLibNode = loadSwpLib();
}


//
// Destructor
//

XglGlobalState::~XglGlobalState()
{
    TRACE("XglGlobalState::~XglGlobalState");

    delete dpLibList;
    delete swpLibNode;
}


// TODO: do we want to avoid getenv each time?
const char* XglGlobalState::getXglHome()
{
    const char* xgl_home = getenv("XGLHOME");

    if (!xgl_home) {
#       ifdef _SOLARIS1
        xgl_home = "/usr/";
#       else
        xgl_home = "/opt/SUNWits/Graphics-sw/xgl-3.0/";
#       endif
    }
    return xgl_home;
}


//

void XglGlobalState::getLibName(XglDrawable* drawable, char* so_name)
{
    char*      local_name = NULL;

    if (drawable->getClass() == DRW_MEM_RAS) {
	TRACE("Using XGLMEMTESTSO enviroment variable");
	local_name = getenv("XGLMEMTESTSO");
    }
    else if (drawable->getClass() == DRW_WIN_RAS) {
	TRACE("Using XGLDPTESTSO enviroment variable");
	local_name = getenv("XGLDPTESTSO");
    }
    
    if (local_name == NULL) {
        // pointing to a static, no need to copy
        const char* fb_name = drawable->getPipeName();
        if (strcmp(fb_name,"none")==0) {
	    XGLI_DI_ERROR((XglSysState *) NULL, "di-2", XGL_SYS_STATE,
			  "XglGlobalState::getLibName()", NULL);
            sprintf(so_name,"%s","");
            return;
        } 

        const char* xgl_home = getXglHome();

#       ifdef XGL_DBG
#           ifdef _SOLARIS1
        sprintf(so_name,"%s/lib/pipelines/%s-db.so.3.0",xgl_home,fb_name);
#           else 
        sprintf(so_name,"%s/lib/pipelines/%s-db.so.3",xgl_home,fb_name);
#           endif 
#       else
#           ifdef _SOLARIS1
	sprintf(so_name,"%s/lib/pipelines/%s.so.3.0",xgl_home,fb_name);
#           else
	sprintf(so_name,"%s/lib/pipelines/%s.so.3",xgl_home,fb_name);
#           endif
#       endif
    } 
    else {
        sprintf(so_name,"%s",local_name);
    }
}


//

Xgl_inquire* XglGlobalState::inquire(Xgl_obj_desc* desc)
{
    // Note: the application has the responsability to free the memory
    Xgl_inquire*    inq_mem;
    XglDrawable*    drawable;
    char            so_name[128]; // TODO: how do we find out the limit size?
    XglDpLib*       dp_lib;
    XglDpMgr*       dp_mgr;

    inq_mem = new Xgl_inquire;
    if (inq_mem == NULL) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SYS_STATE,NULL,NULL);
        return NULL;
    } else {
        // Zero out the whole structure
        bzero((char*)inq_mem, sizeof(Xgl_inquire));
    }

    if (desc == NULL) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-122", XGL_SYS_STATE,
		      "xgl_inquire()", NULL);
        return inq_mem;
    }

    drawable = XglDrawable::grabWindow(desc, NULL);
    if (drawable == NULL) {
        // TODO : error should actually be reported by grabWindow()
        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
		      "xgl_inquire()", NULL);        
        return inq_mem;
    }

    getLibName(drawable, so_name);
    dp_lib = getDpLib(so_name);
    if (dp_lib == NULL) {
        // error reported in getDpLib()
        return inq_mem;
    }
    dp_mgr = dp_lib->getDpMgr(XGL_WIN_RAS, drawable);
    if (dp_mgr == NULL) {
        // TODO : error should actually be reported by getDpMgr()
        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
		      "xgl_inquire()", NULL);  
        return inq_mem;
    }

    dp_mgr->inquire(drawable, inq_mem);
    drawable->unGrabWindow();
    return inq_mem;
}




XglDpDev* XglGlobalState::createDpDev(XglDevice*    dev,
                                      Xgl_obj_desc* bkstore_desc)
{
    char            so_name[128]; // TODO: how do we find out the limit size?
    XglDpLib*       dp_lib;
    XglDpMgr*       dp_mgr;

    getLibName(dev->getDrawable(), so_name);

    dp_lib = getDpLib(so_name);
    if (dp_lib == NULL) // error message already issued by getDpLib()
        return NULL;
    dp_mgr = dp_lib->getDpMgr(dev->getObjType(), dev->getDrawable());

    if (dp_mgr == NULL) {
        // TODO : error should be reported by getDpMgr()
        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
		      "XglGlobalState::createDpDev()", NULL);    
        return NULL;
    }
    else {
        return dp_mgr->createDpDev(dev, bkstore_desc);
    }
}


//
// Retrieve the pointer to the XglDpLib with pipe_name from
// dpLibList.  Load the .so and create the XglDpLib if not already
// exists.
//

XglDpLib* XglGlobalState::getDpLib(const char* pipe_name)
{
    TRACE("XglGlobalState::getPipeLib");

    for (XglPipeLibList* curr_dpLib=dpLibList;
	 curr_dpLib;curr_dpLib=curr_dpLib->next) {
        if (strcmp(curr_dpLib->pipeName,pipe_name)==0)
                return (XglDpLib*)curr_dpLib->pipeLib;
    }

    // either dpLibList==NULL or pipe_name not in list
    // load .so and create an XglPipeLib object and append to list
    XglPipeLibList* new_dev_node = loadPipeLib(pipe_name);
    
    // TODO: what to do if loading fail??  Should we try loading again??
    if (new_dev_node) {
        // enter into beginning of loaded list
        new_dev_node->next = dpLibList;
        dpLibList = new_dev_node;
    } else {    
        // error already reported by loadPipeLib()
	return NULL;
    }

    return (XglDpLib*)new_dev_node->pipeLib;
}


//
// load the corresponding .so - need naming convention
// call xgl_create_PipeLib() to create the actual PipeLib
//

#ifdef XGL_NODL
extern "C" {
     XglPipeLib* xgl_create_PipeLib();
     XglPipeLib* xgl_create_MemLib();
     XglPipeLib* xgl_create_SwpLib();
}
 
XglGlobalState::XglPipeLibList* XglGlobalState::loadPipeLib(const char* 
							    pipe_name, 
							    char *fcn_sym )
#else
XglGlobalState::XglPipeLibList* XglGlobalState::loadPipeLib(const char* 
							    pipe_name)
#endif XGL_NODL
{
    TRACE("XglGlobalState::loadPipeLib");
    char * error_operand1 = (char *) NULL;
    
    if (pipe_name) {
      if (strlen(pipe_name) < 128) // TODO : why 128 ?
	 // TODO : change when reportDiError is changed to accept const char*
	 // then this cast is not needed
         error_operand1 = (char *) pipe_name;
    }
    else {
      XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		    "XglGlobalState::loadPipeLib()", NULL);
      return NULL;
    }
		    
#   ifdef XGL_NODL
    XglPipeLib* pipe_lib; 

    if (!strcmp(fcn_sym, "xgl_create_SwpLib")) {
        pipe_lib = xgl_create_SwpLib();
	if (pipe_lib) {
	    return new XglPipeLibList(pipe_name, pipe_lib, NULL);
	} else  {
	    XGLI_DI_ERROR((XglSysState *)NULL, "di-6", XGL_SYS_STATE,
		     error_operand1, NULL);
	    return NULL;
        }
    }   
    else if (!strcmp(fcn_sym, "xgl_create_PipeLib")) {
       if (strstr(pipe_name, "mem")) {
           pipe_lib = xgl_create_MemLib();
       } else {
           pipe_lib = xgl_create_PipeLib();
       }
       if (pipe_lib) {
           return new XglPipeLibList(pipe_name, pipe_lib, NULL);
       } else  {
	   XGLI_DI_ERROR((XglSysState *)NULL, "di-6", XGL_OBJ,
			 error_operand1, NULL);
	   return NULL;
       }
    }
    else {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
			  "XglGlobalState::loadPipeLib()", NULL);
	return NULL;
    }
#   else 
    void* so_handle;
    XglPipeLib* (*create_fcn)();

#   ifdef XGL_DBG
    fprintf(stderr, "....... Loading %s\n",pipe_name);
#   endif

    TRACE("\tCalling dlopen()");

    // Note: bug in dlopen; the first arg. shoud be const char*.
    if (so_handle = dlopen((char*)pipe_name, RTLD_LAZY)) {
	TRACE("\tCalling dlsym()");

        if (create_fcn = (XglPipeLib*(*)())dlsym(so_handle,
						 "xgl_create_PipeLib")) { 
            TRACE("\tCalling xgl_create_PipeLib()");
            XglPipeLib* pipe_lib = create_fcn(); 

            if (pipe_lib) {
                return new XglPipeLibList(pipe_name, pipe_lib, so_handle);
            } else {    // TODO
	        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
			  "XglGlobalState::loadPipeLib()", NULL);
		return NULL;
            }
        } 
        else {
	    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_SYS_STATE,
			"XglGlobalState::loadPipeLib()", NULL);
	    return NULL;
        }
    }  
    else {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-6", XGL_OBJ,
			error_operand1, NULL);
	return NULL;
    }
#endif 
}


XglGlobalState::XglPipeLibList* XglGlobalState::loadSwpLib()
{
    TRACE("XglGlobalState::getSwpMgr");

    // use something temporary for now ...
    char* so_name = getenv("XGLSWPTESTSO");
    XglPipeLibList* swp_lib_node;

    if (!so_name) {
	const char* xgl_home = getXglHome();
        
#       ifdef _SOLARIS1
        so_name = new char[strlen(xgl_home)+
			   strlen("/lib/pipelines/xglSUNWswp-db.so.3.0")+1]; 
#       else
        so_name = new char[strlen(xgl_home)+
			   strlen("/lib/pipelines/xglSUNWswp-db.so.3")+1]; 
#       endif _SOLARIS1
#       ifdef XGL_DBG
#           ifdef _SOLARIS1
        sprintf(so_name,"%s/lib/pipelines/xglSUNWswp-db.so.3.0",xgl_home);
#           else
        sprintf(so_name,"%s/lib/pipelines/xglSUNWswp-db.so.3",xgl_home);
#           endif _SOLARIS1
#       else
#           ifdef _SOLARIS1
            sprintf(so_name,"%s/lib/pipelines/xglSUNWswp.so.3.0",xgl_home);
#           else
            sprintf(so_name,"%s/lib/pipelines/xglSUNWswp.so.3",xgl_home);
#           endif _SOLARIS1
#       endif XGL_DBG

	if (!so_name) {
	    XGLI_DI_ERROR((XglSysState *)NULL, "di-1", XGL_SYS_STATE, 
			  NULL, NULL);
	    return NULL;
	}

#       ifdef XGL_NODL
        swp_lib_node = loadPipeLib(so_name,"xgl_create_SwpLib");
#       else
        swp_lib_node = loadPipeLib(so_name);
#       endif
        delete so_name;
    }
    else {
        TRACE("Using XGLSWPTESTSO environment variable");
#       ifdef XGL_NODL
        swp_lib_node = loadPipeLib(so_name,"xgl_create_SwpLib");
#       else
        swp_lib_node = loadPipeLib(so_name);
#       endif XGL_NODL
    }
    // if (!swp_lib_node) error should have been reported in loadPipeLib()

    return swp_lib_node;
}


#ifdef XGL_CC21
typedef XglGlobalState::XglPipeLibList ListInGlobalState;
 
ListInGlobalState::XglPipeLibList(
#else
XglGlobalState::XglPipeLibList::XglPipeLibList(
#endif
    const char*  pipe_name,
    XglPipeLib*  pipe_lib,
    void*        so_handle
    )
{
    TRACE("XglGlobalState::XglPipeLibList::XglPipeLibList");

    // GlobalState will load the .so and create the pipeLib
    pipeLib = pipe_lib;
    pipeName = new char[strlen(pipe_name)+1];
    strcpy(pipeName,pipe_name);
    soHandle = so_handle;
    next = NULL;
}


#ifdef XGL_CC21
ListInGlobalState::~XglPipeLibList()
#else
XglGlobalState::XglPipeLibList::~XglPipeLibList()
#endif
{
    TRACE("XglGlobalState::XglPipeLibList::~XglPipeLibList");

    delete pipeLib;

#   ifdef XGL_NODL
    // There is no need for dlclose()
#   else
    if (dlclose(soHandle)) {    // Fail to dlclose the shared object
        XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ,
		      "XglPipeLibList::~XglPipeLibList()", NULL);
    } 
#   endif

    delete pipeName;
    delete next;
}


