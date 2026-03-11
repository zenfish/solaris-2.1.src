/*
 * @(#)site.c	1.4 91/07/03
 * Sample drop site program.
 */

#include <stdio.h>
#include <strings.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/bitmaps/light_gray>

extern void *malloc();
extern void *realloc();

typedef struct _site {
    int x, y, w, h;
    Window window;
    Bool def;
    Bool active;
} site_t;

#define SITE_ALLOC_INCR 3
#define BORDER 20

int SiteCount = 0;
int SitesAllocated = 0;
site_t *Sites = (site_t *)0;

int ProcessID;
char *ProgramName;
int WindowX, WindowY;
int WindowWidth;
int WindowHeight;
Atom ATOM_DRAGDROP_INTEREST;
Atom ATOM_DRAGDROP_PREVIEW;
Atom ATOM_DRAGDROP_TRIGGER;
Pixmap GrayPixmap;
GC WhiteGC;
#define BlackGC (DefaultGC(dpy, DefaultScreen(dpy)))

void
Usage()
{
    fprintf(stderr, "usage: %s -[swS] x y w h [...]\n", ProgramName);
    exit(1);
}


int
Convert(s)
    char *s;
{
    int r;
    char junk;

    if (1 != sscanf(s, "%d%c", &r, &junk)) {
	Usage();
	/*NOTREACHED*/
    }
    return r;
}


/*
 * Normalize a site so that its (x,y) position is appropriate for the window
 * it's in.  That is, if either x or y is negative, it is interpreted to be 
 * the position of the right or bottom edge of the site relative to the 
 * corresponding edge of the window.
 */
void
NormalizeSite(s)
    site_t *s;
{
    if (s->x < 0)
	s->x = WindowWidth + s->x - s->w;
    if (s->y < 0)
	s->y = WindowHeight + s->y - s->h;
}


void
NewSite(dpy, win, x, y, w, h, def, createwindow)
    Display *dpy;
    Window win;
    int x, y, w, h;
    Bool def;
    Bool createwindow;
{
    site_t *s;
    site_t temp;

    if (SiteCount == SitesAllocated) {
	SitesAllocated += SITE_ALLOC_INCR;
	if (Sites == (site_t *)0)
	    Sites = malloc(SITE_ALLOC_INCR*sizeof(site_t));
	else
	    Sites = realloc(Sites, SitesAllocated*sizeof(site_t));
	if (Sites == (site_t *) 0) {
	    fprintf(stderr, "%s: out of memory\n", ProgramName);
	    exit(1);
	    /*NOTREACHED*/
	}
    }
    s = &Sites[SiteCount];
    s->x = x;
    s->y = y;
    s->w = w;
    s->h = h;
    s->def = def;
    if (createwindow) {
	temp = *s;
	NormalizeSite(&temp);
	s->window = XCreateSimpleWindow(dpy, win,
					temp.x, temp.y, temp.w, temp.h, BORDER,
					WhitePixel(dpy, DefaultScreen(dpy)),
					BlackPixel(dpy, DefaultScreen(dpy)));
	XSetWindowBorderPixmap(dpy, win, GrayPixmap);
	XMapWindow(dpy, s->window);
    } else {
	s->window = None;
    }
    s->active = False;
    ++SiteCount;
}


void
PrintSites()
{
    site_t *s;
    int i;

    for (i = 0, s = Sites; s < Sites+SiteCount; ++s, ++i) {
	printf("site %2d:  %3d %3d %3d %3d\n",
	       i, s->x, s->y, s->w, s->h);
    }
}


void
DrawSites(dpy, win)
    Display *dpy;
    Window win;
{
    site_t *lastsite = Sites + SiteCount;
    site_t *s;
    site_t temp;

    XClearWindow(dpy, win);
    for (s=Sites; s < lastsite; ++s) {
	if (s->window != None)
	    continue;
	temp = *s;
	NormalizeSite(&temp);
	XDrawRectangle(dpy, win, BlackGC,
		       temp.x, temp.y, temp.w, temp.h);
	if (temp.active) {
	    XDrawLine(dpy, win, BlackGC,
		      temp.x, temp.y, temp.x+temp.w, temp.y+temp.h);
	    XDrawLine(dpy, win, BlackGC,
		      temp.x, temp.y+temp.h, temp.x+temp.w, temp.y);
	}
    }
}


void
MoveSites(dpy, win)
    Display *dpy;
    Window win;
{
    site_t *lastsite = Sites+SiteCount;
    site_t *s;
    site_t temp;

    for (s=Sites; s<lastsite; ++s) {
	if (s->window == None)
	    continue;
	temp = *s;
	NormalizeSite(&temp);
	XMoveWindow(dpy, s->window, temp.x, temp.y);
    }
}


site_t *
FindSite(x, y)
    int x, y;
{
    int i;
    site_t *s;
    site_t temp;

    for (i=0, s=Sites; i<SiteCount; ++i, ++s) {
	temp = *s;
	NormalizeSite(&temp);
	if (temp.x <= x && temp.y <= y &&
	    x <= temp.x + temp.w && y <= temp.y + temp.h)
	    return s;
    }
    return NULL;
}


void
WriteInterestProperty(dpy, win)
    Display *dpy;
    Window win;
{
    int i;
    site_t *s;
    site_t temp;
    unsigned long array[200];
    int cur = 0;

    array[cur++] = 0;			/* version_number */
    array[cur++] = SiteCount;		/* site_count */

    for (i=0, s=Sites; i<SiteCount; ++i, ++s) {
	if (s->window == None) {
	    /* rectangle site */
	    array[cur++] = win;		/* event_window_id */
	    array[cur++] = i;		/* site_id */
	    array[cur++] =		/* flags */
		0x03 | (s->def ? (1<<2) : 0);
	    array[cur++] = 0;		/* indicates area rectlist follows */
	    array[cur++] = 1;		/* one rect */

	    /* append the normalized rect */
	    temp = *s;
	    NormalizeSite(&temp);
	    array[cur++] = temp.x;
	    array[cur++] = temp.y;
	    array[cur++] = temp.w;
	    array[cur++] = temp.h;
	} else {
	    /* window site */
	    array[cur++] = s->window;	/* event_window_id */
	    array[cur++] = i;		/* site_id */
	    array[cur++] = 0xdeadbeef;	/* flags */
	    array[cur++] = 1;		/* indicates area windowlist follows */
	    array[cur++] = 1;		/* one window */
	    array[cur++] = s->window;	/* area window */
	}
    }

    XChangeProperty(dpy, win, ATOM_DRAGDROP_INTEREST, ATOM_DRAGDROP_INTEREST,
		    32, PropModeReplace, (char *)array, cur);
}


void
PreviewSite(dpy, win, cm)
    Display *dpy;
    Window win;
    XClientMessageEvent *cm;
{
    site_t *site = &Sites[cm->data.l[3]];
    site_t temp;
    static int px, py;	    /* -1 if no line has been drawn */

    switch (cm->data.l[0]) {
    case EnterNotify:
	if (site->window == None) {
	    temp = *site;
	    NormalizeSite(&temp);
	    XFillRectangle(dpy, win, BlackGC,
			   temp.x+1, temp.y+1, temp.w-1, temp.h-1);
	    px = (cm->data.l[2] >> 16) - WindowX - temp.x;
	    py = (cm->data.l[2] & 0xFFFF) - WindowY - temp.y;
	    if (px < 0 || px > temp.w || py < 0 || py > temp.h) {
		px = py = -1;
	    } else {
		XDrawLine(dpy, win, WhiteGC, temp.x+1, temp.y+py,
			  temp.x+temp.w-1, temp.y+py);
		XDrawLine(dpy, win, WhiteGC, temp.x+px, temp.y+1,
			  temp.x+px, temp.y+temp.h-1);
	    }
	}
	break;
    case LeaveNotify:
	if (site->window == None) {
	    temp = *site;
	    NormalizeSite(&temp);
	    XFillRectangle(dpy, win, WhiteGC,
			   temp.x+1, temp.y+1, temp.w-1, temp.h-1);
	    XDrawRectangle(dpy, win, BlackGC,
			   temp.x, temp.y, temp.w, temp.h);
	    px = py = -1;
	}
	break;
    case MotionNotify:
	if (site->window == None) {
	    if (px > 0) {
		XDrawLine(dpy, win, BlackGC, temp.x+1, temp.y+py,
			  temp.x+temp.w-1, temp.y+py);
		XDrawLine(dpy, win, BlackGC, temp.x+px, temp.y+1,
			  temp.x+px, temp.y+temp.h-1);
	    }
	    px = (cm->data.l[2] >> 16) - WindowX - temp.x;
	    py = (cm->data.l[2] & 0xFFFF) - WindowY - temp.y;
	    if (px < 0 || px > temp.w || py < 0 || py > temp.h) {
		px = py = -1;
	    } else {
		XDrawLine(dpy, win, WhiteGC, temp.x+1, temp.y+py,
			  temp.x+temp.w-1, temp.y+py);
		XDrawLine(dpy, win, WhiteGC, temp.x+px, temp.y+1,
			  temp.x+px, temp.y+temp.h-1);
	    }
	}
	break;
    default:
	break;
    }
}


main(argc, argv)
    int argc;
    char **argv;
{
    Display *dpy;
    int argp;
    int x, y, w, h;
    Bool def;
    int wx = 0;
    int wy = 0;
    int ww = 300;
    int wh = 300;
    int g = 0;
    int gravity = NorthWestGravity;
    int positioned = 0;
    int sized = 0;
    Window win, wjunk;
    XSizeHints sizehints;
    XEvent e;
    char namebuf[100];
    site_t *s;
    XGCValues gcv;

    ProgramName = argv[0];
    ProcessID = getpid();
    dpy = XOpenDisplay(NULL);
    if (dpy == NULL) {
	fprintf(stderr, "%s: can't open display %s\n",
		ProgramName, XDisplayString(NULL));
	exit(1);
    }

    win = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), wx, wy, ww, wh, 0,
			      BlackPixel(dpy, DefaultScreen(dpy)),
			      WhitePixel(dpy, DefaultScreen(dpy)));

    GrayPixmap = XCreatePixmapFromBitmapData(dpy, DefaultRootWindow(dpy),
	light_gray_bits, light_gray_width, light_gray_height,
	BlackPixel(dpy, DefaultScreen(dpy)),
	WhitePixel(dpy, DefaultScreen(dpy)),
	DefaultDepth(dpy, DefaultScreen(dpy)));

    gcv.foreground = WhitePixel(dpy, DefaultScreen(dpy));
    WhiteGC = XCreateGC(dpy, DefaultRootWindow(dpy), GCForeground, &gcv);

    for (argp = 1; argp < argc; ++argp) {
	if (0 == strcmp("-s", argv[argp])
		|| 0 == strcmp("-w", argv[argp])
		|| 0 == strcmp("-S", argv[argp])) {
	    if (argp+4 >= argc) {
		Usage();
		/*NOTREACHED*/
	    }
	    def = (0 == strcmp("-S", argv[argp]));
	    x = Convert(argv[argp+1]);
	    y = Convert(argv[argp+2]);
	    w = Convert(argv[argp+3]);
	    h = Convert(argv[argp+4]);
	    NewSite(dpy, win, x, y, w, h, def, (argv[argp][1] == 'w'));
	    argp += 4;
	} else if (0 == strcmp("-g", argv[argp])) {
	    if (++argp >= argc) {
		Usage();
		/*NOTREACHED*/
	    }
	    g = XParseGeometry(argv[argp], &wx, &wy, &ww, &wh);

	    if (g & (XValue|YValue))
		positioned = USPosition;
	    if (g & (WidthValue|HeightValue))
		sized = USSize;

	    switch (g & (XNegative|YNegative)) {
	    case 0:
		gravity = NorthWestGravity;
		break;
	    case XNegative:
		gravity = NorthEastGravity;
		wx = DisplayWidth(dpy, DefaultScreen(dpy)) - wx - ww;
		break;
	    case YNegative:
		gravity = SouthWestGravity;
		wy = DisplayHeight(dpy, DefaultScreen(dpy)) - wy - wh;
		break;
	    default:
		gravity = SouthEastGravity;
		wx = DisplayWidth(dpy, DefaultScreen(dpy)) - wx - ww;
		wy = DisplayHeight(dpy, DefaultScreen(dpy)) - wy - wh;
		break;
	    }
	    XMoveResizeWindow(dpy, win, wx, wy, ww, wh);
	} else {
	    Usage();
	    /*NOTREACHED*/
	}
    }

    if (SiteCount == 0) {
	fprintf(stderr, "%s: must specify at least one drop site\n",
		argv[0]);
	exit(1);
    }

    /* PrintSites(); */

    ATOM_DRAGDROP_INTEREST = XInternAtom(dpy, "_SUN_DRAGDROP_INTEREST", False);
    ATOM_DRAGDROP_PREVIEW = XInternAtom(dpy, "_SUN_DRAGDROP_PREVIEW", False);
    ATOM_DRAGDROP_TRIGGER = XInternAtom(dpy, "_SUN_DRAGDROP_TRIGGER", False);

    sizehints.flags = positioned | sized | PWinGravity;
    sizehints.win_gravity = gravity;
    XSetWMNormalHints(dpy, win, &sizehints);
    sprintf(namebuf, "site: pid %d, xid 0x%08x", ProcessID, win);
    XStoreName(dpy, win, namebuf);
    XSelectInput(dpy, win,
		 ExposureMask|StructureNotifyMask|ButtonPressMask);

    WindowX = wx;
    WindowY = wy;
    WindowWidth = ww;
    WindowHeight = wh;

    MoveSites(dpy, win);
    WriteInterestProperty(dpy, win);
    XMapWindow(dpy, win);

    while (1) {
	XNextEvent(dpy, &e);
	switch (e.type) {
	case Expose:
	    DrawSites(dpy, win);
	    break;
	case ConfigureNotify:
	    if (e.xconfigure.width != WindowWidth ||
		e.xconfigure.height != WindowHeight) {
		    WindowWidth = e.xconfigure.width;
		    WindowHeight = e.xconfigure.height;
		    printf("new size = %d x %d\n", WindowWidth, WindowHeight);
		    MoveSites(dpy, win);
		    WriteInterestProperty(dpy, win);
	    }
	    XTranslateCoordinates(dpy, win, DefaultRootWindow(dpy),
				  0, 0, &WindowX, &WindowY, &wjunk);
	    break;
	case ButtonPress:
	    s = FindSite(e.xbutton.x, e.xbutton.y);
	    if (s) {
		if (e.xbutton.button == 1)
		    s->active = True;
		else if (e.xbutton.button == 2)
		    s->active = False;
		DrawSites(dpy, win);
	    } else {
		printf("no hit at (%d, %d)\n", e.xbutton.x, e.xbutton.y);
	    }
	    break;
	case ClientMessage:
	    if (e.xclient.message_type == ATOM_DRAGDROP_PREVIEW)
		PreviewSite(dpy, win, &e);
	    else if (e.xclient.message_type == ATOM_DRAGDROP_TRIGGER) {
		printf("site: got drop on 0x%08x (site %d) at (%d,%d)\n",
		       e.xclient.window,
		       e.xclient.data.l[3],
		       e.xclient.data.l[2] >> 16,
		       e.xclient.data.l[2] & 0xFFFF);
	    }
	    break;
	}
    }
}
