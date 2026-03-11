/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLi1NewFrame.cc	1.17	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/RasterWin.h"
#include "xgli/Device.h" //for getCmap()
#include "DpCtxGx.h" 
#ifdef _SOLARIS1
#include <sys/ioctl.h> //for ioctl()
#include <sun/fbio.h> //for ioctl()
#else // otherwise SVR4
#include <unistd.h>    // for ioctl()
#include <sys/fbio.h> // for ioctl()
#endif

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

void XglDpCtxGx::sharedLi1NewFrame(XglDrawable* drawable, 
				   Xgl_ctx_new_frame_action action)
{
    TRACE("XglDpCtxGx::li1NewFrame");

    if(action & XGL_CTX_NEW_FRAME_NONE)
	return;

    if(action & XGL_CTX_NEW_FRAME_VRETRACE) { //should be the first thing done
	TRACE("	XGL_CTX_NEW_FRAME_VRETRACE");
	hardware->waitforidle();
	do //setting VBLANK_OCCURED will clear the bit
	    hardware->fbc[L_FBC_MISC] |= VBLANK_OCCURED; //set vblank bit...
	while(hardware->fbc[L_FBC_MISC] & VBLANK_OCCURED); //until it clears
	//VBLANK_OCCURED should now be 0; wait for transition to 1
	//VBLANK, or VBLANK_OCCURED will go 0->1 at start of vblank
	while((hardware->fbc[L_FBC_MISC] & VBLANK_OCCURED) == 0); //until set
    }


    //You must reset the buffers after a rop, since the rop doesn't save the
    //current misc register state. 
    if(action & XGL_CTX_NEW_FRAME_SWITCH_BUFFER) {
	TRACE("	XGL_CTX_NEW_FRAME_SWITCH_BUFFER");
	if(dpDev->getDbufWin() == 2) { //yes, it's a double buffered window...
	    Xgl_usgn32 disp = dpDev->getDispBuf();
	    Xgl_usgn32 draw = dpDev->getDrawBuf();
	    if(disp != draw) { // and display and draw buffers are different
		dpDev->dbufRop(drawable); //rop back to front buffer
		dpDev->setDispBuf(draw); //switch buffers in Xgl state
		dpDev->setDrawBuf(disp);
		dpDev->updateGxBuf(disp,draw); //reset Gx registers after rop
		TRACE("	switched buffers");
	    } else { //disp == draw. Don't rop or, just change class values
		if(disp) { //display (and therefore draw) buffers are both 1
		    dpDev->setDispBuf(0); //change both to 0 in Xgl state
		    dpDev->setDrawBuf(0);
		} else { //display (and therefore draw) buffers are both 0 
		    dpDev->setDispBuf(1); //change both to 1 in Xgl state
		    dpDev->setDrawBuf(1);
		} //still ropping to front buffer, no need to change hardware
	    }
	} else { //not a double buffered window
	    XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_USER,
		       "gx-11", XGL_3D_CTX, NULL, NULL);
	}
    }

    if(action & XGL_CTX_NEW_FRAME_CLEAR) {
	TRACE("	XGL_CTX_NEW_FRAME_CLEAR");
	register GxAddr	fbc = hardware->getFbc();
	register GxAddr	tec = hardware->getTec();
	Xgl_usgn32 clearcolor; //color to clear to
	XglCmap* cmap = dpDev->cMap;
	cmap->getColorMapper()(cmap,
			       (Xgl_color *)&gctx->getBackgroundColor(),
			       &clearcolor,
			       TRUE);

	// Now set Gx fcolor with the current color

	if(drawable->windowIsObscured()) { //window covered or closed
	    //do nothing
	} else if(rendermode != XGL_RENDER_NONE) { //Check render buffer state

	    hardware->setRenderMode(rendermode, dpDev);
	    hardware->setFcolor(clearcolor);
	    if(dpDev->getRasWin()->getRealColorType() == XGL_COLOR_INDEX) {
		hardware->setPlaneMask(gctx->getRealPlaneMask() |
				       ~(cmap->getColorTableSize() - 1));
	    } else { //24 bit color, don't need to or in pixelmap
		hardware->setPlaneMask(gctx->getRealPlaneMask());
	    }

	    hardware->restoreGxStatus(tec_clipcheck);


	    // Set up Gx hardware registers:

	    Xgl_usgn32 saverop = fbc[L_FBC_RASTEROP];
	
	    hardware->waitforidle();
	    fbc[L_FBC_RASTEROP] =
		L_FBC_ROP_PLANES_REG |
		L_FBC_ROP_PIXMASK_ONES |
		L_FBC_ROP_PAT_ONES |
		L_FBC_ROP_PGON_OVERLAP |
		L_FBC_ROP_OPAQUE ;

	    int drawstat; //status of drawing

	    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
	    const Xgl_irect* rect = cliplist.rects;
	    Xgl_usgn32 nrect = cliplist.num_irects;

	    if(nrect == 1) { //one cliplist, can do fast
		Xgl_usgn32 save_fbc[4];

		//clear the full window, not just the part we are using
		save_fbc[0] = (Xgl_usgn32)fbc[L_FBC_CLIPMINX];
		save_fbc[1] = (Xgl_usgn32)fbc[L_FBC_CLIPMINY];
		save_fbc[2] = (Xgl_usgn32)fbc[L_FBC_CLIPMAXX];
		save_fbc[3] = (Xgl_usgn32)fbc[L_FBC_CLIPMAXY];
		fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
		fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
		fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
		fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;

		fbc[L_FBC_IRECTABSY] = 0; //rectangle to clear window
		fbc[L_FBC_IRECTABSX] = 0;

		fbc[L_FBC_IRECTABSY] = drawable->getWindowHeight();
		fbc[L_FBC_IRECTABSX] = drawable->getWindowWidth();

		XGLI_GX_DRAW(fbc, &drawstat);
		if(drawstat < 0) { //can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    dpDev->getWinPixRect()->fillRectangle(0,
							  rect->xmax - 
							  rect->xmin,
							  0,
							  rect->ymax - 
							  rect->ymin,
							  clearcolor);

		}

		//restore the fbc clip
		fbc[L_FBC_CLIPMINX] = save_fbc[0];
		fbc[L_FBC_CLIPMINY] = save_fbc[1];
		fbc[L_FBC_CLIPMAXX] = save_fbc[2];
		fbc[L_FBC_CLIPMAXY] = save_fbc[3];
	    } else { //more than on clipping rectangle
		fbc[L_FBC_IRECTABSY] = 0;
		fbc[L_FBC_IRECTABSX] = 0;

		fbc[L_FBC_IRECTABSY] = drawable->getWindowHeight();
		fbc[L_FBC_IRECTABSX] = drawable->getWindowWidth();

		for(;nrect--; rect++) { 
		    // load clip rect into hardware.  TODO: cache this stuff?
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
		    
		    XGLI_GX_DRAW(fbc, &drawstat);
		    if(drawstat < 0) { //can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			dpDev->getWinPixRect()->fillRectangle(0,
							      rect->xmax - 
							      rect->xmin,
							      0,
							      rect->ymax - 
							      rect->ymin,
							      clearcolor);
		    }
		}
	    }
	    hardware->waitforidle();
	    hardware->setPlaneMask(gctx->getRealPlaneMask());
	    fbc[L_FBC_RASTEROP] = saverop; //restore saved rop
	    tec[L_TEC_CLIPCHECK] = tec_clipcheck; //restore cached clip reg
	}
    }
}
