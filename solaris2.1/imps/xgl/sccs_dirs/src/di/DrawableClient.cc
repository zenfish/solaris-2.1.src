/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableClient.cc	1.39	92/10/23 SMI"

#include "xgli/Drawable.h"
#include "xgli/DrawableRtn.h"
#include "xgli/RasterWin.h"
#include "xgli/rtn_grab.h"
#include "xgli/utils.h"


//
// Constructors
//

XglDrawableClient::XglDrawableClient(Xgl_obj_desc *desc, XglDevice* dev)
	: XglDrawable(dev)
{
	Xgl_X_window*	p_window ;

	TRACE("XglDrawableClient::XglDrawableClient");
	lockType = DR_LK_MACRO ;
	type = XGL_WIN_X ;
	dgaWindow = NULL ;
        drawableRtn = NULL;

	p_window = (Xgl_X_window*)(desc->win_ras.desc);

	dpy = (Display *) p_window->X_display ;
	screen = p_window->X_screen ;
	win = (Window) p_window->X_window ;
}


//
// Destructor
//


XglDrawableClient::~XglDrawableClient()
{
	TRACE("XglDrawableClient::~XglDrawableClient");
	if( dgaWindow != NULL )
	  unGrabWindow() ;
}


//
//  Internal Functions
//


// XglDrawableClient functions


// Determine if DGA is possible on this window.  This may require
// creating an entire DGA context and then destroying it.
// TODO: do this without actually creating a DGA context.
// TODO: nuke this entirely.

Xgl_boolean XglDrawableClient::possible(Xgl_obj_desc* desc, XglDevice* dev)
{
	XglDrawableClient	*rval ;
	rval = grabWindow(desc, dev) ;
	if( rval != NULL )
	  rval->unGrabWindow() ;
	return rval != NULL ;
}


// Grab the window.  Return NULL on error.  There shouldn't be an
// error if possible() returned TRUE, but anything can happen.
// Note that the framebuffer is opened every time this function is
// called.  TODO: close fb here?

XglDrawableClient *
XglDrawableClient::grabWindow(Xgl_obj_desc* desc, XglDevice* dev)
{
        TRACE("XglDrawableClient::grabWindow");

	Xgl_X_window*	p_window ;
	Dga_token	token ;
	Dga_window	clientp ;
	Display		*dpy ;
	Window		win ;
	XglDrawableClient	*rval ;

        // TODO: check if desc != NULL ???
	XGLI_ASSERT( (desc->win_ras.type & XGL_WIN_MASK) == XGL_WIN_X ) ;
	p_window = (Xgl_X_window*)(desc->win_ras.desc);

#ifndef	_SOLARIS1
	DGA_INIT() ;
#endif

	dpy = (Display *) p_window->X_display ;
	win = (Window) p_window->X_window ;

	token = XDgaGrabWindow(dpy, win) ;
	if( token == 0 )
	  return NULL ;

	clientp = dga_win_grab(-1, token) ;
	if( clientp == NULL ) {
	  XDgaUnGrabWindow(dpy, win) ;
	  return NULL ;
	}

	rval = new XglDrawableClient(desc, dev) ;

	rval->dgaToken = token ;
	rval->dgaWindow = clientp ;
	rval->devFd = dga_win_devfd(clientp) ;	// TODO: nuke this?
//	rval->clipId = clientp->c_clipseq ;	// TODO: nuke this?

	/* excersize the lock TODO: nuke this */
	rval->winLock() ;
	rval->winUnLock() ;

	return rval ;
}


// Ungrab the window.  Return FALSE on error.  There shouldn't be an
// error, but anything can happen.  Currently assumes that there's
// one open of the frambuffer per grab, and closes the fb at this time.

Xgl_boolean
XglDrawableClient::unGrabWindow()
{
        TRACE("XglDrawableClient::unGrabWindow");

	Xgl_boolean	rval ;
	if( drawableRtn != NULL )
	  unGrabRetainedWindow() ;
	dga_win_ungrab(dgaWindow,1) ;	// ungrab and close fb.
	dgaWindow = NULL ;
	rval = XDgaUnGrabWindow(dpy,win) ;
	delete this ;
	return rval ;
}


Xgl_boolean
XglDrawableClient::matchDesc(Xgl_obj_desc* desc)
{
    Xgl_X_window*    loc_desc;

    if( (desc->win_ras.type & XGL_WIN_MASK) != XGL_WIN_X )
        return FALSE ;

    loc_desc  = (Xgl_X_window*)(desc->win_ras.desc);

    return ( dpy == loc_desc->X_display &&
             screen  == loc_desc->X_screen  &&
             win  == loc_desc->X_window   );
}


// Fills in the incoming data with the stored descriptor used
// at creation time. 

void
XglDrawableClient::getDescriptor(void *desc) const
{
	Xgl_X_window*	p_window = (Xgl_X_window*) desc;

	TRACE("XglDrawableClient::getDescriptor");

	p_window->X_display = (void *)dpy ;
	p_window->X_screen = screen ;
	p_window->X_window = (Xgl_usgn32) win ;
}


// Return character device name.  This is not a copy operation, it
// simply returns the string from the dga object.
const char *
XglDrawableClient::getDeviceName() const
{
	XGLI_ASSERT( dgaWindow != NULL ) ;
	return dga_win_fbname(dgaWindow) ;
}




Xgl_boolean
XglDrawableClient::grabRetainedWindow()
{
        TRACE("XglDrawableClient::grabRetainedWindow");

	int	flag ;
	caddr_t	devinfo ;
	u_char	typename[256] ;
	char	*name ;
	short	wid,hgt ;
	u_int	linebytes ;
	caddr_t	pixels ;
/*

	// First, negotiate with server.

	{
	  Screen *s = ScreenOfDisplay(dpy, screen) ;
	  if( ! DoesBackingStore(s) )
	    return FALSE ;

	  XWindowAttributes	atts ;
	  XGetWindowAttributes(dpy, win, &atts) ;
	  if( atts.backing_store == NotUseful)
	    return FALSE ;
	}
*/

	if( ! dga_rtn_grab(dgaWindow) )
	  return FALSE ;


	// TODO: Fill slave with data.
	// TODO: do we want to pass our own XglDevice, or a slave XglDevice?
	if (drawableRtn = new XglDrawableRtn(NULL, device, this)) {
            // TODO: should only be done in WIN_LOCK, right?
	    //       or cachedInHw will not be NEW_DEV anymore
	    // drawableRtn->windowUpdate() ;
	    return TRUE;
	}
        else
            return FALSE;
}


Xgl_boolean
XglDrawableClient::unGrabRetainedWindow()
{
        TRACE("XglDrawableClient::unGrabRetainedWindow");

	Xgl_boolean	rval ;

	XGLI_ASSERT( drawableRtn != NULL );

	rval = dga_rtn_ungrab(dgaWindow) ;

	delete drawableRtn;
        drawableRtn = NULL;

	return rval ;
}



Xgl_boolean
XglDrawableClient::grabWids(int nwids)
{
	// TODO: what if already grabbed?

	if( !XDgaGrabWids(dpy,win,nwids) )
	  return FALSE ;
	return TRUE ;
}


void
XglDrawableClient::getWid(int &nwid, int &start_wid, int &cur_wid) const
{
	Dga_widinfo *info = dga_win_widinfop(dgaWindow) ;
	nwid = info->number_wids ;
	start_wid = info->start_wid ;
	cur_wid = info->wid ;
}

Xgl_boolean
XglDrawableClient::grabFCS(int nfcs)
{
	// TODO: what if already grabbed?
	return XDgaGrabFCS(dpy,win,nfcs) ;
}


Xgl_boolean
XglDrawableClient::grabZbuf(int nzbuftype)
{
	// TODO: what if already grabbed?
	return XDgaGrabZbuf(dpy,win,nzbuftype) ;
}


Xgl_boolean
XglDrawableClient::grabStereo(int st_mode)
{
	// TODO: what if already grabbed?
	return XDgaGrabStereo(dpy,win,st_mode) ;
}




Xgl_boolean
XglDrawableClient::grabBuffers(int nbuffers)
{
	// TODO: what if already grabbed?

	if( !XDgaGrabBuffers(dpy,win,nbuffers) )
	  return FALSE ;

	if( dga_db_access(dgaWindow) ) {
	  XDgaUnGrabBuffers(dpy,win) ;
	  return FALSE ;
	}
	return TRUE; //buffers grabbed successfully
}



int
XglDrawableClient::unGrabBuffers()
{
	dga_db_release(dgaWindow) ;
	return XDgaUnGrabBuffers(dpy,win) ;
}

void
XglDrawableClient::setWriteBuffer(int buffer, int (*writefunc)(), caddr_t data)
{
	dga_db_write(dgaWindow, buffer, writefunc, data) ;
}

void
XglDrawableClient::setReadBuffer(int buffer, int (*readfunc)(), caddr_t data)
{
	dga_db_read(dgaWindow, buffer, readfunc, data) ;
}

void
XglDrawableClient::setDisplayBuffer(int buffer, int (*visfunc)(), caddr_t data)
{
	dga_db_display(dgaWindow, buffer, visfunc, data) ;
}

int
XglDrawableClient::dbDisplayComplete(int flag)
{
	return dga_db_display_complete(dgaWindow,flag) ;
}

void
XglDrawableClient::dbDisplayWait()
{
	dga_db_interval_wait(dgaWindow) ;
}

u_int
XglDrawableClient::dbGetWid()
{
	Dga_dbinfo	*dbinfo = dga_win_dbinfop(dgaWindow) ;
	return dbinfo->wid ;
}


// Get window's depth from window system.

Xgl_sgn32
XglDrawableClient::getWindowDepth()
{
	Window	root ;
	int	x,y ;
	unsigned int	w,h, bw;

        if (!windowDepth)
	    XGetGeometry(dpy,win, &root, &x,&y,&w,&h, &bw, (unsigned int*)&windowDepth) ;

	return windowDepth ;
}






#ifdef	COMMENT
// Grab a colormap.  Return FALSE on error.  This would mean that all
// colormap updates need to be done through the protocol.

Xgl_boolean
grabColor(Display* dpy, Colormap cmap)
{
    // TODO: grab colormap
    return FALSE ;
}


// Ungrab a colormap.  Return FALSE on error.  There shouldn't be an
// error, but anything can happen.

Xgl_boolean
unGrabColor(Display* dpy, Colormap cmap)
{
    // TODO: ungrab colormap
    return FALSE ;	// shouldn't have called me
}
#endif	/* COMMENT */



void
XglDrawableClient::resize()
{
	DGA_WIN_LOCK(dgaWindow) ;
	windowUpdate() ;
	DGA_WIN_UNLOCK(dgaWindow) ;
}



void
XglDrawableClient::windowUpdate()
{
    TRACE("XglDrawableClient::windowUpdate");

    short	x,y,y2, *ptr ;
    Xgl_irect	*rect ;
    Xgl_boolean update_rtn = FALSE;

    while (1) {
	if( dga_win_curschg(dgaWindow)  &&  CursorRopFunc != NULL ) {
	  dga_win_cursupdate(dgaWindow, cursupdate, (caddr_t)this) ;
        }

	if( dga_win_clipchg(dgaWindow) )
	{
	  clipFlag = TRUE ;

	  if( dga_win_empty(dgaWindow) )
	    clipStatus = DRW_OBSCURED ;
	  else if( !dga_win_obscured(dgaWindow) )	// TODO: bug in libdga?
	    clipStatus = DRW_CLIPPED ;
	  else
	    clipStatus = DRW_EXPOSED ;

	  // grab cliplist.

	  // free old cliplists
	  if( clipsrc == DR_CL_MERGED ) {
	    XGLI_DELETE_ARRAY(mergeClipList.rects);
	  }
	  clipsrc = DR_CL_NONE ;

	  if( wsClipList.rects != NULL ) {
	    XGLI_DELETE_ARRAY(wsClipList.rects);
	  }

	  // Get the bounding box
	  { int x,y,w,h ;
	    dga_win_bbox(dgaWindow, &x, &y, &w, &h) ;
	    windowX = x ;
	    windowY = y ;
	    windowWidth = w ;
	    windowHeight = h ;
	  }

	  // count the rects
	  ptr = dga_win_clipinfo(dgaWindow) ;
	  wsClipList.num_irects = 0 ;
	  while((y=*ptr++) != DGA_Y_EOL) {
	    y = *ptr++ ;
	    while( (x=*ptr++) != DGA_X_EOL ) {
	      x = *ptr++ ;
	      ++ wsClipList.num_irects ;
	    }
	  }

	  if( wsClipList.num_irects > 0 ) {
	    wsClipList.rects = new Xgl_irect[wsClipList.num_irects] ;

	    // get the rects
	    ptr = dga_win_clipinfo(dgaWindow) ;
	    rect = wsClipList.rects ;
	    while((y=*ptr++) != DGA_Y_EOL) {
	      y2 = *ptr++ ;
	      while( (x=*ptr++) != DGA_X_EOL ) {
		rect->xmin = x ;
		rect->xmax = *ptr++ ;
		rect->ymin = y ;
		rect->ymax = y2 ;
		++rect ;
	      }
	    }
	  }

          if (drawableRtn)
              update_rtn = TRUE;	// need to update drawableRtn at the end
	}

        // TODO:
        //     - should test for RasterWin::doRetained instead?
        // TODO: should call RasterWin::updateRtnDevice()
        //       should the drawable cache a device pointer then?
        //     - The whole routine should be within an infinite while loop.
        //       If RasterWin::updateRtnDevice() did a DGA_WIN_UNLOCK(),
        //       it will continue until lock is not broken.
	// TODO: are we sure that device points to a RasterWin?
        if (device &&
	   ((XglRasterWin *)device)->getDoRetained() &&
	   dga_win_rtnchg(dgaWindow)) {
            // TODO: should we avoid potentially redundant drawable update?
            update_rtn = TRUE;

            if (((XglRasterWin *)device)->updateRtnDevice()) {  // lock broken
#ifdef XGL_DBG
                // TODO: remove
                fprintf(xgli_err,"Cont... windowUpdate\n");
#endif
                continue;		  // w/ the outer while loop 
            }
        }

	if (update_rtn) {	// drawableRtn is NON-NULL
	    drawableRtn->windowUpdate() ;
        }

        TRACE("Exiting ... XglDrawableClient::windowUpdate");

        break;
    }
}


void
XglDrawableClient::winLock_f()
{
	DGA_WIN_LOCK(dgaWindow) ;
	if( DGA_WIN_MODIF(dgaWindow) )
	  windowUpdate() ;
}


void
XglDrawableClient::winUnLock_f()
{
	DGA_WIN_UNLOCK(dgaWindow) ;
}


void
cursupdate(caddr_t tptr, Dga_window, int x,int y, Dga_curs_memimage *mptr)
{
	XglDrawableClient	*drawable = (XglDrawableClient *) tptr ;

	XGLI_ASSERT(drawable->CursorRopFunc != NULL) ;

	if( drawable->CursorRopFunc != NULL ) {
	  drawable->CursorRopFunc(drawable->getDevice(), x,y,
		mptr->width,mptr->height,
		mptr->depth, mptr->linebytes, drawable->CursorRopClient,
		mptr->memptr) ;
	}
}
