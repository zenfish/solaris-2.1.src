#pragma ident	"@(#)TextUtil.c	3.7	92/01/20 lib/libXol SMI"	/* textedit:TextUtil.c 1.5	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#include <stdio.h>

#include <X11/IntrinsicP.h>
#include <X11/Xatom.h>

#include <Xol/OpenLook.h>
#include <Xol/RootShell.h>
#include <Xol/TextUtil.h>
#include <Xol/Util.h>


typedef struct _PropertyEventInfo
   {
   Display * display;
   Window    window;
   Atom      atom;
   } PropertyEventInfo;


static Bool _IsPropertyNotify();


/*
 * _IsGraphicsExpose
 *
 * The \fI_IsGraphicsExpose\fR function is used as a predicate function
 * for check event processing.  It is normally used to determine if
 * GraphicsExpose events caused by scrolling (XCopyArea) window contents
 * has occurred.  Note a XCopyArea is guaranteed to generate at least
 * one NoExpose event and this event will follow all necessary GraphicsExpose
 * events caused by the copy.
 *
 * Synopsis:
 *
 *#include <TextUtil.h>
 * ...
 */

extern Bool
_IsGraphicsExpose(d, event, arg)
Display *     d;
XEvent *      event;
char *        arg;
{

return (Bool)(event-> xany.window == (Window)arg
                                  &&
             (event-> type == GraphicsExpose || event-> type == NoExpose));

} /* _IsGraphicsExpose() */


/*
 * _CreateCursorFromBitmaps
 *
 * The \fI_CreateCursorFromBitmaps\fR procedure is used to create the
 * the TextEdit drag-and-drop cursor.  It uses the bitmaps created
 * by the DragText procedure (in TextEdit.c); clearing the text area
 * in the source bitmap then drawing the text into the source.
 *
 * See also:
 *
 * _CreateCursorFromBitmaps(3)
 *
 * Synopsis:
 *
 *#include <TextUtil.h>
 * ...
 */

Cursor
 _CreateCursorFromBitmaps(Display*  dpy, Widget widget,
	Pixmap source, Pixmap mask, GC gc, char* foreground, char* background,
	char* s, int l, Position x, Position y, int XHot, int YHot,
	Pixmap more)
{
XColor    fg;
XColor    bg;
XColor    xfg;
XColor    xbg;

XAllocNamedColor(dpy, widget->core.colormap, foreground, &fg, &xfg);
XAllocNamedColor(dpy, widget->core.colormap, background, &bg, &xbg);

XSetFunction(dpy, gc, GXcopy);

/*
 * note: the rectangle values can be set in the create function
 *       and used in the fill rectangle below
 *
 */

XFillRectangle(dpy, source, gc, 20, 23, 29, 9);
XSetFunction(dpy, gc, GXcopyInverted);

/*
 * note: x and y should be calculated in the routines here!
 *
 */

XDrawString(dpy, source, gc, x, y, s, l);

if (more)
   XCopyPlane(dpy, more, source, gc, 0, 0, 5, 9, 35, 10, 1L);


return (XCreatePixmapCursor(dpy, source, mask, &fg, &bg, XHot, YHot));

} /* end of _CreateCursorFromBitmaps */
/*
 * _XtLastTimestampProcessed
 *
 */

extern Time
_XtLastTimestampProcessed(widget)
Widget widget;
{
PropertyEventInfo lti;
XEvent            event;
Widget		  save = widget;

while (widget != (Widget)NULL && !XtIsRealized(widget))
	widget = XtParent(widget);

if (widget == (Widget)NULL) {
	lti.display = XtDisplay(save);
	lti.window  = RootWindowOfScreen(XtScreen(save));
} else {
	lti.display = XtDisplay(widget);
	lti.window  = XtWindow(widget);
}
lti.atom    = OlInternAtom(XtDisplay(widget), TIMESTAMP_NAME);

XChangeProperty(lti.display, lti.window, lti.atom, 
                XA_STRING, 8, PropModeAppend, (OLconst unsigned char *)"", 0);

XIfEvent(lti.display, &event, _IsPropertyNotify, (char *)&lti);

return (event.xproperty.time);

} /* end of _XtLastTimestampProcessed */
/*
 * _IsPropertyNotify
 *
 * The \fI_IsPropertyNotify\fR function is used as a predicate function
 * for check event processing.  It is normally used to determine when
 * PropertyNotify events caused when attempting to get a timestamp
 * has occurred.
 *
 * Synopsis:
 *
 *#include <TextUtil.h>
 * ...
 */

static Bool
_IsPropertyNotify(d, event, arg)
Display *     d;
XEvent *      event;
char *        arg;
{
PropertyEventInfo * propinfo = (PropertyEventInfo *)arg;

#ifdef DEBUG
fprintf(stderr,"type = %d (%d)\ndpy  = %x (%x)\nwin  = %x (%x)atom = %d (%d)\n",
event-> type, PropertyNotify, 
event-> xproperty.display , propinfo-> display ,
event-> xproperty.window  , propinfo-> window  ,
event-> xproperty.atom    , propinfo-> atom);
#endif

return (Bool)(event-> type == PropertyNotify                  &&
              event-> xproperty.display == propinfo-> display &&
              event-> xproperty.window  == propinfo-> window  &&
              event-> xproperty.atom    == propinfo-> atom);

} /* _IsPropertyNotify */
