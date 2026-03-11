/* $Header: ico.c,v 1.1 87/09/11 08:23:25 toddb Exp $ */
/***********************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/
/******************************************************************************
 * Description
 *	Display a wire-frame rotating icosahedron, with hidden lines removed
 *
 * Arguments:
 *	-r		display on root window instead of creating a new one
 *	=wxh+x+y	X geometry for new window (default 600x600 centered)
 *	host:display	X display on which to run
 * (plus a host of others, try -help)
 *****************************************************************************/
/* Additions by jimmc@sci:
 *  faces and colors
 *  double buffering on the display
 *  additional polyhedra
 *  sleep switch
 */


#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>

#ifdef SYSV
#ifndef bcopy
#define bcopy(a,b,c) memmove(b,a,c)
#endif
#ifndef bzero
#define bzero(a,b) memset(a,0,b)
#endif
#ifndef index
#define index(a,b) strchr(a,b)
#endif
#endif

typedef double Transform3D[4][4];

#include "polyinfo.h"	/* define format of one polyhedron */

/* Now include all the files which define the actual polyhedra */
Polyinfo polys[] = {
#include "allobjs.h"
};
int polysize = sizeof(polys)/sizeof(polys[0]);

typedef struct {
	int prevX, prevY;
	unsigned long *plane_masks;	/* points into dbpair.plane_masks */
	unsigned long enplanemask;	/* what we enable for drawing */
	XColor *colors;		/* size = 2 ** totalplanes */
	unsigned long *pixels;	/* size = 2 ** planesperbuf */
} DBufInfo;

typedef struct {
	int planesperbuf;
	int pixelsperbuf;	/* = 1<<planesperbuf */
	int totalplanes;	/* = 2*planesperbuf */
	int totalpixels;	/* = 1<<totalplanes */
	unsigned long *plane_masks;	/* size = totalplanes */
	unsigned long pixels[1];
	int dbufnum;
	DBufInfo bufs[2];
	DBufInfo *drawbuf, *dpybuf;
} DBufPair;

DBufPair dbpair;

XColor bgcolor,fgcolor;

extern GC XCreateGC();
extern long time();
#ifndef SYSV
extern long random();
#endif

Colormap init_colors(), create_cmap();

Display *dpy;
Window win;
int winWidth, winHeight;
Colormap cmap;
GC gc;
Atom	protocol_atom, kill_atom;

int dsync = 0;
int dblbuf = 0;
int sleepcount = 0;
int isleepcount = 5;
int numcolors = 0;
char **colornames;	/* points into argv */
int dofaces = 0;
int doedges = 1;
Visual	*visual;

Polyinfo *findpoly();
usage()	
{
	fprintf(stderr, "usage: ico [host:display.screen] [=geom] \
[-r] [-d pattern] [-i] [-dbl] [-faces] [-noedges] \
[-sleep n] [-obj object] [-objhelp] [-colors color-list]\n");
	fprintf(stderr, "-d   use dashed lines (supply a bit pattern)\n");
	fprintf(stderr, "-i   inverted\n");
	fprintf(stderr, "-dbl use double buffering on the display\n");
	fprintf(stderr, "-faces  draw faces\n");
	fprintf(stderr, "-noedges  don't draw edges\n");
	fprintf(stderr, "-obj object   specify what object to draw\n");
	fprintf(stderr, "-objhelp      give help on what objects are available\n");
	fprintf(stderr, "-sleep n  sleep for n seconds between each frame\n");
	fprintf(stderr, "-colors color-list  list of colors to use on faces\n");
	exit(1);
}

/******************************************************************************
 * Description
 *	Main routine.  Process command-line arguments, then bounce a bounding
 *	box inside the window.  Call DrawIco() to redraw the icosahedron.
 *****************************************************************************/

main(argc, argv)
int argc;
char **argv;
	{
	char *display = NULL;
	char *geom = NULL;
	int useRoot = 0;
	int fg, bg;
	int invert = 0;
	int dash = 0;

	int winX, winY;
	unsigned int winW, winH;
	XSetWindowAttributes xswa;
	XWindowAttributes xwa;


	Polyinfo *poly;		/* the poly to draw */
	int icoX, icoY;
	int icoDeltaX, icoDeltaY;
	int icoW, icoH;

	XEvent xev;
	XGCValues xgcv;

	/* Process arguments: */

	poly = findpoly("icosahedron");	/* default */

	while (*++argv)
		{
		if (**argv == '=') 
			geom = *argv;
		else if (index(*argv, ':'))
			display = *argv;
		else if (!strcmp (*argv, "-d"))
			if (*++argv)
				dash = atoi(*argv);
			else
				usage();
		else if (!strcmp(*argv, "-colors")) {
			colornames = ++argv;
			for ( ; *argv && *argv[0]!='-'; argv++) ;
			numcolors = argv - colornames;
			--argv;
		}
		else if (!strcmp (*argv, "-dbl"))
			dblbuf = 1;
		else if (!strcmp(*argv, "-noedges"))
			doedges = 0;
		else if (!strcmp(*argv, "-faces"))
			dofaces = 1;
		else if (!strcmp(*argv, "-i"))
			invert = 1;
		else if (!strcmp (*argv, "-sleep"))
			if (*++argv)
				sleepcount = atoi(*argv);
			else
				usage();
		else if (!strcmp (*argv, "-isleep"))
			if (*++argv)
				isleepcount = atoi(*argv);
			else
				usage();
		else if (!strcmp (*argv, "-obj"))
			if (*++argv)
				poly = findpoly(*argv);
			else
				usage();
		else if (!strcmp(*argv, "-dsync"))
			dsync = 1;
		else if (!strcmp(*argv, "-objhelp")) {
			giveObjHelp();
			exit(1);
		}
		else	{	/* unknown arg */
			usage();
			}
		}

	if (!dofaces && !doedges) icoFatal("nothing to draw");

	if (!(dpy= XOpenDisplay(display))) {
		perror("Cannot open display\n");
		exit(-1);
	        }

	protocol_atom = XInternAtom(dpy, "WM_PROTOCOLS", False);
	kill_atom = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
	/* Set up a graphics context: */

	gc = XCreateGC(dpy, RootWindow(dpy, DefaultScreen(dpy)), 0, NULL);
	win = RootWindow(dpy, DefaultScreen(dpy));

	visual = DefaultVisual(dpy, DefaultScreen(dpy));

	if (dofaces && numcolors>=1) {
	    int i,t,bits;
		bits = 0;
		numcolors += 2;	/* for bg */
		for (t=numcolors; t; t=t>>1) bits++;
		cmap = init_colors(bits);
		/* don't set the background color */
		for (i=0; i<(numcolors - 2); i++) {
			setBufColname(i+2,colornames[i]);
		}
		setDisplayBuf(cmap, dblbuf?1:0);	/* insert new colors */
		numcolors -= 2;
	}
	else if (dblbuf || dofaces) {
		cmap = init_colors(1);
	}
	else	{	/* no colors */
		init_mono();
		}
	if (!numcolors) numcolors=1;


	if (invert)	{
		bg = fgcolor.pixel;
		fg = bgcolor.pixel;
		}
	else	{
		fg = fgcolor.pixel;
		bg = bgcolor.pixel;
		}

	XSetForeground(dpy, gc, fg);
	XSetBackground(dpy, gc, bg);


	/* Set up window parameters, create and map window if necessary: */

	winW = 600;
	winH = 600;
	winX = (DisplayWidth(dpy, DefaultScreen(dpy)) - winW) >> 1;
	winY = (DisplayHeight(dpy, DefaultScreen(dpy)) - winH) >> 1;
	if (geom) 
		XParseGeometry(geom, &winX, &winY, &winW, &winH);

#ifdef DUMB_WM
	xswa.event_mask = EnterWindowMask | LeaveWindowMask;
#endif
	xswa.background_pixel = bg;
	xswa.border_pixel = fg;
	xswa.colormap = cmap;
	win = XCreateWindow(dpy, DefaultRootWindow(dpy), 
	    winX, winY, winW, winH, 0, 
	    DefaultDepth(dpy, DefaultScreen(dpy)), 
	    InputOutput, visual,
#ifdef DUMB_WM
	    CWEventMask | 
#endif
	    CWBackPixel | CWBorderPixel | CWColormap,
	    &xswa);
	XSetWMProtocols(dpy, win, &kill_atom, 1);
	XChangeProperty(dpy, win, XA_WM_NAME, XA_STRING, 8, 
			PropModeReplace, (unsigned char *)"Ico", 3);
	XMapWindow(dpy, win);
	if (XGetWindowAttributes(dpy,win,&xwa)==0) {
		icoFatal("cant get window attributes (size)");
	}
	winWidth = xwa.width;
	winHeight = xwa.height;


	if (dash)
		{
		xgcv.line_style = LineDoubleDash;
		xgcv.dashes = dash;
		XChangeGC(dpy, gc, GCLineStyle | GCDashList, &xgcv);
		}


	if (dsync)
		XSync(dpy, 0);

	/* Get the initial position, size, and speed of the bounding-box: */

	icoW = icoH = 150;
#ifdef SYSV
	srand((int) time(0) % 231);
	icoX = ((winW - icoW) * (rand() & 0xFF)) >> 8;
	icoY = ((winH - icoH) * (rand() & 0xFF)) >> 8;
#else
	srandom((int) time(0) % 231);
	icoX = ((winW - icoW) * (random() & 0xFF)) >> 8;
	icoY = ((winH - icoH) * (random() & 0xFF)) >> 8;
#endif
	icoDeltaX = 13;
	icoDeltaY = 9;


	/* Bounce the box in the window: */

	for (;;)
		{
		int prevX;
		int prevY;

		if (XPending(dpy))	{
			XNextEvent(dpy, &xev);
			if (xev.type == ClientMessage)	{
			XClientMessageEvent *ev = (XClientMessageEvent *)&xev;
			    if (ev->message_type == protocol_atom &&
				ev->data.l[0] == kill_atom)
					exit(0);
			}
#ifdef DUMB_WM
			if (xev.type == EnterNotify)
				XInstallColormap(dpy, cmap);
			else if (xev.type == LeaveNotify)
				XUninstallColormap(dpy, cmap);
#endif
			}

		prevX = icoX;
		prevY = icoY;

		icoX += icoDeltaX;
		if (icoX < 0 || icoX + icoW > winW)
			{
			icoX -= (icoDeltaX << 1);
			icoDeltaX = - icoDeltaX;
			}
		icoY += icoDeltaY;
		if (icoY < 0 || icoY + icoH > winH)
			{
			icoY -= (icoDeltaY << 1);
			icoDeltaY = - icoDeltaY;
			}

		drawPoly(poly, win, gc, icoX, icoY, icoW, icoH, prevX, prevY);
		}
	}

giveObjHelp()
{
int i;
Polyinfo *poly;
	printf("%-16s%-12s  #Vert.  #Edges  #Faces  %-16s\n",
		"Name", "ShortName", "Dual");
	for (i=0; i<polysize; i++) {
		poly = polys+i;
		printf("%-16s%-12s%6d%8d%8d    %-16s\n",
			poly->longname, poly->shortname,
			poly->numverts, poly->numedges, poly->numfaces,
			poly->dual);
	}
}

Polyinfo *
findpoly(name)
char *name;
{
int i;
Polyinfo *poly;
	for (i=0; i<polysize; i++) {
		poly = polys+i;
		if (strcmp(name,poly->longname)==0 ||
		    strcmp(name,poly->shortname)==0) return poly;
	}
	icoFatal("can't find object %s", name);
}

icoClearArea(x,y,w,h)
int x,y,w,h;
{
	if (dblbuf || dofaces) {
		XSetForeground(dpy, gc, dbpair.drawbuf->pixels[0]);
			/* use background as foreground color for fill */
		XFillRectangle(dpy,win,gc,x,y,w,h);
	}
	else {
		XClearArea(dpy,win,x,y,w,h,0);
	}
}

/******************************************************************************
 * Description
 *	Undraw previous polyhedron (by erasing its bounding box).
 *	Rotate and draw the new polyhedron.
 *
 * Input
 *	poly		the polyhedron to draw
 *	win		window on which to draw
 *	gc		X11 graphics context to be used for drawing
 *	icoX, icoY	position of upper left of bounding-box
 *	icoW, icoH	size of bounding-box
 *	prevX, prevY	position of previous bounding-box
 *****************************************************************************/
char drawn[MAXNV][MAXNV];

drawPoly(poly, win, gc, icoX, icoY, icoW, icoH, prevX, prevY)
Polyinfo *poly;
Window win;
GC gc;
int icoX, icoY, icoW, icoH;
int prevX, prevY;
	{
	static int initialized = 0;

	Point3D *v = poly->v;
	int *f = poly->f;
	int NV = poly->numverts;
	int NF = poly->numfaces;

	static Transform3D xform;
	static Point3D xv[2][MAXNV];
	static int buffer;
	register int p0;
	register int p1;
	register XPoint *pv2;
	XSegment *pe;
	register Point3D *pxv;
	static double wo2, ho2;
	XPoint v2[MAXNV];
	XSegment edges[MAXEDGES];
	register int i;
	int j,k;
	register int *pf;
	int facecolor;

	int pcount;
	double pxvz;
	XPoint ppts[MAXEDGESPERPOLY];

	/* Set up points, transforms, etc.:  */

	if (!initialized)	
		{
		Transform3D r1;
		Transform3D r2;

		FormatRotateMat('x', 5 * 3.1416 / 180.0, r1);
		FormatRotateMat('y', 5 * 3.1416 / 180.0, r2);
		ConcatMat(r1, r2, xform);

		bcopy((char *) v, (char *) xv[0], NV * sizeof(Point3D));
		buffer = 0;

		wo2 = icoW / 2.0;
		ho2 = icoH / 2.0;

		initialized = 1;
		}


	/* Switch double-buffer and rotate vertices: */

	buffer = !buffer;
	PartialNonHomTransform(NV, xform, xv[!buffer], xv[buffer]);


	/* Convert 3D coordinates to 2D window coordinates: */

	pxv = xv[buffer];
	pv2 = v2;
	for (i = NV - 1; i >= 0; --i)
		{
		pv2->x = (int) ((pxv->x + 1.0) * wo2) + icoX;
		pv2->y = (int) ((pxv->y + 1.0) * ho2) + icoY;
		++pxv;
		++pv2;
		}


	/* Accumulate edges to be drawn, eliminating duplicates for speed: */

	pxv = xv[buffer];
	pv2 = v2;
	pf = f;
	pe = edges;
	bzero(drawn, sizeof(drawn));

	if (dblbuf)
		setDrawBuf(dbpair.dbufnum);
			/* switch drawing buffers if double buffered */
	if (dofaces) {	/* for faces, need to clear before FillPoly */
		if (dblbuf)
			icoClearArea(
				dbpair.drawbuf->prevX, dbpair.drawbuf->prevY,
				icoW + 1, icoH + 1);
		icoClearArea(prevX, prevY, icoW + 1, icoH + 1);
	}

	if (dsync)
		XSync(dpy, 0);

	for (i = NF - 1; i >= 0; --i, pf += pcount)
		{

		pcount = *pf++;	/* number of edges for this face */
		pxvz = 0.0;
		for (j=0; j<pcount; j++) {
			p0 = pf[j];
			pxvz += pxv[p0].z;
		}

		/* If facet faces away from viewer, don't consider it: */
		if (pxvz<0.0)
			continue;

		if (dofaces) {
			if (numcolors)
				facecolor = i%numcolors + 2;
			else	facecolor = 1;
			XSetForeground(dpy, gc,
				dbpair.drawbuf->pixels[facecolor]);
			for (j=0; j<pcount; j++) {
				p0 = pf[j];
				ppts[j].x = pv2[p0].x;
				ppts[j].y = pv2[p0].y;
			}
			XFillPolygon(dpy, win, gc, ppts, pcount,
				Convex, CoordModeOrigin);
		}

		if (doedges) {
			for (j=0; j<pcount; j++) {
				if (j<pcount-1) k=j+1;
				else k=0;
				p0 = pf[j];
				p1 = pf[k];
				if (!drawn[p0][p1]) {
					drawn[p0][p1] = 1;
					drawn[p1][p0] = 1;
					pe->x1 = pv2[p0].x;
					pe->y1 = pv2[p0].y;
					pe->x2 = pv2[p1].x;
					pe->y2 = pv2[p1].y;
					++pe;
				}
			}
		}
		}

	/* Erase previous, draw current icosahedrons; sync for smoothness. */

	if (doedges) {
		if (dofaces) {
			XSetForeground(dpy, gc, dbpair.drawbuf->pixels[0]);
				/* use background as foreground color */
		}
		else {
			if (dblbuf)
				icoClearArea(dbpair.drawbuf->prevX,
					dbpair.drawbuf->prevY,
					icoW + 1, icoH + 1);
			icoClearArea(prevX, prevY, icoW + 1, icoH + 1);
			if (dblbuf || dofaces)
				XSetForeground(dpy, gc, dbpair.drawbuf->pixels[
					dbpair.pixelsperbuf-1]);
		}
		XDrawSegments(dpy, win, gc, edges, pe - edges);
	}

	if (dsync)
		XSync(dpy, 0);

	if (dblbuf) {
		dbpair.drawbuf->prevX = icoX;
		dbpair.drawbuf->prevY = icoY;
		setDisplayBuf(cmap, dbpair.dbufnum);
	}
	XSync(dpy, 0);
	if (dblbuf)
		dbpair.dbufnum = 1 - dbpair.dbufnum;
	if (sleepcount) sleep(sleepcount);
	}

char *xalloc(nbytes)
int nbytes;
{
char *p, *malloc();

	p = malloc((unsigned int)nbytes);
	if (p) return p;
	fprintf(stderr,"ico: no more memory\n");
	exit(1);
}

/*
** Returns 0 if attempt to allocate colors fails.
*/

int
initDBufs(cmap, planesperbuf)
Colormap cmap;
int planesperbuf;
{
int i,j,jj,j0,j1,k,m,t;
DBufInfo *b, *otherb;
XColor	c;

	dbpair.planesperbuf = planesperbuf;
	dbpair.pixelsperbuf = 1<<planesperbuf;
	dbpair.totalplanes = (dblbuf?2:1)*planesperbuf;
	dbpair.totalpixels = 1<<dbpair.totalplanes;
	dbpair.plane_masks = (unsigned long *)
		xalloc(dbpair.totalplanes * sizeof(unsigned long));
	dbpair.dbufnum = 0;
	for (i=0; i<(dblbuf?2:1); i++) {
		b = dbpair.bufs+i;
		b->plane_masks = dbpair.plane_masks + (i*planesperbuf);
		b->colors = (XColor *)
			xalloc(dbpair.totalpixels * sizeof(XColor));
		b->pixels = (unsigned long *)
			xalloc(dbpair.pixelsperbuf * sizeof(unsigned long));
	}

	t = XAllocColorCells(dpy,cmap,0,
		dbpair.plane_masks,dbpair.totalplanes, dbpair.pixels,1);
			/* allocate color planes */
	if (t==0)
		return 0;

	bgcolor.red = bgcolor.green = bgcolor.blue = 0 << 8;
	bgcolor.blue = 1 << 8;
	fgcolor.red = fgcolor.green = fgcolor.blue = 255 << 8;
	bgcolor.pixel = dbpair.pixels[0];
	fgcolor.pixel = dbpair.pixels[1];

	for (i=0; i<(dblbuf?2:1); i++) {
		b = dbpair.bufs+i;
		if (dblbuf)
			otherb = dbpair.bufs+(1-i);
		for (j0=0; j0<(dblbuf?dbpair.pixelsperbuf:1); j0++) {
		    for (j1=0; j1<dbpair.pixelsperbuf; j1++) {
			j = (j0<<dbpair.planesperbuf)|j1;
			if (i==0) jj=j;
			else jj= (j1<<dbpair.planesperbuf)|j0;
			b->colors[jj].pixel = dbpair.pixels[0];
			for (k=0, m=j; m; k++, m=m>>1) {
				if (m&1)
				   b->colors[jj].pixel |= dbpair.plane_masks[k];
			}
			b->colors[jj].flags = DoRed | DoGreen | DoBlue;
		    }
		}
		b->prevX = b->prevY = 0;
		b->enplanemask = 0;
		for (j=0; j<planesperbuf; j++) {
			b->enplanemask |= b->plane_masks[j];
		}
		for (j=0; j<dbpair.pixelsperbuf; j++) {
			b->pixels[j] = dbpair.pixels[0];
			for (k=0, m=j; m; k++, m=m>>1) {
				if (m&1)
				   b->pixels[j] |= b->plane_masks[k];
			}
		}
	}
	setBufColor(0,&bgcolor);
	setBufColor(1,&fgcolor);

	setDrawBuf(0);

	XSetBackground(dpy, gc, dbpair.bufs[0].pixels[0]);
	XSetPlaneMask(dpy, gc, AllPlanes);
	icoClearArea(0, 0, winWidth, winHeight); /* clear entire window */
	sleep(isleepcount);	/*** doesn't work without this!!! */
	XSync(dpy,0);

	setDisplayBuf(cmap, dblbuf?1:0);

	return(1);
}


/*
** First try to allocate dynamic colors from default colormap.
** If this fails, must create private colormap.
*/

Colormap
init_colors (bits)
int	bits;

{
		Colormap	cmap = DefaultColormap(dpy, DefaultScreen(dpy));

		/* first check default colormap */
		if (!initDBufs(cmap, bits)) {

			/* next, try private map */
			cmap = create_cmap();
			if (!initDBufs(cmap, bits))
				icoFatal("can't allocate color planes");

		}

		return cmap;
}



Colormap
create_cmap()
{
XVisualInfo	vinfo;
Colormap	cmap;	

       /* see what kind of visual we're dealing with */
        if (!(XMatchVisualInfo(dpy, DefaultScreen(dpy), 8, PseudoColor, &vinfo)
                || XMatchVisualInfo(dpy, DefaultScreen(dpy), 8, GrayScale, &vinfo)
                || XMatchVisualInfo(dpy, DefaultScreen(dpy), 8, DirectColor, &vinfo)))  {
		fprintf(stderr,"Server can't support 8-bit indexed dynamic colormaps\n");
		exit(0);
		}
	visual = vinfo.visual;
	cmap = XCreateColormap(dpy, RootWindow(dpy, DefaultScreen(dpy)), visual,
		AllocNone);

	if (!cmap) {
		icoFatal("can't create colormap");
	}

	return cmap;
}

init_mono()
{
XColor	c;

	visual = DefaultVisual(dpy, DefaultScreen(dpy));
	cmap = DefaultColormap(dpy, DefaultScreen(dpy));
	XAllocNamedColor(dpy, cmap, "White", &fgcolor, &c);
	XAllocNamedColor(dpy, cmap, "Black", &bgcolor, &c);
}

setBufColname(n,colname)
int n;
char *colname;
{
int t;
XColor dcolor, color;

	t = XLookupColor(dpy,cmap,colname,&dcolor,&color);
	if (t == 0) {	/* no such color */
		icoFatal("no such color %s",colname);
	}
	setBufColor(n,&color);
}

setBufColor(n,color)
int n;		/* color index */
XColor *color;	/* color to set */
{
int i,j,cx;
DBufInfo *b;
unsigned long pix;

	for (i=0; i<(dblbuf?2:1); i++) {
		b = dbpair.bufs+i;
		for (j=0; j<(dblbuf?dbpair.pixelsperbuf:1); j++) {
			cx = n + j*dbpair.pixelsperbuf;
			pix = b->colors[cx].pixel;
			b->colors[cx] = *color;
			b->colors[cx].pixel = pix;
			b->colors[cx].flags = DoRed | DoGreen | DoBlue;
		}
	}
}

setDrawBuf(n)
int n;
{
XGCValues xgcv;
unsigned long mask;

	dbpair.drawbuf = dbpair.bufs+n;
	xgcv.plane_mask = dbpair.drawbuf->enplanemask;
	xgcv.foreground = dbpair.drawbuf->pixels[dbpair.pixelsperbuf-1];
	xgcv.background = dbpair.drawbuf->pixels[0];
	mask = GCForeground | GCBackground;
	if (dblbuf) mask |= GCPlaneMask;
	XChangeGC(dpy, gc, mask, &xgcv);
}

setDisplayBuf(cmap, n)
Colormap cmap;
int n;
{
int	i;
	dbpair.dpybuf= dbpair.bufs+n;
/*
for (i = 0; i < dbpair.totalpixels; i++)
if (dbpair.dpybuf->colors[i].pixel == 0)	{
fprintf(stderr,"got color at 0 - %d %d %d\n", 
dbpair.dpybuf->colors[i].red,
dbpair.dpybuf->colors[i].green,
dbpair.dpybuf->colors[i].blue
);
}
*/
	XStoreColors(dpy,cmap,dbpair.dpybuf->colors,dbpair.totalpixels);
}

icoFatal(fmt,a0)
char *fmt;
{
	fprintf(stderr,"ico: ");
	fprintf(stderr,fmt,a0);
	fprintf(stderr,"\n");
	exit(1);
}

/******************************************************************************
 * Description
 *	Concatenate two 4-by-4 transformation matrices.
 *
 * Input
 *	l		multiplicand (left operand)
 *	r		multiplier (right operand)
 *
 * Output
 *	*m		Result matrix
 *****************************************************************************/

ConcatMat(l, r, m)
register Transform3D l;
register Transform3D r;
register Transform3D m;
	{
	register int i;
	register int j;
	register int k;

	for (i = 0; i < 4; ++i)
		for (j = 0; j < 4; ++j)
			m[i][j] = l[i][0] * r[0][j]
			    + l[i][1] * r[1][j]
			    + l[i][2] * r[2][j]
			    + l[i][3] * r[3][j];
	}



/******************************************************************************
 * Description
 *	Format a matrix that will perform a rotation transformation
 *	about the specified axis.  The rotation angle is measured
 *	counterclockwise about the specified axis when looking
 *	at the origin from the positive axis.
 *
 * Input
 *	axis		Axis ('x', 'y', 'z') about which to perform rotation
 *	angle		Angle (in radians) of rotation
 *	A		Pointer to rotation matrix
 *
 * Output
 *	*m		Formatted rotation matrix
 *****************************************************************************/

FormatRotateMat(axis, angle, m)
char axis;
double angle;
register Transform3D m;
	{
	double s, c;
	double sin(), cos();

	IdentMat(m);

	s = sin(angle);
	c = cos(angle);

	switch(axis)
		{
		case 'x':
			m[1][1] = m[2][2] = c;
			m[1][2] = s;
			m[2][1] = -s;
			break;
		case 'y':
			m[0][0] = m[2][2] = c;
			m[2][0] = s;
			m[0][2] = -s;
			break;
		case 'z':
			m[0][0] = m[1][1] = c;
			m[0][1] = s;
			m[1][0] = -s;
			break;
		}
	}



/******************************************************************************
 * Description
 *	Format a 4x4 identity matrix.
 *
 * Output
 *	*m		Formatted identity matrix
 *****************************************************************************/

IdentMat(m)
register Transform3D m;
	{
	register int i;
	register int j;

	for (i = 3; i >= 0; --i)
		{
		for (j = 3; j >= 0; --j)
			m[i][j] = 0.0;
		m[i][i] = 1.0;
		}
	}



/******************************************************************************
 * Description
 *	Perform a partial transform on non-homogeneous points.
 *	Given an array of non-homogeneous (3-coordinate) input points,
 *	this routine multiplies them by the 3-by-3 upper left submatrix
 *	of a standard 4-by-4 transform matrix.  The resulting non-homogeneous
 *	points are returned.
 *
 * Input
 *	n		number of points to transform
 *	m		4-by-4 transform matrix
 *	in		array of non-homogeneous input points
 *
 * Output
 *	*out		array of transformed non-homogeneous output points
 *****************************************************************************/

PartialNonHomTransform(n, m, in, out)
int n;
register Transform3D m;
register Point3D *in;
register Point3D *out;
	{
	for (; n > 0; --n, ++in, ++out)
		{
		out->x = in->x * m[0][0] + in->y * m[1][0] + in->z * m[2][0];
		out->y = in->x * m[0][1] + in->y * m[1][1] + in->z * m[2][1];
		out->z = in->x * m[0][2] + in->y * m[1][2] + in->z * m[2][2];
		}
	}
