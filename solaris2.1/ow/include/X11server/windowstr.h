/*
 * @(#)windowstr.h 24.5 90/11/12
 */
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

#ifndef WINDOWSTRUCT_H
#define WINDOWSTRUCT_H

#include <cscript/cscript.h>
#include <X11server/window.h>
#include <X11server/pixmapstr.h>
#include <X11server/property.h>
#include <X11server/resource.h>	/* for ROOT_WINDOW_ID_BASE */
#include <X11server/dix.h>
#include <X11server/miscstruct.h>
#include <X11server/grabs.h>
#include <X11/Xprotostr.h>
#include <X11server/input.h>

#define	SameBackground(as, a, bs, b)				\
	((as) == (bs) && ((as) == None ||			\
			  (as) == ParentRelative ||		\
			  SamePixUnion(a,b,as == BackgroundPixel)))

#define	SameBorder(as, a, bs, b)	\
	EqualPixUnion(as, a, bs, b)

/*
 * this struct holds additional data for X interest compression.
 * each of the interest holds a ptr to the interest for each set.
 */
#define	NUM_SETS	3		/* number of interest sets */

/*
 * Interesting event info
 */
typedef struct _xev_handle_stuff	{
	ClientPtr		client;			/* the client */
	XID			resource;		/* resource DB id */
	Mask			eventMask;		/* interesting events */
	XInterest		*asyncinterest;
	XInterest		*syncinterest;
	struct _xev_handle_stuff *next;
} xev_handle_stuff;

typedef struct _WindowOpt	{
    unsigned long backingBitPlanes;
    unsigned long backingPixel;
    PropertyPtr	userProps;
    GrabPtr passiveGrabs;
#ifdef XINPUT
    Mask    otherEventMasks;
    struct _OtherInputMasks *inputMasks;
#endif  XINPUT
#ifdef MULTIBUF
    /* Optional method invoked after resizing. */
    void (* ResizeAfter) (/* REF pWin */);
#endif MULTIBUF
#ifdef SHAPEEXT
    SHAPE BoundingShape;
    SHAPE ClipShape;
#endif SHAPEEXT
} WindowOpt;

/* 
 * X specific window information.  Every X window has one of these structs.
 */
typedef struct _XWindowStuff {
	ClientPtr client;		/* client object for creator */
	Mask eventMask;			/* interesting events for this canvas */
	Mask suppressMask;		/* suppressed events for this canvas */

	unsigned cvInResourceDB:1;	/* this canvas is still in the resource
					 * DB.  If false, it has been destroyed
					 * as far as the X protocol is
					 * concerned, but may still have 
					 * references inside the server.
					 */
	unsigned backingStore:2;
	unsigned pad:13;
	unsigned short borderWidth;


	xev_handle_stuff *xevh;		/* event info & interests */
	XInterest *suppressinterest;	/* event suppression */

	/*
	 * grody hack to deal with multiple exposure interests on
	 * the same canvas
	 */
	unsigned int	last_damage_serial;
	SHAPE		last_damage_area;

	WindowOpt	*optional;

} XWindowStuff;

#define cv_xstuff(cv)		(cv)->xwindowstuff
#define cv_optional(cv)		cv_xstuff(cv)->optional

#define xcs_x(cvref)		cv_xstuff(xncv_ref(cvref))
#define	xcs_optional(cvref)	(xcs_x(cvref)->optional)

#define	xcs_wid(cvref)		(xncv_ref(cvref)->wid)
#define	xcs_visual(cvref)	(xncv_ref(cvref)->pVisual)
#define	xcs_colormap(cvref)	(xncv_ref(cvref)->colormap)

#define	xcs_backmap(cvref)	(xncv_ref(cvref)->background.pixmap)
#define	xcs_backpixel(cvref)	(xncv_ref(cvref)->background.pixel)
#define	xcs_backgroundstate(cvref)	(xncv_ref(cvref)->bgState)

#define	xcs_bordermap(cvref)	(xncv_ref(cvref)->border.pixmap)
#define	xcs_borderpixel(cvref)	(xncv_ref(cvref)->border.pixel)
#define	xcs_borderispixel(cvref)	(xncv_ref(cvref)->borderIsPixel)

#define	xcs_override(cvref)	(xncv_ref(cvref)->overrideRedirect)
#define xcs_saveback(cvref)	(xncv_ref(cvref)->saveback)

#define	xcs_client(cvref)	(xcs_x(cvref)->client)
#define xcs_xevh(cvref)		(xcs_x(cvref)->xevh)

#define cv_suppmask(cv)		(cv_xstuff(cv)->suppressMask)
#define cv_allmask(cv)		(cv_xstuff(cv)->eventMask)
#define	xcs_suppmask(cvref)	(xcs_x(cvref)->suppressMask)
#define	xcs_allmask(cvref)	(xcs_x(cvref)->eventMask)

#define	xcs_borderwidth(cvref)	(xcs_x(cvref)->borderWidth)
#define	xcs_backstore(cvref)	(xcs_x(cvref)->backingStore)
#define	xcs_cvinresourcedb(cvref)	(xcs_x(cvref)->cvInResourceDB)

#define	xcs_lastdamserial(cvref)	(xcs_x(cvref)->last_damage_serial)
#define	xcs_lastdamarea(cvref)	(xcs_x(cvref)->last_damage_area)

#define	wUseDefault(cvref, field, def)	\
	(xcs_optional(cvref) ? xcs_optional(cvref)->field : def)

#define	xcs_backingbitplanes(cvref) wUseDefault(cvref, backingBitPlanes, ~0L)
#define	xcs_backingpixel(cvref)	wUseDefault(cvref, backingPixel, 0)
#define	xcs_properties(cvref)	wUseDefault(cvref, userProps, NULL)
#define xcs_passivegrabs(cvref)	wUseDefault(cvref, passiveGrabs, NULL)

#define	xcs_setbackingbitplanes(cvref, value)	\
	(xcs_optional(cvref)->backingBitPlanes = (value))
#define	xcs_setbackingpixel(cvref, value)	\
	(xcs_optional(cvref)->backingPixel = (value))
#define	xcs_setproperties(cvref, value)	\
	(xcs_optional(cvref)->userProps = (value))
#define xcs_setpassivegrabs(cvref, value)	\
	(xcs_optional(cvref)->passiveGrabs = (value))

#ifdef XINPUT

#define xcs_inputmasks(cvref) \
	(xcs_optional(cvref)->inputMasks)

#define xcs_setinputmasks(cvref,value)  \
	(xcs_optional(cvref)->inputMasks = (value) )

#define xcs_othereventmasks(cvref) \
	(xcs_optional(cvref)->otherEventMasks)

#define xcs_setothereventmasks(cvref, value) \
	(xcs_optional(cvref)->otherEventMasks)

#endif /* XINPUT */
#ifdef MULTIBUF
#define xcs_resizeafter(cvref)	wUseDefault(cvref, ResizeAfter, NULL)
#define xcs_setresizeafter(cvref, value)	\
	(xcs_optional(cvref)->ResizeAfter = (value))
#endif MULTIBUF

#ifdef SHAPEEXT
#define cv_boundingshape(cv)		(cv_optional(cv)->BoundingShape)
#define cv_clipshape(cv)		(cv_optional(cv)->ClipShape)
#define cv_setboundingshape(cv, value)	cv_optional(cv)->BoundingShape = (value)
#define cv_setclipshape(cv, value)	cv_optional(cv)->ClipShape = (value)

#define xcs_boundingshape(cvref)	(xcs_optional(cvref)->BoundingShape)
#define xcs_clipshape(cvref)		(xcs_optional(cvref)->ClipShape)
#define xcs_setboundingshape(cvref, value) \
	xcs_optional(cvref)->BoundingShape = (value)
#define xcs_setclipshape(cvref, value) \
	xcs_optional(cvref)->ClipShape = (value)
#endif SHAPEEXT


/* return the real ID of a window, taking care not to find one that's 
 * been pulled from the resource DB */

#define	xcs_realwid(cvref) (xcs_x(cvref) ?	\
		(xcs_cvinresourcedb(cvref) ? xcs_wid(cvref) : None) \
		: xcs_wid(cvref))

extern int DeleteWindow();
extern int ChangeWindowAttributes();
extern int WalkTree();
extern CreateRootWindow();
extern REF CreateWindow();
extern int DeleteWindow();
extern int DestroySubwindows();
extern int GetWindowAttributes();
extern int ConfigureWindow();
extern int ReparentWindow();
extern int MapWindow();
extern int MapSubwindow();
extern void UnmapWindow();
extern int UnmapSubwindow();

extern Bool MakeWindowOptional();

extern void xcs_destroy_window();
#endif /* WINDOWSTRUCT_H */
