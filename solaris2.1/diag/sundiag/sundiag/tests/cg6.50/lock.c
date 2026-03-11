#ifndef lint
static  char sccsid[] = "@(#)lock.c 1.10 92/10/21 Copyr 1990 Sun Micro";
#endif

#include <stdio.h>

#include <sys/param.h>
#include "fbio.h"
#include <sys/fcntl.h>
#include <sys/filio.h>

#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <pixrect/pixrect.h>
#include "sdrtns.h"
#include "auto.h"

Bool    iskeyboard() ;
extern  XEvent event;
extern Display *dsp;
extern  w  ;
char             ProgramName;
char        newsserver[128];

extern  char display[80];

#define DEFAULT_DISPLAY ":0.0"
static  Pixmap  lockc ;
static  Pixmap  lockm ;         /* pixmaps for cursor and mask */
XColor  dummy ;
static  char    no_bits[] = {0} ;
char    keystr  [5] ;
extern	int	grabflag;
extern	int	lock_screen;


int
fblock(device_name)
char *device_name;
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
    char        hostname[MAXHOSTNAMELEN + 1];
    char        host[128];
    struct hostent *hp;
    u_int       port;
    char       *xdisplay;
    
   func_name = "fblock";
   TRACE_IN

    ProgramName='P';

    (void)gethostname(display, 80) ;
/*
  if(  (strcmp(device_name,"/dev/fbs/fb")==0)||
                (strcmp(device_name,"/dev/fbs/cgsix0")==0)) */
    strcat(display, ":0.0") ;
/*
  else if (strncmp(device_name,"/dev/fbs/cgsix",14)==0)
   {
        strcat(display,":0.");
        strcat(display, device_name+14);
    }
*/
  if (!lock_screen)
  {
    dsp = NULL;
    TRACE_OUT
    return(-1);
  }

    if (!(dsp = XOpenDisplay(display)))
      { TRACE_OUT
	return(-1); }
		     
    gethostname(hostname, MAXHOSTNAMELEN);
    xdisplay = DisplayString(dsp);
    if (xdisplay[0] == ':') {
        strcpy(host, hostname);
        sscanf(xdisplay, ":%u", &port);
    } else {
        sscanf(xdisplay, "%[^:]:%u", host, &port);
        if (strcmp(host, "unix") == NULL)
            strcpy(host, hostname);
    }
    port += 2000;
     
    hp = (struct hostent *)gethostbyname(host);
/*
    sprintf(newsserver, "%lu.%u;%s\n",
            ntohl(*(u_long *) hp->h_addr), port, host);
*/ 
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
    else grabflag = TRUE;
    ps_close_PostScript();
    if ((PostScriptInput = ps_open_server(newsserver)) == NULL) {
        fprintf(stderr, "%s: Can't contact the NeWS display\n", ProgramName);
        exit(1);
    }
    PostScript = psio_getassoc(PostScriptInput);

    ps_initconnection();

    ps_offscreen_off(w);
    ps_flush_PostScript();
/*
    ps_offscreen_on(w);
    ps_flush_PostScript();
*/
    TRACE_OUT
 
}

fbunlock()
{
     if ( dsp ) {
         XUngrabPointer(dsp, CurrentTime);
         XUngrabKeyboard(dsp, CurrentTime);
	if(w)
         XLowerWindow(dsp,w);
     }
    ps_offscreen_on(w);
    ps_flush_PostScript();
}

int
check4abort()
{
	int i, len ;
	char ch ;

	if ( !dsp ) return(0) ;
	if (XPending(dsp)) {
	    XFlush(dsp);
	    XNextEvent((Display *)dsp, &event);
	    if ( event.type == KeyPress || event.type == KeyRelease )
	    {
		keystr[0] = '\0';
		len = XLookupString((XKeyEvent *) & event, keystr, 5, NULL, NULL);
		for (i=0; i< len; i++) {
		    ch = keystr[i];
		    switch (ch){
		    case 3:     /* Ctl-C */
		    case 127:   /* DEL */
			(void) finish();
			return(1);
			break ;
		    }
		}
	    }
	}
	return(0);
}
