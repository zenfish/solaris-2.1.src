#ifndef lint
static char sccsid[] = "@(#)XGrabWin.c 1.5 91/05/02 Copyright 1990 Sun Microsystems";
#endif
/*-
 *-----------------------------------------------------------------------
 * XGrabWin.c - X11 Client Side interface to Window Grabber.
 * 
 * This code uses the standard R3 extension mechanism for sending the grab or
 * ungrab window requests. If the extension isn't present, it uses the un-used
 * protocol if the server is from Sun.
 *
 * The global state is only relevant to one display. Multiple displays
 * will have to be implemented via arrays of global data.
 *-----------------------------------------------------------------------
 */
#define	NEED_REPLIES
#define NEED_EVENTS

#include <string.h>

#include <X11/Xlibint.h>	/* from usr.lib/libX11 */
#include <X11/Xproto.h>		/* from usr.lib/libX11/include */
#include <Xext/wx.h>

#include <sys/socket.h>
#include <netinet/in.h>  
#include <sys/types.h>
				/* Unused requests	*/
#define X_GrabWindow	125	/* should be in Xproto.h */
#define X_UnGrabWindow	126	/* just before X_NoOperation */

#define BadCookie	0

static int X_WxExtensionCode;

static enum {
  NOT_INITIALIZED,
  USE_EXTENSION,
  USE_EXTRA_PROTOCOL,
  NOT_LOCAL_HOST
  } WxInitialized = NOT_INITIALIZED;

static
Initialize(dpy)
     register Display *dpy;
{
  int tmp;

  if (dpy->display_name[0] != ':') {
    char hostname[64];

    gethostname(hostname,64);
    if (strncmp("unix",dpy->display_name,4) &&
	strncmp("localhost",dpy->display_name,9) &&
	strncmp(hostname,dpy->display_name,strlen(hostname))) {
      WxInitialized = NOT_LOCAL_HOST;
      return;
    }
  }

  if (XQueryExtension(dpy, "SunWindowGrabber",&X_WxExtensionCode,
			      &tmp, &tmp))
    WxInitialized = USE_EXTENSION;
  else if (!strcmp(dpy->vendor,"X11/NeWS - Sun Microsystems Inc."))
    WxInitialized = USE_EXTRA_PROTOCOL;
}

int 
XGrabWindow(dpy, win)
     register Display *dpy;
     register Window win;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, win, req);
    req->pad = X_WxGrab;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;
  case USE_EXTRA_PROTOCOL:
    LockDisplay(dpy);
    GetResReq(GrabWindow, win, req);
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return (rep.data00);	/* GrabToken */
  case NOT_INITIALIZED:
     WxError(dpy,X_WxGrab);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}

int
XUnGrabWindow(dpy, win)
    register Display *dpy;
    register Window win;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, win, req);
    req->pad = X_WxUnGrab;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;		/* Status */
  case USE_EXTRA_PROTOCOL:
    LockDisplay(dpy);
    GetResReq(UnGrabWindow, win, req);
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return (rep.data00);	/* Status */
  case NOT_INITIALIZED:
    WxError(dpy,X_WxUnGrab);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}


int 
XGrabColormap(dpy, cmap)
     register Display *dpy;
     register Colormap cmap;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, cmap, req);
    req->pad = X_WxGrabColormap;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;
  case USE_EXTRA_PROTOCOL:
  case NOT_INITIALIZED:
    WxError(dpy,X_WxGrabColormap);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}

int
XUnGrabColormap(dpy, cmap)
     register Display *dpy;
     register Colormap cmap;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, cmap, req);
    req->pad = X_WxUnGrabColormap;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;		/* Status */
  case USE_EXTRA_PROTOCOL:
  case NOT_INITIALIZED:
    WxError(dpy,X_WxGrabColormap);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}


int 
XGrabRetainedWindow(dpy, win)
     register Display *dpy;
     register Window win;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, win, req);
    req->pad = X_WxGrabRetained;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;
  case USE_EXTRA_PROTOCOL:
  case NOT_INITIALIZED:
     WxError(dpy,X_WxGrabRetained);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}

int
XUnGrabRetainedWindow(dpy, win)
    register Display *dpy;
    register Window win;
{
  register xResourceReq *req;
  xGenericReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, win, req);
    req->pad = X_WxUnGrabRetained;
    (void) _XReply(dpy, (xReply *) &rep, 0, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    return rep.data00;		/* Status */
  case USE_EXTRA_PROTOCOL:
  case NOT_INITIALIZED:
    WxError(dpy,X_WxUnGrabRetained);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}


int
XGetRetainedPath(dpy, win, path)
    register Display *dpy;
    register Window win;
    char *path;
{
  register xResourceReq *req;
  xOWGXRtndPathReply rep;

  if (WxInitialized == NOT_INITIALIZED)
    Initialize(dpy);

  switch (WxInitialized) {
  case USE_EXTENSION:
    LockDisplay(dpy);
    GetResReq(WxExtensionCode, win, req);
    req->pad = X_WxGetRetainedPath;
    (void) _XReply(dpy, (xReply *) &rep,
		   (SIZEOF(xOWGXRtndPathReply) - SIZEOF(xReply)) >> 2, xFalse);
    UnlockDisplay(dpy);
    SyncHandle();
    strcpy(path, rep.path);
    return;
  case USE_EXTRA_PROTOCOL:
  case NOT_INITIALIZED:
    WxError(dpy,X_WxGetRetainedPath);
  case NOT_LOCAL_HOST:
    return BadCookie;
  }
}





static int
WxError (dpy,mc)
     Display *dpy;
     int mc;
{
  XErrorEvent event;
  extern int (*_XErrorFunction)();

  event.display = dpy;
  event.type = X_Error;
  event.error_code = BadImplementation;
  event.request_code = 0xff;	/* Means that we were requesting an extension*/
  event.minor_code = mc;
  event.serial = dpy->request;
  if (_XErrorFunction != NULL) {
    return ((*_XErrorFunction)(dpy, &event));
  }
  exit(1);
  /*NOTREACHED*/
}
