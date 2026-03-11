#ifndef lint
static char sccsid[] = "@(#)xmac.c 23.1 90/03/22";
#endif
/*-
 * xmac.c - X11 client to display MacPaint(TM) image files.
 *
 * Copyright (c) 1987-89 by Patrick J. Naughton (naughton@sun.com)
 *
 * Permission to use, copy, modify, and distribute this software and its
 * documentation for any purpose and without fee is hereby granted,
 * provided that the above copyright notice appear in all copies and that
 * both that copyright notice and this permission notice appear in
 * supporting documentation.
 *
 * This file is provided AS IS with no warranties of any kind.  The author
 * shall have no liability with respect to the infringement of copyrights,
 * trade secrets or any patents by this file or any part thereof.  In no
 * event will the author be liable for any lost revenue or profits or
 * other special, indirect and consequential damages.
 *
 * Comments and additions should be sent to the author:
 *
 *                     Patrick J. Naughton
 *                     Window Systems Group, MS 14-40
 *                     Sun Microsystems, Inc.
 *                     2550 Garcia Ave
 *                     Mountain View, CA  94043
 *                     (415) 336-1080
 *
 * Revision History:
 * 21-Jun-89: Made ICCCM compliant + better PS output.
 * 05-Dec-87: Added apple mouse cursor.
 * 04-Dec-87: Added Jim Fulton's fixes.
 *           Key trapping and better error messages.
 * 03-Dec-87: Added Jon Greenblatt and Terry Weissman's fixes.
 *           fixed "scanLine <= MAX_SCAN_LINE" and "PS-Adobe 1.0"
 * 01-Dec-87: Initial Release.
 *
 */

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include "xmac.icon"
#include "xmac.cursor"

#define	XMACPATH	"XMAC"
#define	BORDER_WIDTH	0
#define	HEADER_LENGTH	0x280
#define	MAX_LINES	720
#define	BYTES_WIDE	72
#define	MAX_NAME	64

#define	TRUE		1
#define	FALSE		0
typedef int boolean;

static XImage theImage = {
    0, 0,			/* width, height */
    0, XYBitmap, NULL,		/* xoffset, format, data */
    LSBFirst, 8,		/* byte-order, bitmap-unit */
    MSBFirst, 8, 1		/* bitmap-bit-order, bitmap-pad, depth */
};

char       *pname;
Display    *dsp = NULL;		/* important that this be inited */
Atom        kill_atom,
            prot_atom;
GC          gc;
Window      theWindow;
int         screen,
            geomStat;
XSizeHints  size_hints;

char        name[MAX_NAME];
unsigned char Pic[MAX_LINES][BYTES_WIDE];
int         scanLine;
boolean     PostScript;

typedef struct {
    long        flags;
    Bool        input;
    int         initial_state;
    Pixmap      icon_pixmap;
    Window      icon_window;	/* window to be used as icon */
    int         icon_x,
                icon_y;		/* initial position of icon */
    Pixmap      icon_mask;	/* icon mask bitmap */
    XID         window_group;	/* id of related window group */
}           TrueXWMHints;

TrueXWMHints xwmh = {
    InputHint,			/* flags */
    True,			/* input */
    0,				/* initial_state */
    0,				/* icon pixmap */
    0,				/* icon window */
    0, 0,			/* icon location */
    0,				/* icon mask */
    0				/* Window group */
};

/*
 * This routine loads the xmac file specified by the parameter.
 * It returns 0 on success and -1 on file not found...
 * It affects 3 globals...
 *  Pic : This is the big array that holds the image data...
 *  scanLine : The height of the image.
 *  name : The name of the image from the Macintosh.
 * It unpacks the MacPaint (RLL) format as per Bill Atkinson, Apple Computer.
 */
int
loadPic(fname)
    char       *fname;
{
    unsigned int i,
                j,
                k;
    unsigned char ch;
    int         nameLength;
    FILE       *picFile;

    if (!(picFile = fopen(fname, "r")))
	return -1;

    /* Skip null byte */
    getc(picFile);

    /* Get image name */
    if (!(nameLength = getc(picFile)))
	strcpy(name, "Untitled");
    else {
	for (i = 0; i < nameLength; i++)
	    name[i] = getc(picFile);
	name[nameLength] = 0;
    }

    /* skip over the rest of the header... */
    for (i = 2 + nameLength; i < HEADER_LENGTH; i++)
	getc(picFile);

    scanLine = 0;
    k = 0;

    while (scanLine < MAX_LINES) {
	ch = (unsigned char) getc(picFile);	/* Count byte */
	i = (unsigned int) ch;
	if (ch < 0x80) {	/* Unpack next (I+1) chars as is */
	    for (j = 0; j <= i; j++)
		if (scanLine < MAX_LINES) {
		    Pic[scanLine][k++] = (unsigned char) getc(picFile);
		    if (!(k %= BYTES_WIDE))
			scanLine++;
		}
	} else {		/* Repeat next char (2's comp I) times */
	    ch = getc(picFile);
	    for (j = 0; j <= 256 - i; j++)
		if (scanLine < MAX_LINES) {
		    Pic[scanLine][k++] = (unsigned char) ch;
		    if (!(k %= BYTES_WIDE))
			scanLine++;
		}
	}
    }

    fclose(picFile);
    return 0;
}


void
processEvents()
{
    XEvent      pe;
    XClientMessageEvent *ev = (XClientMessageEvent *) & pe;
#define BUFFERSIZE 10
    char        buffer[BUFFERSIZE];

    while (1) {
	XNextEvent(dsp, &pe);
	switch (pe.type) {
	case Expose:
	    XPutImage(dsp, theWindow, gc, &theImage,
		      0, 0, 0, 0,
		      theImage.width, theImage.height);

	    /* flush event queue of all exposure events... */
	    while (XCheckTypedEvent(dsp, Expose, &pe));
	    break;
	case NoExpose:
	case MapNotify:
	case UnmapNotify:
	    continue;
	case ClientMessage:
	    if (ev->message_type == prot_atom && ev->data.l[0] == kill_atom)
		return;
	    else
		continue;
	case KeyPress:
	    if (XLookupString(&pe, buffer, BUFFERSIZE, NULL, NULL) == 1) {
		switch (buffer[0]) {
		case 'q':
		case 'Q':
		case ' ':
		case '\033':	/* ESC */
		case '\003':	/* ^C */
		case '\004':	/* ^D */
		    return;
		}
	    }
	    continue;
	default:
	    fprintf(stderr, "%s:  unknown event type: %d\n",
		    pname, pe.type);
	    break;		/* shouldn't ever happen... */
	}
    }
}


void
usage()
{
    fprintf(stderr, "usage: %s fname.mac [-ps] [-geometry g] [-display d]\n",
	    pname);
    exit(1);
}


void
init(argc, argv)
    int         argc;
    char       *argv[];
{
    int         i;
    XGCValues   xgcv;
    XSetWindowAttributes xswa;
    Window      root;
    Visual      visual;
    Pixmap      applePixmap,
                appleMask;
    Cursor      appleCursor;
    XColor      FGcolor,
                BGcolor;
    char       *geom = NULL;
    char       *display = NULL;
    char       *fname,
               *thePath;
    char        fullPath[1024];
    int         failure;
    char       *s;
    int         n;

    extern char *getenv();

    fname = NULL;
    PostScript = FALSE;
    for (i = 1; i < argc; i++) {
	s = argv[i];
	n = strlen(s);
	if (!strncmp("-display", s, n)) {
	    if (++i >= argc)
		usage(s);
	    display = argv[i];
	} if (!strncmp("-geometry", s, n)) {
	    if (++i >= argc)
		usage(s);
	    geom = argv[i];
	} else if (!strncmp("-ps", s, n)) {
	    PostScript = True;
	} else
	    fname = argv[i];
    }

    if (!fname)
	usage();
    if ((thePath = getenv(XMACPATH)) != NULL) {
	strcpy(fullPath, thePath);
	strcat(fullPath, "/");
	strcat(fullPath, fname);
    } else {
	fullPath[0] = '\0';
    }

    failure = loadPic(fname);
    if (failure && fullPath[0])
	failure = loadPic(fullPath);
    if (failure) {
	fprintf(stderr, "%s:  unable to open \"%s\"", pname, fname);
	if (fullPath[0]) {
	    fprintf(stderr, " or \"%s\"", fullPath);
	}
	fprintf(stderr, ".\n");
	exit(1);
    }
    /* Don't display if dumping postscript... */
    if (PostScript) {
	dsp = NULL;
	return;
    }
    if (!(dsp = XOpenDisplay(display))) {
	fprintf(stderr, "%s:  unable to open display \"%s\".\n",
		pname, XDisplayName(display));
	exit(1);
    }
    screen = DefaultScreen(dsp);

    theImage.width = BYTES_WIDE * 8;
    theImage.height = scanLine;
    theImage.bytes_per_line = BYTES_WIDE;
    theImage.data = (char *) Pic;

    size_hints.x = 0;
    size_hints.y = 0;
    size_hints.width = theImage.width;
    size_hints.height = theImage.height;

    size_hints.flags = 0;
    if (geom) {
	geomStat = XParseGeometry(geom, &(size_hints.x),
				  &(size_hints.y),
				  &(size_hints.width),
				  &(size_hints.height));
	if (geomStat & (XValue | YValue)) {
	    size_hints.flags |= USPosition;
	}
	if (geomStat & (WidthValue | HeightValue)) {
	    size_hints.flags |= USSize;
	}
    }
    /* make the cursor */

    FGcolor.red = 0;
    FGcolor.green = 0;
    FGcolor.blue = 0;
    BGcolor.red = 0xffff;
    BGcolor.green = 0xffff;
    BGcolor.blue = 0xffff;

    applePixmap = XCreateBitmapFromData(dsp,
					RootWindow(dsp, screen),
				      apple_bits, apple_width, apple_height);
    appleMask = XCreateBitmapFromData(dsp,
				      RootWindow(dsp, screen),
				 apple_mask_bits, apple_width, apple_height);

    xswa.event_mask = ExposureMask | KeyPressMask;
    xswa.background_pixel = WhitePixel(dsp, screen);
    xswa.cursor = XCreatePixmapCursor(dsp, applePixmap, appleMask,
			       &FGcolor, &BGcolor, apple_x_hot, apple_y_hot);

    theWindow = XCreateWindow(dsp,
			      RootWindow(dsp, screen),
			      size_hints.x,
			      size_hints.y,
			      size_hints.width,
			      size_hints.height,
			      BORDER_WIDTH,
			      CopyFromParent, InputOutput, CopyFromParent,
			      CWEventMask | CWBackPixel | CWCursor,
			      &xswa);

    XSetStandardProperties(dsp, theWindow, name, "Xmac V1.3",
			   XCreateBitmapFromData(dsp, RootWindow(dsp, screen),
					 XMac_bits, XMac_width, XMac_height),
			   argv, argc, &size_hints);

    xgcv.foreground = BlackPixel(dsp, screen);
    xgcv.background = WhitePixel(dsp, screen);
    gc = XCreateGC(dsp, theWindow, GCForeground | GCBackground, &xgcv);

    XChangeProperty(dsp, theWindow, XA_WM_HINTS, XA_WM_HINTS, 32,
       PropModeReplace, (unsigned char *) &xwmh, sizeof(xwmh) / sizeof(int));
    kill_atom = XInternAtom(dsp, "WM_DELETE_WINDOW", False);
    prot_atom = XInternAtom(dsp, "WM_PROTOCOLS", False);
    XSetWMProtocols(dsp, theWindow, &kill_atom, 1);

    XMapWindow(dsp, theWindow);
}


void
finish()
{
    if (dsp) {
	XCloseDisplay(dsp);
	dsp = NULL;
    }
}


void
dumpPostScript()
{
    int         i,
                j;

    printf("%%!PS-Adobe1.0\n");
    printf("%%%%Creator: ");
    printf("xmac V1.3 - Copyright (c) 1989 - Patrick J. Naughton\n");
    printf("%%%%Pages: 1\n");
    printf("%%%%EndComments\n\n");

    printf("/buf %d string def\n\n", BYTES_WIDE);

    printf("%%%%EndProlog\n\n");

    printf("gsave\n");
    printf("18 18 translate\n");
    printf("%d %d scale\n", BYTES_WIDE * 8, MAX_LINES);
    printf("%d %d 1\n", BYTES_WIDE * 8, scanLine);
    printf("[%d 0 0 -%d 0 %d]\n", BYTES_WIDE * 8, scanLine, scanLine);
    printf("{ currentfile buf readhexstring pop } bind image\n");

    for (i = 0; i < scanLine; i++) {
	for (j = 0; j < BYTES_WIDE; j++)
	    printf("%02x", 0xff ^ Pic[i][j]);
	printf("\n");
    }
    printf("\ngrestore\nshowpage\n");
}


main(argc, argv)
    int         argc;
    char       *argv[];
{
    pname = argv[0];
    init(argc, argv);
    if (PostScript) {
	dumpPostScript();
    } else {
	processEvents();
	finish();
    }
    exit(0);
}
