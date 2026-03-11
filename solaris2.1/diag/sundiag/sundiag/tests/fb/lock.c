static char     sccsid[] = "@(#)lock.c 1.3 5/26/92 Copyright 1984 Sun Micro";

#include <stdio.h>

#ifdef SVR4
#include <sys/param.h>
#include <sys/fbio.h>
#include <sys/fcntl.h>
#include <sys/filio.h>
#else
#include <sun/fbio.h>
#endif

#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <pixrect/pixrect.h>

extern	int	lock_screen;
Bool    iskeyboard() ;
static  XEvent    event;
Display *dsp = NULL ;
Window  w  ;

#ifdef SVR4
char    display[80] ;
#else
char    *display = NULL ;
#endif SVR4

#define DEFAULT_DISPLAY ":0.0"
static  Pixmap  lockc ;
static  Pixmap  lockm ;         /* pixmaps for cursor and mask */
XColor  dummy ;
static  char    no_bits[] = {0} ;
char    keystr  [5] ;



int
fblock()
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
    
#ifdef SVR4
    (void)gethostname(display, 80) ;
    strcat(display, ":0.0") ;
#else
    display = DEFAULT_DISPLAY;
#endif 
    
    if (!lock_screen)
	return(-1);

    if (!(dsp = XOpenDisplay(display)))
        return(-1);
		     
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
    if (status != GrabSuccess)
        printf("grab of pointer unsucessful\n");
 
}

fbunlock()
{
     if ( dsp ) {
         XUngrabPointer(dsp, CurrentTime);
         XUngrabKeyboard(dsp, CurrentTime);
         XLowerWindow(dsp,w);
     }
}

int
check4abort()
{
	int i, len ;
	char ch ;

	if ( !dsp ) return(0) ;
	if (XPending(dsp)) {
	    XFlush(dsp);
	    XNextEvent(dsp, &event);
	    if ( event.type == KeyPress || event.type == KeyRelease )
	    {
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
	return(0);
}
