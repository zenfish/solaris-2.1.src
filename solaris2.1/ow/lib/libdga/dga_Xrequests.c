#ident  "@(#)dga_Xrequests.c 1.16 92/04/23 LIBDGA SMI" 
 
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */ 
 
/* 
 * dga_Xrequests.c - the client side code for DGA X11 requests
 */

/*
 *-----------------------------------------------------------------------
 * 
 * This code uses the standard extension mechanism for sending
 * SUN_DGA private extension requests.
 *
 *-----------------------------------------------------------------------
 */

#define	NEED_REPLIES
#define NEED_EVENTS

#include <X11/Xlibint.h>
#include <string.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/un.h>
#include <netdb.h>

#ifdef SYSV
#include <sys/utsname.h>
#endif

#include "dga.h"
#include "dga_Xrequests.h"

#define X_DGA 0 /* a hack, so GetReq and GetResReq work below */

#ifndef	MIN
#define	MIN(i,j)	((i)<(j)?(i):(j))
#endif

static struct dga_extinfo **dga_extinfo_table = 0; /* No table to start with */
static int dga_extinfo_table_size = 0;

static int terminate_dga_ext();
static int islocalhost();
static int dga_winlist_add();
static int dga_winlist_free();
       int _dga_is_X_window();
  
#ifdef SYSV
 
int	_dga_client_version = -1;

void
dga_init_version(ver)
int ver;
{
	if (ver > -1)
		_dga_client_version = ver;
}

#endif

static struct dga_extinfo *
init_dga_ext(dpy)
register Display *dpy;
{
	int			protmajor, protminor;
	XExtCodes		*xecp;
	struct dga_extinfo	*infop;

#ifdef SYSV
	if (_dga_client_version < 0)
		return 0;
#endif
	if (dga_extinfo_table_size < (dpy->fd + 1)) {

		/* We've got to allocate or grow the table */
		struct rlimit		rl;
		int			size;
		struct dga_extinfo	**tblptr;

		size = (getrlimit(RLIMIT_NOFILE, &rl) < 0) ?
		    dga_extinfo_table_size : rl.rlim_cur;
		if (size < (dpy->fd + 1))
			return 0;
		tblptr = (struct dga_extinfo **) ((dga_extinfo_table_size) ?
		    realloc(dga_extinfo_table, sizeof(struct dga_extinfo *) *
			size) :
		    malloc(sizeof(struct dga_extinfo *) * size));
		if (tblptr == NULL)
			return 0;
		dga_extinfo_table = tblptr;
		memset((char *) &dga_extinfo_table[dga_extinfo_table_size],
		    (int)'\0',
		    sizeof(struct dga_extinfo *) *
			(size - dga_extinfo_table_size));
		dga_extinfo_table_size = size;
		}

	if (dga_extinfo_table[dpy->fd] != NULL)
		return dga_extinfo_table[dpy->fd];

	if (!islocalhost(dpy))
		return 0;

	if ((xecp = XInitExtension(dpy, "SUN_DGA")) != NULL) {
		if (XDgaQueryVersion(dpy, &protmajor, &protminor) == 0) {
			protmajor = 3;
/*			protminor = 0; let minor number pass through */
			}
		}
	else if ((xecp = XInitExtension(dpy, "SunWindowGrabber")) != NULL) {
		if (strcmp(ServerVendor(dpy),
		    "X11/NeWS - Sun Microsystems Inc.") == 0) {
			if (VendorRelease(dpy) >= 3000) {
				protmajor = 2;
				protminor = 0;
				}
			else if (VendorRelease(dpy) >= 2000) {
				protmajor = 1;
				protminor = 0;
				}
			}
		else
			return 0;
		}
	else
		return 0;

	if ((infop = (struct dga_extinfo *)
	    malloc(sizeof(struct dga_extinfo))) == NULL)
		return 0;

	infop->protocol_major_version = protmajor;
	infop->protocol_minor_version = protminor;
	infop->extension = xecp->extension;
	infop->major_opcode = xecp->major_opcode;
	dga_extinfo_table[dpy->fd] = infop;
	XESetCloseDisplay(dpy, infop->extension, terminate_dga_ext);
	return infop;
}

static int
islocalhost(dpy)
register Display *dpy;
{
#ifdef SYSV 
    struct utsname hostname;
#else
    char    hostname[128];
#endif

	char	*colon;
	int	hostlen, phostlen, namelen;
	struct hostent *phost;
	union genericaddr {
		struct sockaddr	generic;
		struct sockaddr_in	internet;
		struct sockaddr_un	nuxi;
  		} addr;
	struct hostent *h;
  
	if (dpy->display_name[0] == ':')
		return 1;
#ifdef SYSV
	colon = strchr(dpy->display_name, ':');
#else
	colon = index(dpy->display_name, ':');
#endif
	phostlen = strlen(dpy->display_name) - (colon ? strlen(colon) : 0);
	if((strncmp("unix", dpy->display_name, MIN(phostlen, 4)) == 0) ||
	    (strncmp("localhost", dpy->display_name, MIN(phostlen, 9)) == 0))
		return 1;

	/* We're not a unix domain connection so what are we? */

	namelen = sizeof addr;
	memset((char *) &addr, (int)'\0', sizeof addr);
	if(getpeername(dpy->fd, (struct sockaddr *) &addr,
	    &namelen) < 0)
		return 0;

	if ((addr.generic.sa_family !=  AF_INET) ||
	    ((h  =  gethostbyaddr(&addr.internet.sin_addr,
	    sizeof addr.internet.sin_addr,
	    addr.internet.sin_family)) == 0))
		return 0;

	/* Find real host name on TCPIP */
	phost = gethostbyname(h->h_name);
	phostlen = strlen(phost->h_name);
#ifdef SYSV
    uname(&hostname);
    hostlen = strlen(hostname.nodename);

    if (strncmp(hostname.nodename, phost->h_name, MIN(phostlen, hostlen)))
        return 0;
#else
	gethostname(hostname, 128);
	hostlen = strlen(hostname);
      
	if (strncmp(hostname, phost->h_name, MIN(phostlen, hostlen)))
		return 0;
#endif

	return 1;
}

static struct dga_extinfo *
lookup_dga_ext(dpy)
register Display *dpy;
{
	if (dga_extinfo_table_size < (dpy->fd + 1))
		return 0;
	return dga_extinfo_table[dpy->fd];
}

static int
terminate_dga_ext(dpy, codes)
Display		*dpy;
XExtCodes	*codes;
{ 
	free(dga_extinfo_table[dpy->fd]);
	dga_extinfo_table[dpy->fd] = NULL;
	dga_winlist_free(dpy, NULL);
}


Dga_token 
XDgaGrabWindow(dpy, win)
register Display	*dpy;
register Window		win;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = init_dga_ext(dpy)) == NULL)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = (extinfop->protocol_major_version >= 2) ?
	    X_DgaGrabWindow : X_DgaGrabWindow_Old ;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	if (rep.data00) {
		if (dga_winlist_add(rep.data00, dpy, win) == 0) {
			XDgaUnGrabWindow(dpy, win);
			return 0;
			}
		}
	return rep.data00;
}

int
XDgaUnGrabWindow(dpy, win)
register Display *dpy;
register Window win;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo      *extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = (extinfop->protocol_major_version >= 2) ?
	    X_DgaUnGrabWindow : X_DgaUnGrabWindow_Old;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	if (rep.data00) {
		if (dga_winlist_free(dpy, win) == 0)
			return 0;
		}
	return rep.data00;		/* Status */
}


Dga_token 
XDgaGrabColormap(dpy, cmap)
register Display	*dpy;
register Colormap	cmap;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = init_dga_ext(dpy)) == NULL)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, cmap, req);
	req->reqType = extinfop->major_opcode;
	req->pad = (extinfop->protocol_major_version >= 3) ?
	    X_DgaGrabColormap : X_DgaGrabColormap_Old;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}

int
XDgaUnGrabColormap(dpy, cmap)
register Display	*dpy;
register Colormap	cmap;
{
	register xResourceReq *req;
	xGenericReply rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, cmap, req);
	req->reqType = extinfop->major_opcode;
	req->pad = (extinfop->protocol_major_version >= 3) ?
	    X_DgaUnGrabColormap : X_DgaUnGrabColormap_Old;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;		/* Status */
}

int 
XDgaGrabWids(dpy, win, nwids)
register Display	*dpy;
register Window 	win;
int			nwids;
{
	register xDGAReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetReq(DGA, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabWids;
	req->id = win;
	req->number_objects = nwids;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}

int 
XDgaGrabFCS(dpy, win, nfcs)
register Display	*dpy;
register Window		win;
int			nfcs;
{
	register xDGAReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetReq(DGA, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabFCS;
	req->id = win;
	req->number_objects = nfcs;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return(rep.data00);
}

int 
XDgaGrabZbuf(dpy, win, nzbuftype)
register Display	*dpy;
register Window		win;
int			nzbuftype;
{
	register xDGAReq *req;
	xGenericReply rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetReq(DGA, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabZbuf;
	req->id = win;
	req->number_objects = nzbuftype;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return(rep.data00);
}

int 
XDgaGrabStereo(dpy, win, st_mode)
register Display	*dpy;
register Window		win;
int			st_mode;
{
	register xDGAReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetReq(DGA, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabStereo;
	req->id = win;
	req->number_objects = st_mode;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}

int 
XDgaGrabBuffers(dpy, win, nbuffers)
register Display	*dpy;
register Window		win;
int			nbuffers;
{
	register xDGAReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetReq(DGA, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabBuffers;
	req->id = win;
	req->number_objects = nbuffers;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}


int
XDgaUnGrabBuffers(dpy, win)
register Display	*dpy;
register Window		win;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 2)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaUnGrabBuffers;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}


int 
XDgaGrabRetainedWindow(dpy, win)
register Display	*dpy;
register Window		win;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 3)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabRetained;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}


int
XDgaUnGrabRetainedWindow(dpy, win)
register Display	*dpy;
register Window		win;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 3)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaUnGrabRetained;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00; /* Status */
}


int
XDgaGetRetainedPath(dpy, win, path)
register Display	*dpy;
register Window		win;
char			*path;
{
	register xResourceReq	*req;
	xDGARtndPathReply	rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 3)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, win, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGetRetainedPath;
	if (!_XReply(dpy, (xReply *) &rep,
		   (SIZEOF(xDGARtndPathReply) - SIZEOF(xReply)) >> 2, xFalse)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	strcpy(path, rep.path);
	return 1;
}


int
XDgaQueryVersion(dpy, major_versionp, minor_versionp)
Display	*dpy;
int	*major_versionp,
	*minor_versionp;
{
	xDgaQueryVersionReply rep;
	register xDgaQueryVersionReq *req;
	int opcode, tmp;

	if (XQueryExtension(dpy, "SUN_DGA", &opcode, &tmp, &tmp) == 0)
		return 0;

	LockDisplay(dpy);
	GetReq(DgaQueryVersion, req);
	req->reqType = opcode;
	req->dgaReqType = X_DgaQueryVersion;
	if (!_XReply(dpy, (xReply *) & rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	*major_versionp = rep.majorVersion;
	*minor_versionp = rep.minorVersion;
	UnlockDisplay(dpy);
	SyncHandle();
	return 1;
}


int 
XDgaGrabPixmap(dpy, d)
register Display	*dpy;
register Pixmap		d;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 3)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, d, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaGrabPixmap;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00;
}


int
XDgaUnGrabPixmap(dpy, d)
register Display	*dpy;
register Pixmap		d;
{
	register xResourceReq	*req;
	xGenericReply		rep;
	struct dga_extinfo	*extinfop;

	if ((extinfop = lookup_dga_ext(dpy)) == NULL)
		return 0;
	if (extinfop->protocol_major_version < 3)
		return 0;
	LockDisplay(dpy);
	GetResReq(DGA, d, req);
	req->reqType = extinfop->major_opcode;
	req->pad = X_DgaUnGrabPixmap;
	if (!_XReply(dpy, (xReply *) &rep, 0, xTrue)) {
		UnlockDisplay(dpy);
		SyncHandle();
		return 0;
		}
	UnlockDisplay(dpy);
	SyncHandle();
	return rep.data00; /* Status */
}



static struct dga_xwinrec *dga_xwinlist = NULL;

static int
dga_winlist_add(token, dpy, win)
Dga_token		token;
register Display	*dpy;
register Window		win;
{
	struct dga_xwinrec	*recp;
	Display			*listdpy;
	Window			listwin;

	while (recp =
	    (struct dga_xwinrec *) _dga_is_X_window(token,&listdpy,&listwin)) {
		if ((win == listwin) && (dpy == listdpy)) {
			recp->refcnt += 1;
			return 1; /* already in list */
			}
		dga_winlist_free(dpy, win); /* remove bogus entry from list */
		}
	recp = (struct dga_xwinrec *) malloc(sizeof(struct dga_xwinrec));
	if (recp == NULL)
		return 0;
	recp->next = dga_xwinlist;
	dga_xwinlist = recp;
	recp->token = token;
	recp->dpy = dpy;
	recp->win = win;
	recp->refcnt = 1;
	return 1;
}


/*
 * Free dga_xwinrec structure for a particular window and display.
 * If win is NULL free all entries on list for this display.
 */
static int
dga_winlist_free(dpy, win)
register Display	*dpy;
register Window		win;
{
	struct dga_xwinrec	*recp, **prevp;
	int			match = 0;

	prevp = &dga_xwinlist;
	recp = dga_xwinlist;
	while (recp) {
		if (recp->dpy == dpy) {
			if (win == NULL) {
				*prevp = recp->next;
				free(recp);
				match = 1;
				}
			else if (recp->win == win) {
				if (--recp->refcnt == 0) {
					*prevp = recp->next;
					free(recp);
					}
				return 1;
				}
			else {
				prevp = &recp->next;
				}
			}
		else {
			prevp = &recp->next;
			}
		recp = *prevp;
		}
	return (match);
}


int
_dga_is_X_window(token, dpyp, winp)
Dga_token		token;
register Display	**dpyp;
register Window		*winp;
{
	struct dga_xwinrec	*recp = dga_xwinlist;

	while (recp) {
		if (recp->token == token) {
			*dpyp = recp->dpy;
			*winp = recp->win;
			return ((int) recp);
			}
		recp = recp->next;
		}
	return 0;
}
