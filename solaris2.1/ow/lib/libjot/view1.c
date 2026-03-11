/*
 *	@(#)view1.c 1.4 92/05/06 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <ctype.h>
#include <stdarg.h>
#include <jot/jot.h>
#include <jot/view.h>
#include <jot/font.h>
#include <jot/text.h>
#include <jot/color.h>
#include <jot/span.h>
#include "assert.h"
#include "psinter.h"

#if !defined(SVR4)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#endif 

void	JotView_Modify();

static JotView	*viewroot;	/* the set of all views on texts */
Jot_formatter_info  Jot_defaultinfo;

void
JotView_KeyboardDefault(JotView *v, int c)
{
}

void
JotView_MouseDefault(JotView *v, int button, int action, int pos)
{
    fprintf(stderr, dgettext (LIBWIRE_TEXTDOMAIN,
	"Warning: default Mouse controller called erroneously!\n"));
}

boolean
JotView_SelectionStartDefault(JotView *v, int pos)
{
    fprintf(stderr, dgettext (LIBWIRE_TEXTDOMAIN,
	"Warning: default SelectionStart controller called erroneously!\n"));
    return TRUE;	/* default is to always begin selections */
}

void
JotView_SelectionAlterDefault(JotView *v, int rank)
{
}

int JotView_DirtyViews = 0;

/* If a view object exists, it is in the list of ALL views.  If it has
   an associated text object, it is in that text object's list of views.
   It has a server canvas associated with it if viewport >= 0.

   So, we have a routine to create a view, with no server canvas.  One
   which takes a view and a canvas token/wire pair and associate them
   (this is for the text server).  And we have one which takes a view and
   a text object, and associate them. */

JotView *
JotView_NewNoCanvas()
{
    extern Jot_formatter_info	Jot_defaultinfo;
    JotView *v;

    v = (JotView *) jot_alloc(sizeof (JotView));
    if (v != 0) {
	memset((char *) v, 0, sizeof (JotView));
	JotView_SetDevice(v, Jot_Printer);
	v->frame_pos = -1;

	/* link this guy into the world list of views */
	v->allprev = 0;
	if ((v->allnext = viewroot) != 0)
	    v->allnext->allprev = v;
	viewroot = v;

	JotView_SetMargins(v, 10, 10, 0, 0);
	v->defaultinfo = Jot_defaultinfo;
	v->bgcolor = JotColor_New(0, 0, 256);
	JotView_Canvas(v) = -1;
    }
    return v;
}

boolean
JotView_BindViewToCanvas(JotView *v, int canvas, wire_Wire wire)
{
    JotView_Wire(v) = wire;
    JotView_Canvas(v) = canvas;
    JotView_SetControllers(v, JotView_KeyboardDefault,
			   JotView_MouseDefault,
			   JotView_SelectionStartDefault,
			   JotView_SelectionAlterDefault);
    JotView_SetDevice(v, Jot_NeWS);
    return wire_RegisterToken(JotView_Wire(v), canvas, (caddr_t) v);
}

void
JotView_SetText(JotView *v, JotText *t)
{
    if (v->text == t)
	return;
    /* if old one exists, unlink ourselves, and reset the marks */
    if (v->text != 0) {
	int i;

	if (v->viewnext)
	    v->viewnext->viewprev = v->viewprev;
	if (v->viewprev)
	    v->viewprev->viewnext = v->viewnext;
	else {
	    assert(v->text->views == v);
	    v->text->views = v->viewnext;
	}
	for (i = v->alines; --i >= 0;)
	    if (v->newinfo[i].text != 0) {
		JotSpan_Free(v->newinfo[i].text);
		v->newinfo[i].text = 0;
	    }
	JotView_DamageView(v);	/* this delete's lineinfo spans  */
	JotSpan_SetText(v->top, t, 0, 0);
    } else {
	v->top = JotSpan_NewI(t, 0, 0);
	JotView_Modify(v);
    }

    /* now link ourself into the list of views for this text */
    v->text = t;
    if (t != 0) {
	if (v->viewnext = t->views)
	    v->viewnext->viewprev = v;
	t->views = v;
	v->viewprev = 0;

	if (v->type == Jot_NeWS) {
	    if (!wire_SetCurrent(JotView_Wire(v))) {
		fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
			"JotView not attached to a valid wire.\n"));
		abort(0);
	    }
	    cps_setholder(JotView_Canvas(v), JotText_Holder(t, JotView_Wire(v)));
	    v->display_caret = 1;
	}
	v->lasttextmodified = v->text->modified;
    }
}

JotView *
JotView_New(JotText *t)
{
    register JotView	*v;
    wire_Wire		wire;
    int			canvas;

    wire = wire_Current();
    v = JotView_NewNoCanvas();
    if (v != 0) {
	canvas = wire_AllocateTokens(wire, 1);
	cps_makecanvas(canvas);
	wire_DrainSync(wire, NULL);
	if (!JotView_BindViewToCanvas(v, canvas, wire)) {
	    JotView_Free(v);
	    v = 0;
	} else
	    JotView_SetText(v, t);
    }
    return v;
}

JotView *
JotView_View(wire_Wire w, int c)
{
    return (JotView *) wire_TokenData(w, c);
}

void
JotView_FreeInternal(JotView *v)
{
    register int    i;

    for (i = v->alines; --i >= 0;) {
	if (v->lineinfo[i].text)
	    JotSpan_Free(v->lineinfo[i].text);
	if (v->newinfo[i].text)
	    JotSpan_Free(v->newinfo[i].text);
    }
    if (v->top != 0)
	JotSpan_Free(v->top);
    if (v->lineinfo != 0) {
	free((char *) v->lineinfo);
	free((char *) v->newinfo);
    }

    /* unlink from list of all views */
    if (v->allnext)
	v->allnext->allprev = v->allprev;
    if (v->allprev)
	v->allprev->allnext = v->allnext;
    else {
	assert(viewroot == v);
	viewroot = v->allnext;
    }
    if (JotView_Canvas(v) >= 0)
	wire_DeallocateTokens(JotView_Wire(v), JotView_Canvas(v), 1);
    free((char *) v);
}

/* Free'ing a JotView sends /destroy to the server object, which will
   send a callback up the wire saying this object has gone obsolete. */

void
JotView_Free(JotView *v)
{
    if (JotView_Canvas(v) >= 0)
	cps_destroy(JotView_Canvas(v));
    else
	JotView_FreeInternal(v);
}

int
JotView_Characters(JotView *v)
{
    register int    pos0;
    Jot_lineinfo    *li;

    if (v->text == 0)
	return_error(-1, Jot_ETEXT);
    JotView_PartialUpdate(v);

    return v->bottom - JotSpan_QuickP(v->top);
}

int
JotView_Lines(JotView *v)
{
    if (!JotView_PartialUpdate(v))
	return -1;

    return v->vlines;
}

void
JotView_BoundingBox(JotView *v, JotBoundingBox *r)
{
    r->x = v->bbox.xl;
    r->y = v->bbox.yb;
    r->width = v->bbox.xr - v->bbox.xl;
    r->height = v->bbox.yt - v->bbox.yb;
}

void
JotView_CalculateBBox(JotView *v)
{
    v->bbox.xl = v->borders.left;
    v->bbox.yb = v->borders.bottom;
    v->bbox.xr = v->width - v->borders.right;
    v->bbox.yt = v->height - v->borders.top;
}    

void
JotView_SetShapeInternal(JotView *v, int w, int h)
{
    v->width = w;
    v->height = h;
    JotView_CalculateBBox(v);
}

void
JotView_SetShape(JotView *v, int w, int h)
{
    if (JotView_Canvas(v) != -1)
	cps_setshape(JotView_Canvas(v), w, h);
    else
	JotView_SetShapeInternal(v, w, h);
}

void
JotView_SetMargins(JotView *v, int left, int right, int top, int bottom)
{
    v->borders.left = left;
    v->borders.right = right;
    v->borders.top = top;
    v->borders.bottom = bottom;
    JotView_CalculateBBox(v);
}

void
JotView_Margins(JotView *v, int *left, int *right, int *top, int *bottom)
{
    *left = v->borders.left;
    *right = v->borders.right;
    *top = v->borders.top;
    *bottom = v->borders.bottom;
}

int
JotView_RelativeLineFromPosition(JotView *v, int pos)
{
    Jot_lineinfo    *li;
    register int    i;

    if (!JotView_PartialUpdate(v))
	return -1;
    if (JotSpan_Position(v->top) > pos)
	return_error(-1, Jot_ERANGECHECK);
    for (li = v->validinfo, i = 0; i < v->vlines; i++, li++)
	if (JotSpan_Position(li->text) <= pos &&
	    pos < JotSpan_Position(li->text) + li->usedlength)
	    return i;
    return_error(-1, Jot_ERANGECHECK);
}

static
null_proc()
{
}

static
scan_handleeol(Jot_formatter_state *fs, Jot_formatter_info *fi,
	       Jot_lineinfo *li, int pos, int ntabs)
{
    return pos;
}

static Jot_formatter_ops scan_ops = {
    null_proc,
    scan_handleeol
};

int
JotView_PositionXLocation(JotView *v, int pos)
{
    Jot_view_coord	point;
    Jot_formatter_info	fi;
    int			line;

    line = JotView_RelativeLineFromPosition(v, pos);
    if (line < 0)
	return 0;
    point.pos = pos;
    fi = v->validinfo[line].fi;
    Jot_scan_and_apply(&v->validinfo[line], &fi, &scan_ops,
		       FIXED_HUGE, &point);
    return floorfr(point.p.x);
}

void
JotView_SetFont(JotView *v, JotFont *font)
{
    if (!v->gotsetfont)
	v->dontsetfont = 1;
    v->defaultinfo.font = font;
    v->defaultinfo.parameters[F_FONTFAMILY] = (int) font->family;
    v->defaultinfo.parameters[F_POINTSIZE] = font->size;
    JotView_DamageView(v);
}

void
JotView_UpdateViews()
{
    register JotView	*vw;
    register int	count, i;

    for (count = JotView_DirtyViews, vw = viewroot;
	 vw != 0 && count > 0;
	 vw = vw->allnext)
	if (vw->modified) {
	    if (vw->damagedonce)
		JotView_Redisplay(vw, FALSE);
	    count -= 1;
	}
}

void
JotView_Modify(JotView *v)
{
    if (v->modified)
	return;
    v->modified = 1;
    JotView_DirtyViews += 1;
}

boolean
JotView_EnsurePositionVisible(JotView *v, int pos)
{
    if (pos < 0 || pos > JotText_Characters(v->text))
	return_error(FALSE, Jot_ERANGECHECK);
    v->frame_pos = pos;
    JotView_Modify(v);

    return TRUE;
}

void
JotView_Unmodify(JotView *v)
{
    if (!v->modified)
	return;
    v->modified = 0;
    JotView_DirtyViews -= 1;
    assert(JotView_DirtyViews >= 0);
}

void
JotView_SetReadOnly(JotView *v, boolean on)
{
    if ((on == TRUE) != v->readonly) {
	v->readonly = !v->readonly;
	JotView_Modify(v);
    }
}

void
JotView_SetLineStyle(JotView *v, JotLineStyle linestyle)
{
    if (v->defaultinfo.parameters[F_LINESTYLE] != linestyle) {
	v->defaultinfo.parameters[F_LINESTYLE] = linestyle;
	JotView_DamageView(v);
    }
}

void
JotView_CatchEvent(JotView *v, ...)
{
    JotEventName    type;
    va_list	    args;

    va_start(args, v);

    while ((type = va_arg(args, JotEventName)) != jot_null_event) {
	void	(*handler)() = (void (*)()) va_arg(args, void *);

	switch (type) {
	case jot_selection_start_event:
	    if (handler == 0)
		v->controllers.selection_start = JotView_SelectionStartDefault;
	    else
		v->controllers.selection_start = (boolean (*) jot_proto((JotView *v, int position))) handler;
	    cps_setqueryselectionstart(JotView_Canvas(v),
				       handler != (void (*)()) JotView_SelectionStartDefault);
	    break;

	case jot_mouse_event:
	    v->controllers.mouse = handler;
	    cps_settrackable(JotView_Canvas(v),
			     (handler != JotView_MouseDefault &&
			      v->controllers.selection_start ==
			      JotView_SelectionStartDefault));
	    break;

	case jot_selection_alter_event:
	    v->controllers.selection_alter = handler;
	    break;

	case jot_keyboard_event:
	    v->controllers.kbd = handler;
	    break;

	case jot_undo_event:
	    v->controllers.undo = handler;
	    break;

	case jot_find_event:
	    v->controllers.find = handler;
	    break;

	case jot_again_event:
	    v->controllers.again = handler;
	    break;

	default:
	    fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"jot: unknown controller; %d\n"), type);
	    break;
	}
    }
}

void
JotView_SetControllers(JotView *v, void (*kbd)(), void (*mouse)(),
		       boolean (*sel_start)(), void (*sel_alter)())
{
    if (kbd != 0)
	JotView_CatchEvent(v, jot_keyboard_event, kbd, jot_null_event);
    if (sel_start != 0)
	JotView_CatchEvent(v, jot_selection_start_event, sel_start, jot_null_event);
    if (mouse != 0)
	JotView_CatchEvent(v, jot_mouse_event, mouse, jot_null_event);
    if (sel_alter != 0)
	JotView_CatchEvent(v, jot_selection_alter_event, sel_alter, jot_null_event);
}
