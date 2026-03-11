
#ifndef lint
static  char sccsid[] = "@(#)desktop.c 1.16 92/08/28 Copyr 1992 Sun Micro";
#endif

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc
 */


#include <stdio.h>

#ifdef SVR4
#include <sys/fbio.h>
#include <sys/fcntl.h>
#include <sys/filio.h>
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#include <sun/fbio.h>
#endif

#include <X11/Xlib.h>
#include <X11/cursorfont.h>

	/* Sundiag stuffs */
#include <sdrtns.h>
#include <libonline.h> 

#include "errmsg.h"
#include "gttest.h"

#define DEFAULT_DISPLAY ":0.0"

extern
u_int	lock_screen;		/* Flag to enable window locking */

Bool    iskeyboard() ;
static  XEvent    event;
Display *dsp = NULL ;
Window  w  ;

char    display[80];

static  Pixmap  lockc ;
static  Pixmap  lockm ;         /* pixmaps for cursor and mask */
XColor  dummy ;
static  char    no_bits[] = {0} ;
char    keystr  [5] ;



int
lock_desktop(devname)
char *devname;
{

   /*************************************************************/
   /*								*/
   /*  The following code lockup the window system so that	*/
   /*  test code can write/read the framebuffer			*/
   /*								*/
   /*************************************************************/
   XSetWindowAttributes xswa ;
   Status       status ;
   Cursor mycursor ;
    

    /* If window locking is disable */
    if (!lock_screen)
    {
        dsp = NULL;
        TRACE_OUT
        return(-1);
    }

#ifdef SVR4
    (void)gethostname(display, 80) ;
#endif

    /* If default FB */
    if (!strcmp(devname,FRAME_BUFFER_DEVICE_NAME,DEVICE_NAME_SIZE))
        strcat(display, DEFAULT_DISPLAY);

    /* If other FB */
    else if (!strncmp(devname,FRAME_BUFFER_DEVICE_NAME,DEVICE_NAME_SIZE-1)) {
        strcat(display,":0.");
        strcat(display, devname+DEVICE_NAME_SIZE-1);
    }

    /* If no window server running */
    if (!(dsp = XOpenDisplay(display))) {
	TRACE_OUT
        return(-1);
    }
		     
    lockc = XCreateBitmapFromData(dsp, RootWindow(dsp,0), no_bits, 1, 1);
    lockm = XCreateBitmapFromData(dsp, RootWindow(dsp,0), no_bits, 1, 1);
    mycursor = XCreatePixmapCursor(dsp, lockc, lockm, &dummy, &dummy, 0, 0);

    xswa.cursor = mycursor;
    xswa.override_redirect = True;
    xswa.event_mask = (KeyPressMask | KeyReleaseMask | ExposureMask) ;
				       
    w = XCreateWindow(dsp, RootWindow(dsp,0),
		   	0, 0,
		   	DisplayWidth(dsp, 0),
		   	DisplayHeight(dsp, 0),
		   	0, CopyFromParent, InputOutput, CopyFromParent,
		   	CWOverrideRedirect | CWCursor | CWEventMask, 
			&xswa);
	
    xswa.override_redirect = True;
    XSelectInput(dsp, w, KeyPressMask | KeyReleaseMask | ExposureMask | ResizeRedirectMask);
    XMapWindow(dsp, w);
    XRaiseWindow(dsp, w);

    XGrabKeyboard(dsp, w, True,
                  GrabModeAsync, GrabModeAsync, CurrentTime);
 
    status = XGrabPointer(dsp, w, False, ResizeRedirectMask,
                  GrabModeAsync, GrabModeAsync, None, mycursor,
                  CurrentTime);
    if (status != GrabSuccess) {
        send_message(SKIP_ERROR, CONSOLE, GRAB_POINTER_FAILED);
	return(-1);
    }
    
    return(1);
}


unlock_desktop()
{
     if (dsp) {

     	XUngrabPointer(dsp, CurrentTime);
     	XUngrabKeyboard(dsp, CurrentTime);
     	XLowerWindow(dsp,w);
     }
}

int
check_key()
{
	int i, len ;
	char ch ;

    	func_name = "check_key";
    	TRACE_IN

	/* if no window server running */
	if (!dsp) {
	    TRACE_OUT
	    return(0);
	}

	if (XPending(dsp)) {
	    XFlush(dsp);
	    XNextEvent(dsp, &event);
	    if ( event.type == KeyPress || event.type == KeyRelease )
	    {
		send_message(USER_ABORT, CONSOLE, USER_ABORT_MESSAGE);
		keystr[0] = '\0';
		len = XLookupString((XKeyEvent *) & event, keystr, 5, NULL, NULL);
		for (i=0; i< len; i++) {
		    ch = keystr[i];
		    switch (ch){
		    case 3:     /* Ctl-C */
		    case 127:   /* DEL */
			return(1);
			break ;
		    }
		}
	    }
	}

 	TRACE_OUT
	return(0);
}

