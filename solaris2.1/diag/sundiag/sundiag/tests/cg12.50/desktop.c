#ifndef lint
static  char sccsid[] = "@(#)desktop.c 1.5 92/04/21 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */
#define _SYS_ATTR_H
#define O_RDONLY        0               /* +1 == FREAD */
#define O_WRONLY        1               /* +1 == FWRITE */
#define O_RDWR          2               /* +1 == FREAD|FWRITE */
#include <stdio.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/filio.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <dga/dga.h>

#include <sdrtns.h>     /* sdrtns.h should always be included */

#include <cg12.h>

Bool    iskeyboard();
extern  evnt;
extern  w;
/*
Display *dspl=NULL; */
extern Display *dspl;
char    display[30] ;
#define DEFAULT_DISPLAY ":0.0"
static  Pixmap  lockc;
static  Pixmap  lockm;         /* pixmaps for cursor and mask */
XColor  dummy;
static  char    no_bits[] = {0};
char    keystr  [5];
int 	done = 0;
#define	DEVNAMESIZE	20
#define	FRAME_BUFFER_DEVICE_NAME	"/dev/cgtwelve0"

static
int		root_fd = -1,
		winfd = -1;
static
char		devname[DEVNAMESIZE];

extern char errmsg_list[];


/**********************************************************************/
decipher_status(stat, msg)
/**********************************************************************/
int stat;
char *msg;
{
        switch (stat) {
                case 1: strcpy(msg, (char *)errmsg_list[54]); break;
                case 2: strcpy(msg, (char *)errmsg_list[55]); break;
                case 3: strcpy(msg, (char *)errmsg_list[56]); break;
                case 4: strcpy(msg, (char *)errmsg_list[57]); break;
		default: strcpy(msg, (char *)errmsg_list[58]);
        }
}


/**********************************************************************/
lock_desktop(dev)
/**********************************************************************/
char *dev;
/* Determine if SunView (or XView) is running on the the current
 * frame buffer.  If yes, lock the screen for test operations and
 * return 1. Otherwise return -1.
 */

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
   char errmsg[128];
   Dga_token token;
    
   func_name = "lock_desktop";
   TRACE_IN

    display[0]='\0';
    (void)gethostname(display, 80) ;
    strcat(display, ":0.0") ;
    if (!(dspl = XOpenDisplay(display))) {
	TRACE_OUT
	return(-1);
    }
   
    lockc = XCreateBitmapFromData((Display *)dspl, RootWindow((Display *)dspl,0), no_bits, 1, 1);
    lockm = XCreateBitmapFromData((Display *)dspl, RootWindow((Display *)dspl,0), no_bits, 1, 1);
    mycursor = XCreatePixmapCursor((Display *)dspl, lockc, lockm, &dummy, &dummy, 0, 0);

    xswa.cursor = mycursor;
    xswa.override_redirect = True;
    xswa.event_mask = (KeyPressMask | KeyReleaseMask | ExposureMask) ;
				       
    w = XCreateWindow((Display *)dspl, RootWindow((Display *)dspl,0),
		   	0, 0,
		   	DisplayWidth((Display *)dspl, 0),
		   	DisplayHeight((Display *)dspl, 0),
		   	0, CopyFromParent, InputOutput, CopyFromParent,
		   	CWOverrideRedirect | CWCursor | CWEventMask,
			&xswa);
	
    xswa.override_redirect = True;
    XSelectInput((Display *)dspl, w, KeyPressMask | KeyReleaseMask |
		 ExposureMask | ResizeRedirectMask);
    XMapWindow((Display *)dspl, w);
    XRaiseWindow((Display *)dspl, w);

    /* token = XDgaGrabWindow((Display *)dspl, w); */

    status = XGrabKeyboard((Display *)dspl, w, True,
                  GrabModeAsync, GrabModeAsync, CurrentTime);

    if (status != GrabSuccess) {
	decipher_status(status, errmsg);
        send_message(SKIP_ERROR, CONSOLE, errmsg_list[53], errmsg);
    }
 
    status = XGrabPointer((Display *)dspl, w, False, ResizeRedirectMask,
                  GrabModeAsync, GrabModeAsync, None, mycursor,
                  CurrentTime);

    if (status != GrabSuccess) {
	decipher_status(status, errmsg);
        send_message(SKIP_ERROR, CONSOLE, errmsg_list[52], errmsg);
    }

    TRACE_OUT
    return (1);


}

/**********************************************************************/
unlock_desktop()
/**********************************************************************/
/* Unlock the desktop */
{

    func_name = "unlock_desktop";
    TRACE_IN

  if((Display *)dspl){
    XUngrabPointer((Display *)dspl, CurrentTime);
    XUngrabKeyboard((Display *)dspl, CurrentTime);
   if(w) {
    XLowerWindow((Display *)dspl, w);
    XUnmapWindow((Display *)dspl, w);}
    /* XDgaUnGrabWindow((Display *)dspl, w); */
    XCloseDisplay((Display *)dspl);
 }
    TRACE_OUT
    return 0;

}
     


/**********************************************************************/
check_key()
/**********************************************************************/
/* exit immediately if Ctrl-C has been hit during a screen lock,
 * otherwise, return 0 */

{

	int i, len ;
	char ch ;

    	func_name = "check_key";
    	TRACE_IN

	if((Display *)dspl)
	if (XPending((Display *)dspl)) {
	    XFlush((Display *)dspl);
	    XNextEvent((Display *)dspl, (XEvent *) &evnt);
/*
	    if ( evnt->type == KeyPress || evnt->type == KeyRelease )
	    {
		send_message(USER_ABORT, CONSOLE, errmsg_list[59]);
*/
		keystr[0] = '\0';
		len = XLookupString((XKeyEvent *) & evnt, keystr, 5, NULL, NULL);
		for (i=0; i< len; i++) {
		    ch = keystr[i];
		    switch (ch){
		    case 3:     /* Ctl-C */
		    case 127:   /* DEL */
			(void)finish();
			return(1);
			break ;
	            case ((int) 'q'):
			return (int)'q';
		    }
		}
	    }
/*
	}
*/
	
	TRACE_OUT 

	return(0);

}
