
#ident "@(#)screen.c	1.1 91/04/08 OWLOGIN SMI"



#include "misc.h"
#include <X11/Xutil.h>

#include <pwd.h>
#include <string.h>


/*
 * isColorDisplay -- check to see if the display supports color.
 */
static Bool
isColorScreen(screen, visInfo, nvis)
    int screen;
    XVisualInfo *visInfo;
    int nvis;
{
    int             i;

    for (i = 0; i < nvis; ++i) {
	if (visInfo[i].screen == screen) {
	    switch(visInfo[i].class) {
		case StaticColor:
		case PseudoColor:
		case GrayScale:
		case DirectColor:
			return True;
			/* NOTREACHED */
			break;
		default:
			break;
	    }
	}
    }
    return False;
}

#define gray50_width 8
#define gray50_height 8
static char gray50_bits[] = {
    0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa
};


static void
SetWorkspaceColor(dpy, screen)
    Display *dpy;
    int screen;
{
    XColor color;
    Window root;

    root = RootWindowOfScreen(ScreenOfDisplay(dpy, screen));

    if (*(GR.WorkspaceColor) == '#') {
	(void) XParseColor(dpy, DefaultColormap(dpy, screen),
		GR.WorkspaceColor, &color);
	(void) XAllocColor(dpy, DefaultColormap(dpy, screen), &color);
    } else {
	XAllocNamedColor(dpy, DefaultColormap(dpy, screen),
		GR.WorkspaceColor, &color, &color);
    }
    XSetWindowBackground(dpy, root, color.pixel);
    XClearWindow(dpy, root);
    return;
}


static void
SetWorkspaceGray(dpy, screen)
    Display *dpy;
    int screen;
{
    GC gc;
    XGCValues gcv;
    Pixmap pixmap;
    Pixmap bitmap;
    Window root;

    root = RootWindowOfScreen(ScreenOfDisplay(dpy, screen));

    bitmap = XCreateBitmapFromData(dpy, root,
	       gray50_bits, gray50_width, gray50_height);

    gcv.foreground = BlackPixel(dpy, screen);
    gcv.background = WhitePixel(dpy, screen);
    gc = XCreateGC(dpy, root, GCForeground|GCBackground, &gcv);

    pixmap = XCreatePixmap(dpy, root, gray50_width, gray50_height,
	(unsigned int)DefaultDepth(dpy, screen));

    XCopyPlane(dpy, bitmap, pixmap, gc, 0, 0, gray50_width, gray50_height,
	0, 0, (unsigned long)1);
    XSetWindowBackgroundPixmap(dpy, root, pixmap);

    XFreeGC(dpy, gc);
    XFreePixmap(dpy, bitmap);
    XFreePixmap(dpy, pixmap);
    XClearWindow(dpy, root);
    return;
}



void
InitScreens(dpy)
    Display *dpy;
{
    XVisualInfo *visInfo;
    int nvis, screen;

    /*
     * Get all visual information (for all screens) from server
     */
    visInfo = XGetVisualInfo(dpy, VisualNoMask, (XVisualInfo *)NULL, &nvis);

    for (screen = 0; screen < ScreenCount(dpy); screen++) {
	if (isColorScreen(screen, visInfo, nvis)) {
	    SetWorkspaceColor(dpy, screen);
	} else {
	    SetWorkspaceGray(dpy, screen);
	}
    }
    return;
}
