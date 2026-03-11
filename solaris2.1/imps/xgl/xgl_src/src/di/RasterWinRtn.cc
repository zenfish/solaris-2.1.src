/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)RasterWinRtn.cc	1.21	92/10/23 SMI"  
				  /* XGL 2.0rc rtn_ras.c 1.5 92/06/29 */
                                  /* XGL 2.0rc rtn_sys.c 1.2 92/02/19 */

#include <sys/types.h>
#ifdef _SOLARIS1
#include <sys/vfs.h>
#else
#include <sys/statvfs.h>
#endif
#include <string.h>
#include <X11/Xlib.h>
#include "xgli/SysState.h"
#include "xgli/RasterWin.h"
#include "xgli/Drawable.h"
#include "xgli/DrawableClient.h"
#include "xgli/DrawableRtn.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/RasterMem.h"
#include "xgli/DpDevRaster.h"

class XglDpDevRaster;


#define FOURMEG ((long) 4194304)
#define ONEMEG  ((long) 1310720)        /* Actually 1280x1024 Bytes */


//
//  XglRasterWin::createRtnDevice
//      - from xgli_create_retained_raster() - 2.0rc rtn_ras.c
//      - this will never be called in server mode
//      - called once during setBackingStore(TRUE)
//

Xgl_boolean XglRasterWin::createRtnDevice()
{
    TRACE("XglRasterWin::createRtnDevice");

    Xgl_X_window         desc;
    XWindowAttributes    gattr;
#ifdef _SOLARIS1
    struct statfs        fsinfo;	// file system info
    long                 fspace;
    long                 limit;
#else
    struct statvfs       fsinfo;	// file system info
    ulong                fspace;
    ulong                limit;
#endif
    char                 path[256];

    // TODO: move this to Drawable class.  There should not be
    // any window-system dependencies in other classes.
    // check if backing store is requested through X
    drawable->getDescriptor(&desc);
    XGetWindowAttributes((Display*)desc.X_display, desc.X_window, &gattr);

    if (gattr.backing_store == NotUseful)
        // TODO: should we issue a warning saying that backing_store has not been set through X yet?
        return FALSE ;

    /*
     *  Now we must check to see if there is sufficient space in the
     *  file system in which the server will create the shared retained
     *  file.  The server crashes should there be insufficient space
     *  available.  Check the depth of the raster.  If the depth is
     *  greater than 8 then check for 4MB of avaliable space otherwise
     *  check for 1MB of available space.
     */  
    if (!((XglDrawableClient*)drawable)->getRetainedPath(path)) 
        return FALSE;

    if (!(*path))
        (void) strcpy(path, "/tmp");

    if (depth > 8)
        limit = FOURMEG;
    else
        limit = ONEMEG;

#ifdef _SOLARIS1
    if (statfs(path, &fsinfo)) 
#else
    if (statvfs(path, &fsinfo)) 
#endif
        return FALSE;

#ifdef _SOLARIS1
    fspace = fsinfo.f_bsize * fsinfo.f_bavail;
#else
    fspace = fsinfo.f_frsize * fsinfo.f_bavail;
#endif
    if (fspace < limit)
        return FALSE;
   
    if (((XglDrawableClient*)drawable)->grabRetainedWindow()) { // set drawableRtn inside drawable

        doRetained = TRUE;     // used for get to cover xlib case
                               // WIN_LOCK call will use it indirectly
                               // for window grabber (DrawableClient) port
    
        WIN_LOCK(drawable);    // shadow device created here during
                               // DrawableClient::updateWindow() ->
                               // RasterWin::updateRtnDevice() calls
                               // if doRetained == TRUE
        WIN_UNLOCK(drawable);

        if (!shadowDevice) {
            // If first attempt fails, quit it
            ((XglDrawableClient*)drawable)->unGrabRetainedWindow();
            doRetained = FALSE;
        }
    }
    // TODO: should I issue an error now that the server may be 
    // supporting backing store?

    return doRetained;
}


//
//  XglRasterWin::destroyRtnDevice
//

void XglRasterWin::destroyRtnDevice()
{
    TRACE("XglRasterWin::destroyRtnDevice");

    XglDevice::XglItfMgrList* curr_itf_node = itfMgrList;

    // reset all shadowItfMgr pointers to NULL
    while (curr_itf_node) {
        if (curr_itf_node->ctx->getObjType() == XGL_2D_CTX)
            ((XglItfMgr2d*)(curr_itf_node->itfMgr))->setShadowItfMgr(NULL);
        else
            ((XglItfMgr3d*)(curr_itf_node->itfMgr))->setShadowItfMgr(NULL);
        curr_itf_node = curr_itf_node->next;
    }

    // TOOD: should we call unGrabRetainedWindow() here??
    //       - only call unGrabRetainedWindow() in setBackingStore FALSE
    // ((XglDrawableClient*)drawable)->unGrabRetainedWindow();

    // leave drawableRtn to unGrabRetainedWindow()
    // so that it won't be destroyed twice
    shadowDevice->setDrawable(NULL);

    // free shadow Device and associating (shadow) interface managers
    sysState->objectDestroy(shadowDevice);
    shadowDevice = NULL;
}


//
//  XglRasterWin::updateRtnDevice
//      track changes in backing store support
//      create new shadow device if needed
//      from xgli_rtn_update() - 2.0rc rtn_sys.c
//

Xgl_boolean XglRasterWin::updateRtnDevice()
{
    TRACE("XglRasterWin::updateRtnDevice");

    Xgl_usgn32		 cached;
    Xgl_sgn32		 lock_broken = FALSE;
    Xgl_boolean		 retained;
    XglDrawableRtn*      drawable_rtn; 
    Xgl_boolean		 rtn_device_not_syncd = TRUE;
    
    drawable_rtn = ((XglDrawableClient*)drawable)->getDrawableRtn();

    // creation/rtn_grab of drawableRtn is done at DrawableClient::grabRetainedWindow()
    // it is unGrab during destroyRtnDevice() through unGrabRetainedWindow()

    // drawable_rtn->update() 
    //     - call dga_rtn_active()
    //     - call dga_rtn_cached()
    //     - call dga_rtn_devtype() if cached
    //            set fbType;

    if (retained = drawable_rtn->checkRtn()) { // if retained
	/*
	 *  Get the cached status to determine if location of the retained
	 *  pixels has changed.  Free any device specific resources if
	 *  the location has changed and allocate new ones.
	 */

        // check to see if backing store from server is changed,
        // if so, destroy the shadow devices
        //     MemRas    -> WinRas
        //     WinRas    -> MemRas
        //     WinRasFb1 -> WinRasFb2 (TODO: Is it possible?)

        cached = drawable_rtn->getCachedInHw();
        if (shadowDevice) {
            if ((shadowDevice->getObjType()==XGL_MEM_RAS && cached) ||
                (shadowDevice->getObjType()==XGL_WIN_RAS && 
                 (!cached || (cached != DGA_RTN_SAME_DEV))
                )
               ) {
	    /*
	     *  Since destroying the retained window information can be 
	     *  quite lengthy, the window lock is released.  In this case,
	     *  all DGA information must again be checked for changes. 
	     */

                    ((XglDrawableClient*)drawable)->dgaWinUnlock();
                    lock_broken = TRUE;
                    destroyRtnDevice();	// destroy all backing store device
                    shadowDevice = NULL;
            } 
        }

        if (!shadowDevice) {	// either newly retained or a device change
            Xgl_obj_desc desc;
            desc.win_ras.type = XGL_WIN_BACKING_STORE;
            desc.win_ras.desc = this;	// pointer to the parent device

            // This will also take some time so break the lock 
            // if not broken already
            if (!lock_broken) {
                ((XglDrawableClient*)drawable)->dgaWinUnlock();
                lock_broken = TRUE;
            }

            // create or update drawableRtn
            // TODO: should grab again because since it gets here,
            //       it implies that first creation has succeeded
            // ((XglDrawableClient*)drawable)->grabRetainedWindow();

            if (cached) {
                // RasterWin creation will need to be changed to handle this
                shadowDevice = sysState->createRasterWin(&desc);
            }
            else {
                // TODO: could have optimize raster creation to disable
		//	 default memory allocation for image buffer
                shadowDevice = sysState->createRasterMem(&desc);
            }

            if (!shadowDevice) {  // TODO: recoverable error
#ifdef XGL_DBG
                // may be not - error only for internal debugging
                fprintf(xgli_err,"Error creating backing store device");
#endif
                // reset backing store to FALSE
                // may be not - doRetained = FALSE;
                ((XglDrawableClient*)drawable)->unGrabRetainedWindow();
                retained = FALSE;
            }
            else {
                // sync up the retained device with the primary device
                // before creating the interface managers (w/ associating 
                // dpCtx): shadowDpCtx may rely on an updated device
                shadowDevice->syncRtnDevice(this);  
                rtn_device_not_syncd = FALSE; 

                // create interface manager for currently associated context
                XglDevice::XglItfMgrList* curr_itf_node = itfMgrList;
 
                while (curr_itf_node) {
                    if (curr_itf_node->ctx->getObjType() == XGL_2D_CTX) {
                        if (curr_itf_node->ctx->getDevice() == this) {
                            // currently associated
                            XglInterfaceMgr* itf_mgr;
    
                            itf_mgr = shadowDevice->retriItfMgr(curr_itf_node->ctx);
                            ((XglItfMgr2d*)itf_mgr)->li3SyncControl((XglItfMgr2d*)curr_itf_node->itfMgr);
                            ((XglItfMgr2d*)curr_itf_node->itfMgr)->setShadowItfMgr((XglItfMgr2d*)itf_mgr);
                        }
                        else 
                            // TODO: do we need to do that?
                            ((XglItfMgr2d*)curr_itf_node->itfMgr)->setShadowItfMgr(NULL);
                    }
                    else {
                        if (curr_itf_node->ctx->getDevice() == this) {
                            // currently associated
                            XglInterfaceMgr* itf_mgr;
    
                            itf_mgr = shadowDevice->retriItfMgr(curr_itf_node->ctx);
                            ((XglItfMgr3d*)itf_mgr)->li3SyncControl((XglItfMgr3d*)curr_itf_node->itfMgr);
                            ((XglItfMgr3d*)curr_itf_node->itfMgr)->setShadowItfMgr((XglItfMgr3d*)itf_mgr);
                        }
                        else 
                            // TODO: do we need to do that?
                            ((XglItfMgr3d*)curr_itf_node->itfMgr)->setShadowItfMgr(NULL);
                    }

                    curr_itf_node = curr_itf_node->next;
                }
            }

        }

        // this function will only be called if rtnchg
        if (shadowDevice && rtn_device_not_syncd) 
            shadowDevice->syncRtnDevice(this);  // sync up with the primary device

        if (lock_broken) 	// relock the window
            ((XglDrawableClient*)drawable)->dgaWinLock();

    }
    else if (doRetained != retained) {
        // backing store no longer active
        destroyRtnDevice();
    }

    doRetained = retained;
    return (lock_broken);
}

 
// TODO: see 2.0rc/fb/cg6/cg6_rtn.c/xgli_rtn_cg6_update() 
// 
 
void XglRasterWin::syncRtnDevice(XglRasterWin* win_ras)
{
    // set the same color type as the base device's color type
    setColorType(win_ras->getColorType());

    // color type can only be set once at creation time
    setReadOnlyColorType();

    syncRaster(win_ras); 
 
    // set the same colormap as the base device's colormap 
    setCmap(win_ras->getCmap());

    // set pixel mapping
    setPixelMapping(win_ras->getPixelMapping());

    // No double buffering 

    // set stereo mode
    setStereoMode(win_ras->getStereoMode());
     
    // TODO: do we care about get position??

    // sync up the source buffer in case changed
    setSourceBuffer(win_ras->getSourceBuffer());

    // TODO: what about width, height and linebytes?? 
}

