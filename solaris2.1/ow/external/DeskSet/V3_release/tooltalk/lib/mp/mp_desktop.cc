/*
 *
 * mp_desktop.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/time.h>
#if defined(sgi)
extern "C" {  extern int ioctl 	(int, int, ...) ; };
#endif     
#if defined(SVR4)
#include <sys/filio.h>
#endif     
#include <tt_options.h>
#include <util/tt_global_env.h>
#include <util/tt_ldpath.h>
#include <util/tt_host.h>
#include <mp/mp_desktop.h>
#include <mp/mp_mp.h>
#include <X11/Xatom.h>
#if defined(OPT_DLOPEN_X11)
#include <dlfcn.h>
#endif
#if defined(SVR4)
#	include <unistd.h>
#endif				// SVR4

#ifdef PROF
       /* can't use dlopen in profiling mode */
#	undef OPT_DLOPEN_X11
#endif

#ifdef OPT_DLOPEN_X11
typedef int (*_Tt_xfn_ptr)(...);
struct {
	_Tt_xfn_ptr	XOpenDisplay;
	_Tt_xfn_ptr	XCloseDisplay;
	_Tt_xfn_ptr	XGetSelectionOwner;
	_Tt_xfn_ptr	XSetSelectionOwner;
	_Tt_xfn_ptr	XCreateSimpleWindow;
	_Tt_xfn_ptr	XSelectInput;
	_Tt_xfn_ptr	XFlush;
	_Tt_xfn_ptr	XChangeProperty;
	_Tt_xfn_ptr	XDeleteProperty;
	_Tt_xfn_ptr	XGetWindowProperty;
	_Tt_xfn_ptr	XSetIOErrorHandler;
	_Tt_xfn_ptr	XInternAtom;
	_Tt_xfn_ptr	XSync;
	_Tt_xfn_ptr	XNextEvent;
	_Tt_xfn_ptr	XRefreshKeyboardMapping;
} _tt_xlib;
#	define CALLX11(fn) (*_tt_xlib . fn)
#else
#	define CALLX11(fn) fn
#endif				// OPT_DLOPEN_X11

static int parse_Xdisplay_string(_Tt_string display,
				 _Tt_string &host,
				 pid_t &svnum);


_Tt_desktop::
_Tt_desktop()
{
	_xdisplay = (Display *)0;
}

_Tt_desktop::
~_Tt_desktop()
{
}



int _Tt_desktop::
init(_Tt_string dt_handle, _Tt_dt_type /* t */)
{
	char		*buf;
	_Tt_string	h;
	pid_t		s;
	int		parse_status;
	
	if (_xdisplay != (Display *)0) {
		return(1);
	}
	
#ifdef OPT_DLOPEN_X11
	int		load_xlib_environment();

	if (! load_xlib_environment()) {
		fprintf(stderr,"Couldn't find libX11.so library\n");
		return(0);
	}
#endif				// OPT_DLOPEN_X11

	_Tt_string numeric_display;
	parse_status = parse_Xdisplay_string(dt_handle, h, s);
	switch (parse_status) {
	      case 1:
		buf = (char *)malloc(32);
		// important to always use screen 0 for the case where
		// multiple displays are used.
		sprintf(buf,"%d.0",s);
		numeric_display = h.cat(":").cat(buf);
		free(buf);
		break;
	      case 2:
		buf = (char *)malloc(32);
		sprintf(buf,":%d.0",s);
		numeric_display = buf;
		free(buf);
		break;
	      case 3:
		buf = (char *)malloc(32);
		sprintf(buf,"unix:%d.0", s);
		numeric_display = buf;
		free(buf);
		break;
	      case 0:
		return(0);
	      default:
		break;
	}
	
	if (! (_xdisplay = (Display *)CALLX11(XOpenDisplay)((char *)numeric_display))) {
		return(0);
	}

	return(1);
}


void _Tt_desktop::
set_error_handler(_Tt_dt_errfn efn)
{
	CALLX11(XSetIOErrorHandler)((XIOErrorHandler)efn);
}


int _Tt_desktop::
close()
{
	// delete all properties set and close connection to desktop
	
	CALLX11(XCloseDisplay)(_xdisplay);
	return(1);
}


int _Tt_desktop::
notify_fd()
{
	return ConnectionNumber(_xdisplay);
}


     

int _Tt_desktop::
process_event()
{
	XEvent		xev;
	XMappingEvent	*xm;
	int		pending;
	int		iostat;

	if (_xdisplay == (Display *)0) {
		return(0);
	}

	CALLX11(XFlush)(_xdisplay);
	xev.type = 0;
	iostat=ioctl(notify_fd(), FIONREAD, (char *)&pending);
	if (iostat == -1 || pending == 0) {
		// X server went down
		return(0);
	}
	if (_xdisplay != (Display *)0) {
		CALLX11(XNextEvent)(_xdisplay, &xev);
		if (xev.type == MappingNotify) {
			xm = (XMappingEvent *)&xev;
			CALLX11(XRefreshKeyboardMapping)(xm);
		}
	}

	return(1);
}



int _Tt_desktop::
lock_prop(_Tt_string pname)
{
	Atom	patom;
	Window	owner;
	Window	sel;

	if (_xdisplay == (Display *)0) {
		return(0);
	}

	patom = CALLX11(XInternAtom)(_xdisplay, (char *)pname, False);
	if (patom == None) {
		return(0);
	}

	CALLX11(XSync)(_xdisplay, False);
	if (prop_is_locked(pname)) {
		return(0);
	}

	owner = CALLX11(XCreateSimpleWindow)(_xdisplay,
					     DefaultRootWindow(_xdisplay),
					     1, 1,
					     10, 10,
					     1,
					     BlackPixel(_xdisplay,
							DefaultScreen(_xdisplay)),
					     WhitePixel(_xdisplay,
							DefaultScreen(_xdisplay)));
	// disable all X events to this window.

	CALLX11(XSelectInput)(_xdisplay, owner, NoEventMask);

	// XXX: we really want to specify something like 1L instead of
	// CurrentTime to insure that only this program will get the
	// selection if it isn't already taken but the ow nightly's as
	// well as R5 seem to have a problem with that.

	CALLX11(XSetSelectionOwner)(_xdisplay, patom, owner, CurrentTime);

	sel = CALLX11(XGetSelectionOwner)(_xdisplay, patom);
	return(sel == owner);
}


int _Tt_desktop::
set_prop(_Tt_string pname, _Tt_string &val)
{
	Window			rootw;
	Atom			patom;
	char			*v1;
	const unsigned char	*v;
	
	if (_xdisplay == (Display *)0) {
		return(0);
	}

	patom = CALLX11(XInternAtom)(_xdisplay, (char *)pname, False);
	if (patom == None) {
		return(0);
	}
	
	rootw = DefaultRootWindow(_xdisplay);
	v1 = (char *)val;
	v = (const unsigned char *)v1;
	CALLX11(XChangeProperty)(_xdisplay, rootw,
				 patom, XA_STRING, 8,
				 PropModeReplace,
				 v, val.len());
	CALLX11(XFlush)(_xdisplay);
	return(1);
}



int _Tt_desktop::
del_prop(_Tt_string pname)
{
	Window		rootw;
	Atom		patom;
	
	if (_xdisplay == (Display *)0) {
		return(0);
	}

	patom = CALLX11(XInternAtom)(_xdisplay, (char *)pname, False);
	if (patom == None) {
		return(0);
	}

	rootw = DefaultRootWindow(_xdisplay);
	CALLX11(XDeleteProperty)(_xdisplay, rootw, patom);
	CALLX11(XFlush)(_xdisplay);

	return(1);
}



int _Tt_desktop::
get_prop(_Tt_string pname, _Tt_string &pval)
{
	Atom			anatom;
	int			format;
	int			items;
	int			left_to_read;
	unsigned char		*val = (unsigned char *)0;
	Atom			tt_xatom;
	
	if (_xdisplay == (Display *)0) {
		return(0);
	}

	tt_xatom = CALLX11(XInternAtom)(_xdisplay, (char *)pname, False);
	if (tt_xatom == None) {
		return(0);
	}
	CALLX11(XGetWindowProperty)(_xdisplay,  DefaultRootWindow(_xdisplay),
				    tt_xatom,
				    0, 20, False, XA_STRING,
				    &anatom, &format, (unsigned long *)&items,
				    (unsigned long *)&left_to_read,
				    &val);	
	if (val == (unsigned char *)0) {
		return(0);
	}
	pval = (char *)val;
	return(1);
}



/* 
 * Parse a string in X11 "display" format and return the host and server
 * number found. If parse errors occur return 0, else return 1 if the
 * host is not the local host and 2 if the host is the local host.
 */
static int
parse_Xdisplay_string(_Tt_string display, _Tt_string &host, pid_t &svnum)
{
	int		status = 1;
	int	   	offset;
	_Tt_host_ptr	h;
	_Tt_host_ptr	localh;
	char		*dstr;
	
	offset = display.index(':');
	if (offset == -1) {
		return(0);
	}
	if (offset == 0) {
		// use local host
		(void)_tt_global->get_local_host(h);
		host = h->stringaddr();
		status = 2;
	} else {
		host = display.mid(0, offset);
		if (host == "unix") {
			(void)_tt_global->get_local_host(h);
			host = h->stringaddr();
			status = 3;
		} else {
			if (! _tt_global->find_host_byname(host, h)) {
				if (! _tt_global->find_host(host, h, 1)) {
					return(0);
				}
			} 
			host = h->stringaddr();
			if (_tt_global->get_local_host(localh)) {
				if (localh->stringaddr() == host) {
					status = 2;
				}
			}
		}
	}
	// now get the server number
	dstr = (char *)display + offset + 1;
	if (*dstr == ':') {
		// ugh, a decnet connection
		dstr++;
	}
	if (1 != sscanf(dstr, "%d", &svnum)) {
		return(0);
	}

	return(status);
}


int _Tt_desktop::
prop_is_locked(_Tt_string pname)
{
	Atom		tt_xatom;

	if (_xdisplay == (Display *)0) {
		return(0);
	}

	tt_xatom = CALLX11(XInternAtom)(_xdisplay, (char *)pname, False);
	if (tt_xatom == None) {
		return(0);
	}
	return(CALLX11(XGetSelectionOwner)(_xdisplay, tt_xatom) != None);
}



_Tt_string _Tt_desktop::
session_name(_Tt_string dt_handle)
{
	char		cid[64];
	_Tt_string	h;
	pid_t		s;
	_Tt_string	name = (char *)0;

	if (0==parse_Xdisplay_string(dt_handle, h, s)) {
		return((char *)0);
	}
	sprintf(cid, "X %s %d", (char *)h, s);
	name = cid;
	return(name);
}


#ifdef OPT_DLOPEN_X11

/************************************************************************** 
 * This section contains functions for dynamically loading in the
 * necessary X11 functions. This avoids the need for applications to link
 * in libX11. Note that all of this section is ifdefd with OPT_DLOPEN_X11 so
 * only functions relevant to dynamic loading of X11 should be included.
 **************************************************************************/



static int
load_xlib_environment()
{
	int		load_xlib_fns_from_handle(void *xlib_handle);
	int		full_ldpath(_Tt_string libname, _Tt_string &path);

	// open libX11.so and fill in _tt_xlib with pointers to
	// functions
	void		*xlib_handle;
	_Tt_string	xlib_path;

	// first try opening the current executable to see if the
	// functions have already been defined
	xlib_handle = dlopen((char *)0, 1);
	if (load_xlib_fns_from_handle(xlib_handle)) {
		return(1);
	}

#ifndef SVR4	
	// have to dlopen libX11.so from somewhere
	if (! tt_ldpath("libX11.so", xlib_path)) {
		return(0);
	}
#else
	// SVR4 version of dlopen does the path searching for us
	// (yay!). 
	xlib_path = "libX11.so";
#endif				// !SVR4

	xlib_handle = dlopen((char *)xlib_path, 1);

	if (xlib_handle == (void *)0) {
		return(0);
	}
	
	return(load_xlib_fns_from_handle(xlib_handle));
}




static int
load_xlib_fns_from_handle(void *xlib_handle)
{
#if defined(__STDC__)
#define	DLINK_FN(fn)\
	_tt_xlib . fn = (_Tt_xfn_ptr)dlsym(xlib_handle, #fn);		\
	if ( _tt_xlib . fn  == (_Tt_xfn_ptr)0) {			\
		return(0);						\
	}								
#else /* __STDC__ */
#define	DLINK_FN(fn)\
	_tt_xlib . fn = (_Tt_xfn_ptr)dlsym(xlib_handle, "fn");		\
	if ( _tt_xlib . fn  == (_Tt_xfn_ptr)0) {			\
		return(0);						\
	}								
#endif /* __STDC__ */

	DLINK_FN(XOpenDisplay)
	DLINK_FN(XCloseDisplay)
	DLINK_FN(XGetSelectionOwner)
	DLINK_FN(XSetSelectionOwner)
	DLINK_FN(XCreateSimpleWindow)
	DLINK_FN(XSelectInput)
	DLINK_FN(XFlush)
	DLINK_FN(XChangeProperty)
	DLINK_FN(XDeleteProperty)
	DLINK_FN(XGetWindowProperty)
	DLINK_FN(XSetIOErrorHandler)
	DLINK_FN(XInternAtom)
	DLINK_FN(XSync)
	DLINK_FN(XNextEvent)
	DLINK_FN(XRefreshKeyboardMapping)

	return(1);
}

#endif				// OPT_DLOPEN_X11
