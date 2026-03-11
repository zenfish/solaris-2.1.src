/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Device.cc 1.40     92/10/23 SMI"

#include "xgli/Device.h"
#include "xgli/Cmap.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/DpDev.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/SysState.h"
#include "xgli/RasterWin.h"

// TODO : error processing : revisit the di-2 errors

//
// Constructors
//

XglDevice::XglDevice(XglSysState* sys_state) : XglObject(sys_state)
{
  //
  // Initialisation of Attributes with XGL Default values
  //

    // We always create a Cmap, even if we don't need it
    cmap = sysState->createCmap();
    defaultCmap = cmap;
    if (cmap == NULL) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_OBJ, 
		      "XglDevice::XglDevice()", NULL);                
	return;
    }
    cmap->addUser(this, TRUE);

    // The real default value of colorType is set in the subclasses
    colorType = realColorType = XGL_COLOR_INDEX;

    // The real default value of maximumCoordinates is set in the subclasses
    maximumCoordinates.x = 0;
    maximumCoordinates.y = 0;
    maximumCoordinates.z = 0;
    pickBufferSize = 0;

    doRetained = FALSE;	 //will always be false if not a win raster

  //
  // Initialization of Cached Data
  //
    // The real value of drawable is set in the subclasses
    drawable = NULL ;
    readOnlyColorType = FALSE;
    // The real value of dpDev is set in the subclasses
    dpDev = NULL;

  //
  // Internal Data
  //
    itfMgrList = NULL;
}


//
// Destructor
//

XglDevice::~XglDevice()
{
    // Remove ourself from the users list of all
    // objects we actually use.

    if (cmap) {
        cmap->removeUser(this);
    }
    sysState->objectDestroy(defaultCmap);

    delete itfMgrList;
    delete dpDev;
}


//
// External Functions: Map to API
//

//
// Get functions
//

Xgl_usgn32 XglDevice::getContextNum() const
{
    Xgl_usgn32    context_num = 0;
    XglUser*      user = userList;
    Xgl_obj_type  obj_type;

    while (user) {
        // we assume object != NULL
        obj_type = user->object->getObjType();
        if ( obj_type == XGL_2D_CTX || obj_type == XGL_3D_CTX) {
            context_num++;
        }
	user = user->next;
    }

    return context_num;
}


void XglDevice::getContexts(XglContext* var[]) const
{
    Xgl_usgn32    context_num = 0;
    XglUser*      user = userList;
    Xgl_obj_type  obj_type;

    while (user) {
        // we assume object != NULL
        obj_type = user->object->getObjType();
        if ( obj_type == XGL_2D_CTX || obj_type == XGL_3D_CTX) {
            var[context_num++] = (XglContext*) user->object;
        }
	user = user->next;
    }
}


//
// Set functions
//

    // NONE

//
// Internal Functions
//


#ifdef XGL_CORE

#ifdef XGL_CC21
typedef XglDevice::XglItfMgrList XglListInDevice;
XglListInDevice::~XglItfMgrList()
#else
XglDevice::XglItfMgrList::~XglItfMgrList()
#endif
{
    TRACE("XglDevice::XglItfMgrList::~XglItfMgrList");
 
    delete itfMgr;
    delete next;
}
 
#endif


void XglDevice::setReadOnlyColorType() 
{ 
    readOnlyColorType = TRUE;
}


void XglDevice::copyBuffer(XglContext*       ctx,
                           Xgl_bounds_i2d*   rect,
                           Xgl_pt_i2d*       pos)
{
    XglDevice*    src;
    int           status;

    // TODO: work out the return status and fallback

    // We will probably need a winlock if there is a shadow device to
    // insure clip list consistency between primary and shadow devices

    // Call the primary device
    if (ctx->getObjType() == XGL_2D_CTX)
        status = dpDev->copyBuffer((XglContext2d*)ctx, rect, pos);
    else
        status = dpDev->copyBuffer((XglContext3d*)ctx, rect, pos);

    // If necessary call the shadow device
    if (objType == XGL_WIN_RAS && ((XglRasterWin*)this)->getShadowDevice()) {
        src = ((XglRasterWin*)this)->getShadowDevice();

        if (ctx->getObjType() == XGL_2D_CTX)
            status = src->getDpDev()->copyBuffer((XglContext2d*)ctx, rect, pos);
        else
            status = src->getDpDev()->copyBuffer((XglContext3d*)ctx, rect, pos);
    }
}


// returns an existing Interface Manager for the context from previous
// association 

XglInterfaceMgr* XglDevice::retriItfMgr(XglContext* context)
{
    TRACE("XglDevice::retriItfMgr(XglContext*)");
 
    XglInterfaceMgr* itfMgr_return;
 
    if (!(itfMgr_return = searchItfMgr(context))) {
        if (context->getObjType() == XGL_3D_CTX) {
            XglDpCtx3d* new_dp_ctx;

            if (new_dp_ctx = dpDev->createDpCtx((XglContext3d*)context)) {
                itfMgr_return = new XglItfMgr3d(this, (XglContext3d*)context, 
						new_dp_ctx);
		if (!itfMgr_return) {
		    XGLI_DI_ERROR(sysState, "di-1", getObjType(),
				  "XglDevice::retriItfMgr()", NULL);   
		    return NULL;
		}
            }
            else {
	        XGLI_DI_ERROR(sysState, "di-2", getObjType(), 
			      "XglDevice::retriItfMgr()", NULL);  
		return ((XglInterfaceMgr*) NULL);
            }
        }
        else {
            XglDpCtx2d* new_dp_ctx;

            if (new_dp_ctx = dpDev->createDpCtx((XglContext2d*)context)) {
                itfMgr_return = new XglItfMgr2d(this, (XglContext2d*)context,
                                    new_dp_ctx);
		if (!itfMgr_return) {
		    XGLI_DI_ERROR(sysState, "di-1", getObjType(),
				  "XglDevice::retriItfMgr()", NULL);   
		    return NULL;
		}
            }
            else {
	        XGLI_DI_ERROR(sysState, "di-2", getObjType(),
			      "XglDevice::retriItfMgr()", NULL);  
		return ((XglInterfaceMgr*) NULL);
            }
        }

        if (itfMgr_return) {
            // BS: get shadowItfMgr if not exist
            if (objType == XGL_WIN_RAS) {
                XglDevice* shadow_dev;
                if (shadow_dev = ((XglRasterWin*)this)->getShadowDevice()) {
                    if (context->getObjType() == XGL_2D_CTX) {
                        XglItfMgr2d* itf_mgr;
                        if (!(itf_mgr = ((XglItfMgr2d*)itfMgr_return)->
			      getShadowItfMgr())) {
                            itf_mgr = (XglItfMgr2d*)shadow_dev->
			      retriItfMgr(context);
                            ((XglItfMgr2d*)itfMgr_return)->
			      setShadowItfMgr(itf_mgr);
                        }
                    }
                    else {
                        XglItfMgr3d* itf_mgr;
                        if (!(itf_mgr = ((XglItfMgr3d*)itfMgr_return)->
			      getShadowItfMgr())) {
                            itf_mgr = (XglItfMgr3d*)shadow_dev->
			      retriItfMgr(context);
                            ((XglItfMgr3d*)itfMgr_return)->
			      setShadowItfMgr(itf_mgr);
                        }
                    }
                }
            }
                   
            // add node to itfMgrList - LIFO stack
            XglItfMgrList* new_itf_node = new 
	        XglItfMgrList(context,itfMgr_return);

	    if (!new_itf_node) {
	        XGLI_DI_ERROR(sysState, "di-1", getObjType(),
			      "XglDevice::retriItfMgr()", NULL);   
		return NULL;
	    }	    
            new_itf_node->next = itfMgrList;
            itfMgrList = new_itf_node;
        }
        else {
	    XGLI_DI_ERROR(sysState, "di-2", getObjType(), 
			  "XglDevice::retriItfMgr()", NULL);  
	    return ((XglInterfaceMgr*) NULL);
        }
    }
    return itfMgr_return;
}


XglInterfaceMgr* XglDevice::searchItfMgr(XglContext* context)
{
    TRACE("XglDevice::searchItfMgr");

    XglItfMgrList* curr_itf;

    for (curr_itf=itfMgrList; curr_itf; curr_itf=curr_itf->next) {
        if (curr_itf->ctx == context)
            return curr_itf->itfMgr;
    }

    return (XglInterfaceMgr*)NULL;
}


void XglDevice::removeItfMgr(XglContext* context)
{
    TRACE("XglDevice::removeItfMgr");

    XglItfMgrList *curr_itf, *prev_itf;

    if (itfMgrList) {
        for (curr_itf=itfMgrList,prev_itf=curr_itf; curr_itf;
            prev_itf=curr_itf,curr_itf=curr_itf->next) {
            if (curr_itf->ctx == context) {
                if (curr_itf == itfMgrList)  // curr_itf is the first node
                    itfMgrList = curr_itf->next;
                else
                    prev_itf->next = curr_itf->next;

                // NULL next pointer to avoid deleting the whole chain
                curr_itf->next = (XglItfMgrList*)NULL;
                delete curr_itf;
            }
        }
    }
}



