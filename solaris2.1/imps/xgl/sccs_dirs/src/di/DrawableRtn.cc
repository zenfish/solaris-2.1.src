/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableRtn.cc	1.15	92/10/23 SMI"

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include "xgli/DrawableClient.h"
#include "xgli/DrawableRtn.h"
#include "xgli/utils.h"
#include "xgli/rtn_grab.h"


#define	MAX_R_CLIP	6	// maximum rects in retained cliplist
				// TODO: tune this.


// This class is meant to be a slave class to another class.  For instance,
// DrawableClient objects will create DrawableRtn objects in response
// to the grabRetainedWindow() function.

// This class is used mainly to hold cliplists and so on.  It has no
// knowledge of window systems.

// TODO: Currently, DrawableRtn is the slave to DrawableClient.  We should
// rename this DrawableClientRtn and make it a subclass of a new DrawableRtn
// class which contains common things to all retained drawables.  This is
// low priority, because right now only DrawableClient can be retained.


//
// Constructors
//

XglDrawableRtn::XglDrawableRtn(Xgl_obj_desc *, XglDevice *dev,
		XglDrawableClient* base_drw)
	: XglDrawable(dev)
{
	TRACE("XglDrawableRtn::XglDrawableRtn");
	lockType = DR_LK_NONE ;
        drawclass = DRW_RTN;
	type = XGL_WIN_NONE ;	// TODO
        baseDrw = base_drw;	// pointer to base DrawableClient
        // TODO: always the same as parent's, right?
        setSize(baseDrw->getWindowWidth(),
                baseDrw->getWindowHeight(),
                baseDrw->getWindowDepth());
        windowX = baseDrw->getWindowX();
        windowY = baseDrw->getWindowY();
        devFd = -1;
}


//
// Destructor
//


XglDrawableRtn::~XglDrawableRtn()
{
    TRACE("XglDrawableRtn::~XglDrawableRtn");
    // close any previously opened Fb
    if (devFd != -1 && (devFd != baseDrw->getDevFd()))
        close(devFd);

}


//
//  Internal Functions
//


// XglDrawableRtn functions


void XglDrawableRtn::getDescriptor(void* desc) const 
{ 
        baseDrw->getDescriptor(desc); 
}


// Return character device name.  This is not a copy operation, it
// simply returns the string from the dga object.

const char*
XglDrawableRtn::getDeviceName() const
{
    Xgl_sgn8* rtn_dev_name;
    Xgl_usgn8  dev_fb_type;

    dga_rtn_devtype(baseDrw->getDgaWindow(), &dev_fb_type, &rtn_dev_name);

    return rtn_dev_name;
}


// Get window's depth from window system.

Xgl_sgn32
XglDrawableRtn::getWindowDepth()
{
	return windowDepth;
}


// TODO: inline?  Probably not worth it, this code is not called
// frequently.
void
add_rect(Xgl_irect*& rect, Xgl_sgn32& n,
	Xgl_sgn32 x0, Xgl_sgn32 y0, Xgl_sgn32 x1, Xgl_sgn32 y1)
{
	rect->xmin = x0 ;
	rect->ymin = y0 ;
	rect->xmax = x1 ;
	rect->ymax = y1 ;
	++rect; ++n ;
}

	// Grab clip list from parent and compute the complement.  If
	// the result is overly complex (a judgement call), forget it
	// and just use the entire backing store for the cliplist.
void
XglDrawableRtn::windowUpdate()
{
	const Xgl_irect_list&	baseCliplist = baseDrw->getWsClipList() ;
	Xgl_sgn32		nirect, norect, x,y ;
	Xgl_irect		tmp_rectlist[MAX_R_CLIP], *irect, *orect ;
	Xgl_sgn32		x0 = baseDrw->getWindowX() ;
	Xgl_sgn32		y0 = baseDrw->getWindowY() ;

	// free old cliplists
	if( clipsrc == DR_CL_MERGED ) {
	  XGLI_DELETE_ARRAY(mergeClipList.rects);
	}
	clipsrc = DR_CL_NONE ;

	if( wsClipList.rects != NULL ) {
	  XGLI_DELETE_ARRAY(wsClipList.rects);
	}

	// Get the bounding box.  This is a little tricky because every
	// device that does retained windows will have its own method.
	// For now, we assume that the retained window is in device
	// main framebuffer memory, but off screen (as with GX) and
	// set the off-screen x,y location from first two words of
	// dev_info.  The owning XglRaster structure will then call the
	// DpDev::syncRtnDevice() function to allow the device to override
	// this if necessary.  This may require that the
	// DpDev::syncRtnDevice() function have knowledge of the window
	// system, but that's how retained DGA works.

	// On the other hand, if the retained window is retained in memory
	// rather than in the device, then the x,y location is simply 0,0

	{
	  short	w,h ;
	  u_int	lb ;

	  dga_rtn_dimensions(baseDrw->getDgaWindow(), &w, &h, &lb) ;
	  windowWidth = w ;
	  windowHeight = h ;
	  lineBytes = lb ;

          // TODO: DON'T call this here.  This should only be called once
          //       when rtnchg!
	  // cachedInHw = dga_rtn_cached(baseDrw->getDgaWindow());

	  switch( cachedInHw ) {
	    case DGA_RTN_NEW_DEV:		// TODO: inform XglRasterWin
	    case DGA_RTN_SAME_DEV:
	      {
		// TODO: call DpDev->syncRtnDevice() instead.
		caddr_t devinfo = dga_rtn_devinfo(baseDrw->getDgaWindow()) ;
		windowX = -((Xgl_sgn16 *)devinfo)[0] ;
		windowY = -((Xgl_sgn16 *)devinfo)[1] ;
	      }
	      break ;

	    case DGA_RTN_NOT_CACHED:
	      windowX = windowY = 0 ;
              // TODO: Don't cache it!  It's needed only once in RasterMem.cc
              //       and this function is not even called yet at that time!
              //       We don't need to call this for every window update anyhow.
	      // rtnPixels = dga_rtn_pixels(baseDrw->getDgaWindow()) ;
	      break ;
	  }

	}



	switch( baseDrw->getClipStat() ) {
	  case DRW_EXPOSED:
	    // If the parent drawable is fully exposed, we never need to draw
	    clipStatus = DRW_OBSCURED ;
	    wsClipList.num_irects = 0 ;
	    wsClipList.rects = NULL ;
	    break ;

	  case DRW_OBSCURED:
	    // If the parent drawable is fully obscured,
	    // we need to draw entire window in backing store.
	    clipStatus = DRW_EXPOSED;
	    wsClipList.num_irects = 1 ;
	    wsClipList.rects = new Xgl_irect[1] ;
	    wsClipList.rects[0].xmin = windowX ;
	    wsClipList.rects[0].ymin = windowY ;
	    wsClipList.rects[0].xmax = windowX + windowWidth ;
	    wsClipList.rects[0].ymax = windowY + windowHeight ;
	    break ;

	  case DRW_CLIPPED:
	    // complex clip.  If it's too complex, just specify whole
	    // window as the drawable.
	    clipStatus = DRW_CLIPPED;

	    // scan through base cliplist looking for holes, that become
	    // rects in the retained cliplist.  Luckily, this is made easier
	    // by the format that X/NeWS DGA uses to represent rectlists which
	    // makes it impossible to create overlapping rectangles:
	    //
	    //	+------+
	    //	| X    |
	    //	| X  X |
	    //	|    X |
	    //	+--- --+

	    nirect = baseCliplist.num_irects ;
	    irect = baseCliplist.rects ;
	    norect = 0 ;
	    orect = tmp_rectlist ;
	    y = 0 ;
	    x = 0 ;
	    while( nirect > 0  &&  norect < MAX_R_CLIP )
	    {
	      if( irect->ymin-y0> y )	// we have a rect that stretches all
	      {				// the way to right edge
		if( windowWidth > x )
		  add_rect(orect, norect, windowX+x, windowY+y,
			windowX + windowWidth, windowY + irect->ymin-y0) ;
		y = irect->ymin-y0 ;
		x = 0 ;
	      }
	      else if( irect->xmin-x0 > x ) // we have a rect partially across
	      {
		add_rect(orect, norect, x+windowX,y+windowY,
			irect->xmin-x0+windowX, irect->ymax-y0+windowY) ;
		x = irect->xmax-x0 ;
		++irect ; --nirect;
	      }
	      else			// we're up against one
	      {
		x = irect->xmax-x0 ;
		++irect ; --nirect;
	      }
	    }


	    // Finally, if we're still not over the edge, there's one
	    // more rect in the lower-right corner.

	    if( windowWidth > x  &&  windowHeight > y )
	      add_rect(orect, norect, windowX+x, windowY+y,
		    windowX + windowWidth, windowY + windowHeight) ;

	    // OK, if norect >= MAX_R_CLIP, bag it and just use one
	    // big clip rect.

	    if( norect >= MAX_R_CLIP ) {
	      norect = 1 ;
	      tmp_rectlist[0].xmin = windowX ;
	      tmp_rectlist[0].ymin = windowY ;
	      tmp_rectlist[0].xmax = windowX + windowWidth ;
	      tmp_rectlist[0].ymax = windowY + windowHeight ;
	    }

	    // Finally, copy to struct.  TODO: just pre-allocate
	    // MAX_R_CLIP rects in struct and lose the copy?

	    if( wsClipList.rects != NULL )
	      XGLI_DELETE_ARRAY(wsClipList.rects);

	    wsClipList.num_irects = norect ;
	    wsClipList.rects = new Xgl_irect[norect] ;
	    for(orect = tmp_rectlist, irect=wsClipList.rects; --norect >= 0;)
	      *irect++ = *orect++ ;
	  break ;
	}
	clipFlag = TRUE ;
}

//
// update (open/close) devFd here
//

Xgl_boolean
XglDrawableRtn::checkRtn()
{
    TRACE("XglDrawableRtn::checkRtn");

    char* rtn_dev_name;

    // TODO: Need dgawin from base device!  Should we set it in
    //       grabRetainedWindow() as a member data of DrawableRtn??
    Dga_window base_dgawin = baseDrw->getDgaWindow();

    Xgl_boolean retained = dga_rtn_active(base_dgawin) ? TRUE : FALSE;

    if (retained) {
        // check if cached in HW 
        cachedInHw = dga_rtn_cached(base_dgawin);

        if (cachedInHw && (cachedInHw != DGA_RTN_SAME_DEV)) {
            // TODO: devFbType may not be needed any more
            // get devFbType for use in getPipeName()

            dga_rtn_devtype(base_dgawin, &devFbType, &rtn_dev_name);

            if (devFd != -1 && (devFd != baseDrw->getDevFd())) 
                close(devFd);

            if (strcmp(rtn_dev_name, baseDrw->getDeviceName())) {
                // not the same device as the base device
                // close previous Fb and open new ones
                if ((devFd =  open(rtn_dev_name, O_RDWR, 0)) < 0) {
                    // TODO: ERROR!!
                    //xgli_sys_error_report(XGL_ERR_NUM(-22), "xgli_rtn_cg6_init");
#ifdef XGL_DBG
                    fprintf(xgli_err,"backing store device open filed - devFd = -1\n");
#endif
                    devFd = -1;
                }
            }
            else 
                devFd = baseDrw->getDevFd();
        }
    }

    if (!retained || !cachedInHw) {	// close any previously opened Fb
        if (devFd != -1 && (devFd != baseDrw->getDevFd())) {
            close(devFd);
            devFd = -1;
        }
    }

    return retained;
}


const char*
XglDrawableRtn::getPipeName() const
{
    if (cachedInHw)	        // retained memory in frame buffer
        return matchFbModule(devFbType);
    else			// retained in system memory
        return "xglSUNWmem";
}

