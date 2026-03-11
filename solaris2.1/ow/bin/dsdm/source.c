/*
 * @(#)source.c	1.4 91/07/03
 * Source a drop event (test of DSDM).
 */

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>


#define LONGSIZE(T) (sizeof(T)/sizeof(unsigned long))


char *ProgramName;
Atom ATOM_DRAGDROP_DSDM;
Atom ATOM_TIMESTAMP;
Atom ATOM_DRAGDROP_SITE_RECTS;
Atom ATOM_DRAGDROP_PREVIEW;
Atom ATOM_DRAGDROP_TRIGGER;

typedef struct _siterect {
    int screen;
    int sid;
    int wid;
    int x, y;
    unsigned width, height;
    unsigned flags;
} siterect_t;


#define GRABMASK (ButtonPressMask|ButtonReleaseMask|PointerMotionMask)


siterect_t *
PointerInSite(x, y, sites, nsites)
    int x;
    int y;
    siterect_t *sites;
    int nsites;
{
    siterect_t *s, *last;

    last = sites + nsites;

    for (s = sites; s < last; ++s) {
	if (x >= s->x &&
		y >= s->y &&
		x <  s->x + s->width &&
		y <  s->y + s->height)
	    return s;
    }
    return NULL;
}


void
Animate(dpy, data, nsites)
    Display *dpy;
    unsigned long *data;
{
    siterect_t *sites = (siterect_t *) data;
    siterect_t *cursite = NULL;
    siterect_t *prevsite = NULL;
    XEvent e;
    Cursor yes, no;
    Window wjunk;
    int x, y;
    int ijunk;
    Bool now_in, in;
    Bool done;
    XClientMessageEvent cm;

    yes = XCreateFontCursor(dpy, XC_center_ptr);
    no  = XCreateFontCursor(dpy, XC_X_cursor);

    XQueryPointer(dpy, DefaultRootWindow(dpy), &wjunk, &wjunk, &x, &y,
		  &ijunk, &ijunk, &ijunk);

    cursite = PointerInSite(x, y, sites, nsites);
    XGrabPointer(dpy, DefaultRootWindow(dpy), False, GRABMASK,
		 GrabModeAsync, GrabModeAsync, None, 
		 cursite != NULL ? yes : no,
		 CurrentTime);

    done = False;
    do {
	XMaskEvent(dpy, GRABMASK, &e);
	switch (e.type) {
	case ButtonPress:
	    break;
	case ButtonRelease:
	    cursite = PointerInSite(e.xbutton.x, e.xbutton.y, sites, nsites);
	    if (cursite == NULL ) {
		printf("%s: no drop destination found\n", ProgramName);
	    } else {
		/* generate LeaveNotify */
		cm.type = ClientMessage;
		cm.window = cursite->wid;
		cm.message_type = ATOM_DRAGDROP_PREVIEW;
		cm.format = 32;
		cm.data.l[0] = LeaveNotify;
		cm.data.l[1] = e.xbutton.time;
		cm.data.l[2] = (e.xbutton.x << 16) | e.xmotion.y;
		cm.data.l[3] = cursite->sid;
		cm.data.l[4] = 0;
		XSendEvent(dpy, cm.window, False, 0, &cm);

		printf("%s: found drop site at (%d,%d)\n",
		       ProgramName, e.xbutton.x, e.xbutton.y);
		printf("\tscreen=%d, wid=0x%08x, sid=0x%08x, flags=%d\n",
		       cursite->screen, cursite->wid, cursite->sid,
		       cursite->flags);
		printf("\trect=%dx%d+%d+%d\n",
		       cursite->width, cursite->height,
		       cursite->x, cursite->y);

#ifdef notdef
		/* generate the trigger event */
		cm.type = ClientMessage;
		cm.window = cursite->wid;
		cm.message_type = ATOM_DRAGDROP_TRIGGER;
		cm.format = 32;
		cm.data.l[0] = None;	/* XXX - selection name */
		cm.data.l[1] = e.xbutton.time;
		cm.data.l[2] = (e.xbutton.x << 16) | e.xmotion.y;
		cm.data.l[3] = cursite->sid;
		cm.data.l[4] = 0;	/* XXX - flags */
		XSendEvent(dpy, cm.window, False, 0, &cm);
#endif /* notdef */
	    }
	    done = True;
	    break;
	case MotionNotify:
	    prevsite = cursite;
	    cursite = PointerInSite(e.xmotion.x, e.xmotion.y, sites, nsites);
	    if ((prevsite == NULL) != (cursite == NULL)) {
		XChangeActivePointerGrab(dpy, GRABMASK,
		    cursite != NULL ? yes : no, CurrentTime);
	    }

	    if (prevsite != NULL && cursite != prevsite) {
		/* generate LeaveNotify */
		cm.type = ClientMessage;
		cm.window = prevsite->wid;
		cm.message_type = ATOM_DRAGDROP_PREVIEW;
		cm.format = 32;
		cm.data.l[0] = LeaveNotify;
		cm.data.l[1] = e.xmotion.time;
		cm.data.l[2] = (e.xmotion.x << 16) | e.xmotion.y;
		cm.data.l[3] = prevsite->sid;
		cm.data.l[4] = 0;
		XSendEvent(dpy, cm.window, False, 0, &cm);
	    }

	    if (cursite != NULL && cursite != prevsite) {
		/* generate EnterNotify */
		cm.type = ClientMessage;
		cm.window = cursite->wid;
		cm.message_type = ATOM_DRAGDROP_PREVIEW;
		cm.format = 32;
		cm.data.l[0] = EnterNotify;
		cm.data.l[1] = e.xmotion.time;
		cm.data.l[2] = (e.xmotion.x << 16) | e.xmotion.y;
		cm.data.l[3] = cursite->sid;
		cm.data.l[4] = 0;
		XSendEvent(dpy, cm.window, False, 0, &cm);
	    }
		
	    if (cursite != NULL && cursite == prevsite) {
		/* generate MotionNotify */
		cm.type = ClientMessage;
		cm.window = cursite->wid;
		cm.message_type = ATOM_DRAGDROP_PREVIEW;
		cm.format = 32;
		cm.data.l[0] = MotionNotify;
		cm.data.l[1] = e.xmotion.time;
		cm.data.l[2] = (e.xmotion.x << 16) | e.xmotion.y;
		cm.data.l[3] = cursite->sid;
		cm.data.l[4] = 0;
		XSendEvent(dpy, cm.window, False, 0, &cm);
	    }

	    break;
	}
    } while (!done);
    
    XUngrabPointer(dpy, CurrentTime);
    XFlush(dpy);
}


void
GetSites(dpy, win, prop)
    Display *dpy;
    Window win;
    Atom prop;
{
    Atom acttype;
    int fmt, nitems, remain;
    unsigned long *data;

    XGetWindowProperty(dpy, win, prop, 0L, 100000L, True,
		       AnyPropertyType, &acttype, &fmt, &nitems,
		       &remain, (unsigned char **) &data);
    if (acttype == None) {
	puts("couldn't get the property");
	return;
    }
    if (fmt != 32) {
	printf("property has invalid format (%d)\n", fmt);
	return;
    }
    if ((nitems % LONGSIZE(siterect_t)) != 0) {
	printf("property is invalid length (%d)\n", nitems);
	return;
    }
    Animate(dpy, data, nitems / LONGSIZE(siterect_t));
    XFree(data);
}


main(argc, argv)
    int argc;
    char **argv;
{
    Display *dpy;
    Window win;
    XSetWindowAttributes attr;
    XEvent e;
    XEvent reply;
    int junk;

    ProgramName = argv[0];

    dpy = XOpenDisplay(NULL);
    if (dpy == NULL) {
	fprintf(stderr, "%s: can't open display %s\n",
		ProgramName, XDisplayString(NULL));
	exit(1);
    }

    ATOM_DRAGDROP_DSDM = XInternAtom(dpy, "_SUN_DRAGDROP_DSDM", False);
    ATOM_TIMESTAMP = XInternAtom(dpy, "_SUN_TIMESTAMP", False);
    ATOM_DRAGDROP_SITE_RECTS = XInternAtom(dpy, "_SUN_DRAGDROP_SITE_RECTS",
					   False);
    ATOM_DRAGDROP_PREVIEW = XInternAtom(dpy, "_SUN_DRAGDROP_PREVIEW", False);
    ATOM_DRAGDROP_TRIGGER = XInternAtom(dpy, "_SUN_DRAGDROP_TRIGGER", False);

    attr.event_mask = PropertyChangeMask;
    win = XCreateWindow(dpy, DefaultRootWindow(dpy), 0, 0, 1, 1, 0, 0,
			InputOnly, CopyFromParent,
			CWEventMask, &attr);

    XChangeProperty(dpy, win, ATOM_TIMESTAMP, XA_INTEGER, 32,
		    PropModeReplace, &junk, 0);
    XSync(dpy, False);
    if (XCheckTypedWindowEvent(dpy, win, PropertyNotify, &e) == False) {
	puts("couldn't get timestamp???");
	exit(1);
    }
    XConvertSelection(dpy, ATOM_DRAGDROP_DSDM, ATOM_DRAGDROP_SITE_RECTS,
		      ATOM_DRAGDROP_SITE_RECTS, win, e.xproperty.time);

    while (1) {
	XNextEvent(dpy, &e);
	switch (e.type) {
	case SelectionNotify:
	    if (e.xselection.property == None) {
		printf("%s: SelectionNotify(none)\n", ProgramName);
	    } else {
		printf("%s: SelectionNotify(%s)\n", ProgramName,
		       XGetAtomName(dpy, e.xselection.property));
		GetSites(dpy, win, e.xselection.property);
	    }
	    exit(0);
	case PropertyNotify:
	    printf("%s: PropertyNotify(%s)\n", ProgramName,
		   XGetAtomName(dpy, e.xproperty.atom));
	    break;
	}
    }
}
