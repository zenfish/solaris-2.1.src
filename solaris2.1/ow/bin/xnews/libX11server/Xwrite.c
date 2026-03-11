#ident "@(#)Xwrite.c	24.36 91/12/19 LIBX11SERVER SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * Xwrite.c - code for writing X events back to the client.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <ctype.h>
#include <sys/errno.h>

#define NEED_EVENTS
#define NEED_REPLIES

#include <X11/X.h>
#include <X11/Xproto.h>

#include <NeWS/PostScript.h>
#include <NeWS/psio.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/grabs.h>
#include <X11server/gcstruct.h>
#include <X11server/cache.h>
#include <cscript/servermd.h>

#ifdef	DEBUG
#define integer_val(src, dest)  {					\
				assert(src->type == integer_type);	\
				dest = src->value.integer;		\
				}
#else
#define integer_val(src, dest)	{					\
				if (src->type == integer_type) 		\
				     dest = src->value.integer;		\
				 else 					\
				     return typecheck_error_code;	\
				}
#endif	/* DEBUG */

extern void (* EventSwapVector[]) ();
extern void (* ReplySwapVector[256]) ();
extern void SLHostsExtend();
extern Mask x_window_client_mask();
extern void x_canvas_origin();
extern Atom MakeAtom();
extern REF get_currentinputfocus();

extern unsigned	 x_child_window(),
		 x_event_window(),
		 x_root_window();

extern int 	 get_mod_mask();
extern void	 x_coords_from_NeWS();
extern int	is_grabbed();
extern void 	implicit_pointer_grab();
extern REF	owner_event_grab_window(),
		get_nearest_X11_parent(),
		get_nearest_X11_window();
extern BYTE	PointerMap[];

XNCANVAS	motionHintCanvas;

static int	 keyButtonPointer_fields();

static enum error_type
		 but1_handler(),
		 but2_handler(),
		 but3_handler(),
		 enter_handler(),
		 exit_handler(),
		 grabenter_handler(),
		 grabexit_handler(),
		 exposure_handler(),
		 acceptfocus_handler(),
		 losefocus_handler(),
		 grabfocus_in_handler(),
		 grabfocus_out_handler(),
		 keystroke_event(),
		 motion_handler(),
		 subcreate_handler(),
		 destroy_handler(),
		 map_handler(),
		 unmap_handler(),
		 reparent_handler(),
		 configure_handler(),
		 circulate_handler(),
		 client_message_handler(),
		 gravity_handler(),
		 resize_handler(),
		 configure_request_handler(),
		 circulate_request_handler(),
		 map_request_handler(),
		 selectionclear_handler(),
		 selectionnotify_handler(),
		 selectionrequest_handler(),
		 colormapnotify_handler(),
		 propertynotify_handler(),
		 visibility_handler(),
		 reply_handler(),
		 keymapnotify_handler();


struct KeywordPair {
    char *name;
    enum error_type (*handler)();
};

static struct KeywordPair keyword_handlers[] = {
"LeftMouseButton",      but1_handler,
"MiddleMouseButton",    but2_handler,
"RightMouseButton",     but3_handler,
"EnterEvent",           enter_handler,
"ExitEvent",            exit_handler,
"GrabEnterNotify",      grabenter_handler,
"GrabExitNotify",       grabexit_handler,
"Damaged",              exposure_handler,
"AcceptFocus",          acceptfocus_handler,
"RestoreFocus",         acceptfocus_handler,
"LoseFocus",            losefocus_handler,
"GrabFocusInNotify",    grabfocus_in_handler,
"GrabFocusOutNotify",   grabfocus_out_handler,
"MouseDragged",         motion_handler,
"SubCreateNotify",      subcreate_handler,
"DestroyNotify",	destroy_handler,
"MapNotify",            map_handler,
"SubMapNotify",         map_handler,
"UnmapNotify",          unmap_handler,
"SubUnmapNotify",       unmap_handler,
"ReparentNotify",       reparent_handler,
"SubReparentNotify",    reparent_handler,
"ConfigureNotify",      configure_handler,
"SubConfigureNotify",   configure_handler,
"CirculateNotify",      circulate_handler,
"SubCirculateNotify",   circulate_handler,
"ClientMessage",        client_message_handler,
"GravityNotify",        gravity_handler,
"SubGravityNotify",     gravity_handler,
"ResizeRequest",        resize_handler,
"ConfigureRequest",     configure_request_handler,
"CirculateRequest",     circulate_request_handler,
"MapRequest",           map_request_handler,
"ColormapNotify",       colormapnotify_handler,
"SelectionClear",       selectionclear_handler,
"SelectionNotify",      selectionnotify_handler,
"SelectionRequest",     selectionrequest_handler,
"PropertyNotify",       propertynotify_handler,
"VisibilityNotify",     visibility_handler,
"Reply",		reply_handler,
"KeymapNotify",         keymapnotify_handler,
(char *) 0,		0
};

#ifdef XINPUT
DICT *keyword_handlers_dict;
#else
static   DICT *keyword_handlers_dict;
#endif /* XINPUT */
typedef enum error_type (* enumfuncptr)();

#define KeywordPairSize (sizeof(keyword_handlers) / sizeof(struct KeywordPair))

void
init_keypairs()
{
    register struct KeywordPair *kwdp = keyword_handlers;
    struct object obj;

    assert(keyword_handlers_dict == 0);         /* Should be a silly assert */
    keyword_handlers_dict =
	(DICT *) new_composite(NO_POOL, (struct object *)NULL,
	      dictionary_type, 2 * KeywordPairSize, (char *)NULL);

    for (kwdp = keyword_handlers; kwdp->name; ++kwdp) {
    	/* REMIND: when opaque is done correctly, change this */
	/* Use integer field for func ptr */
	obj.value.integer = (long) kwdp->handler;
	define_object_in_dictionary(
		new_name_from_str(kwdp->name), obj,
				keyword_handlers_dict, (ENTITY *)0);
    }
}


enum error_type
writeXevent(ee, event)
    register struct execution_environment *ee;
    struct corpus *event;
{
    register struct object *optr;
    register enum error_type result = no_error_code;
    extern int disableSynthetic;
    xEvent          x_event;

    /*
     * Paranoia.
     */
    memset(&x_event, 0, sizeof(x_event));

    if (disableSynthetic)
	event->corpus.event.synthetic = FALSE;
    switch (event->corpus.event.name.type) {
      case integer_type:
	result = keystroke_event(ee, event, &x_event);
	break;
      case name_type:
	    optr = FindObjectInDict(event->corpus.event.name,
						keyword_handlers_dict);
	    if (optr == 0) {
		result = rangecheck_error_code;
#ifdef DEBUG
                psio_fprintf(psio_stderr,
			"writeXevent called with unknown event\n");
		decode_object(psio_stderr, event->corpus.event.name, 4);
		psio_flush(psio_stderr);

#endif
            }
            else {      /* Execute the handler */
                register enumfuncptr f = (enumfuncptr)optr->value.integer;
                result = f(ee, event, &x_event);
            }
            break;
      default:
	result = rangecheck_error_code;
    }
    return result;
}

/*
 * returns TRUE if the event should be delivered to the client
 */
static int
keyButtonPointer_fields(ee, e, xe, dev_id, ecv)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
    int dev_id;				/* in case of a grab */
    REF ecv;
{
    REF scv;
    int samescreen;

    /*
     * Get the event source window from ClientData. We set it
     * in deliverXkbdevent for keyboard events and in search_ilists()
     * for mouse events destined for X clients and which had a
     * null Canvas field. We also set it in writegrabbedXevent() in
     * Xgrabs.c when mouse and keyboard events are grabbed without
     * being frozen.
     */
    if (e->corpus.event.client_data.type != xn_canvas_type) {
	assert(0);
	return FALSE;
    }
    scv = getref(&e->corpus.event.client_data);

    if (is_grabbed(dev_id)) {
	ecv = owner_event_grab_window(ee, e, dev_id);
	if (ecv.type == null_type)
		return FALSE;
    }

    if (ecv.type == null_type)
	ecv = getref(&e->corpus.event.canvas);
    xe->u.keyButtonPointer.time = TSTOMILLI(e->corpus.event.time);
    xe->u.keyButtonPointer.root = x_root_window(scv);
    assert(xcs_x(ecv));
    samescreen = (cs_screeninfo(scv) == cs_screeninfo(ecv)) ? 1 : 0;
    xe->u.keyButtonPointer.event = xcs_wid(ecv);
    if (samescreen)
	xe->u.keyButtonPointer.child = x_child_window(ecv, scv);
    else
	xe->u.keyButtonPointer.child = None;
#ifdef  OVERSCAN
    /* Stick in screen offset */
    xe->u.keyButtonPointer.rootX = (e->corpus.event.loc_x -
	canvas_get_x((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)) -
	canvas_get_screenposx((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));
    xe->u.keyButtonPointer.rootY = (e->corpus.event.loc_y -
	canvas_get_y((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)) -
	canvas_get_screenposy((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));
#else
    xe->u.keyButtonPointer.rootX = (e->corpus.event.loc_x -
    	canvas_get_x((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));
    xe->u.keyButtonPointer.rootY = (e->corpus.event.loc_y -
    	canvas_get_y((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));
#endif
    if (samescreen) {
	x_coords_from_NeWS(ee, e, ecv, &xe->u.keyButtonPointer.eventX,
	    &xe->u.keyButtonPointer.eventY);
    } else {
       xe->u.keyButtonPointer.eventX = 0;
       xe->u.keyButtonPointer.eventY = 0;
    }
    xe->u.keyButtonPointer.state = (KeyButMask) get_mod_mask(e);
    xe->u.keyButtonPointer.sameScreen = samescreen;
    return TRUE;
}

static enum error_type
keystroke_event(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register int    key = e->corpus.event.name.value.integer;
    register struct object *action = &e->corpus.event.action;
    register ClientPtr    client;

    if ((client = clients[ee->xcid]) == NullClient) {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (equal_object(action, &down_keyword))
	xe->u.u.type = KeyPress;
    else if (equal_object(action, &up_keyword))
	xe->u.u.type = KeyRelease;
    else {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = key;
    xe->u.u.sequenceNumber = client->sequence;
    if (!keyButtonPointer_fields(ee, e, xe, KBD_ID, getref(&e->corpus.event.canvas)))
	return no_error_code;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

static enum error_type
button_fields(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register struct object *action = &e->corpus.event.action;
    register ClientPtr    client;

    if ((client = clients[ee->xcid]) == NullClient) {
	ee->error_code = rangecheck_error_code;
	unblockinputqueue();
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    /*
     * note on implicit grabs - the grab happens after the down event 
     * is sent, and is released *after* the up event is send.  Note
     * that we don't even consider doing an implicit grab for a client
     * who is only interested in ButtonRelease
     */
    if (equal_object(action, &down_keyword)) {
	xe->u.u.type = ButtonPress;
    } else if (equal_object(action, &up_keyword)) {
	xe->u.u.type = ButtonRelease;
    } else {
	ee->error_code = rangecheck_error_code;
	unblockinputqueue();
	return rangecheck_error_code;
    }
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;
    if (!keyButtonPointer_fields(ee, e, xe, PTR_ID, NULLREF)) {
	unblockinputqueue();
	return no_error_code;
    }
    if (equal_object(action, &down_keyword))
	implicit_pointer_grab(ee, e);

    WriteEventsToClient(client, 1, xe);
    unblockinputqueue();
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
but1_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    xe->u.u.detail = PointerMap[1];
    return button_fields(ee, e, xe);
}

/*ARGSUSED*/
static enum error_type
but2_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    xe->u.u.detail = PointerMap[2];
    return button_fields(ee, e, xe);
}

/*ARGSUSED*/
static enum error_type
but3_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    xe->u.u.detail = PointerMap[3];
    return button_fields(ee, e, xe);
}

/*ARGSUSED*/
static enum error_type
exposure_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    register SHAPE dam, idam;
    REF cv;
    REF ecv;

    cv = getref(&e->corpus.event.canvas);
    if ((client = clients[ee->xcid]) == NullClient) {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = Expose;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    ecv = get_nearest_X11_window(cv);
    xe->u.expose.window = xcs_wid(ecv);

    /*
     * if this is a new damage event for this canvas,
     * copy in the shape and change the serial number
     */
    if (xcs_lastdamserial(cv) != e->corpus.event.serial) {
	if (!cs_hasdamagearea(cv))
	    return no_error_code;
	xcs_lastdamserial(cv) = e->corpus.event.serial;
	cs_destroyshape(xcs_lastdamarea(cv));
	dam = xcs_lastdamarea(cv) = cs_getdamagearea(cv);
	cs_cleardamagearea(cv);
    } else {
	dam = xcs_lastdamarea(cv);
    }

    Compress_Shape(dam);
    idam = cs_innerpart(dam, cv);
    Translate_Shape(idam, -xcs_borderwidth(cv), -xcs_borderwidth(cv));

    switch (Get_Shape(idam, SHAPE_SIZE)) {
	case 0:
	    break;
	case SHAPE_RECT_SIZE:
	    xe->u.expose.x = Get_Shape(idam, SHAPE_XMIN);
	    xe->u.expose.y = Get_Shape(idam, SHAPE_YMIN);
	    xe->u.expose.width = Get_Shape(idam, SHAPE_XMAX) - xe->u.expose.x;
	    xe->u.expose.height = Get_Shape(idam, SHAPE_YMAX) - xe->u.expose.y;
	    xe->u.expose.count = 0;
	    WriteEventsToClient(client, 1, xe);
	    break;
	default: /*SHAPE_NO_SIZE*/
	    {
		xRectangle pRect[MAX_RECTS_TO_SEND];
		int numrects = (int)Read_Shape(idam, pRect, MAX_RECTS_TO_SEND);
		if (numrects == 0)
		    numrects = 1;
		while (--numrects >= 0) {
		    assert (pRect[numrects].width > 0
			 && pRect[numrects].height > 0);

		    xe->u.expose.x = pRect[numrects].x;
		    xe->u.expose.y = pRect[numrects].y;
		    xe->u.expose.width = pRect[numrects].width;
		    xe->u.expose.height = pRect[numrects].height;
		    xe->u.expose.count = numrects;
		    WriteEventsToClient(client, 1, xe);
		}
	    }
	    break;
    }

    cs_destroyshape(idam);
    ((XNCANVAS)entity_addr(cv))->damage_in_q = 0;

    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
colormapnotify_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF ecv;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }   
    assert(client->clientXInitDone);

    xe->u.u.type = ColormapNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    ecv = get_nearest_X11_window(getref(&e->corpus.event.canvas));
    xe->u.colormap.window = xcs_wid(ecv);

    /* stuff in colormap id */
    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    xe->u.colormap.colormap = (CARD32) e->corpus.event.action.value.integer;

    if (e->corpus.event.client_data.type != integer_type)
	return typecheck_error_code;

    /* new */
    xe->u.colormap.new =
	(BOOL) (e->corpus.event.client_data.value.integer & 0x2);

    /* installed/uninstalle */
    xe->u.colormap.state =
	(BYTE) (e->corpus.event.client_data.value.integer & 0x1);

    /* spit out the event */
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}


#define Normal	0
#define Grab	1
#define Ungrab	2
#define WhileGrabbed  3


static enum error_type
enterleave_event(ee, e, xe, client, ecv)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
    register ClientPtr client;
    REF ecv;
{
    REF ocv;
    REF fcv;
    REF scv;
    int samescreen;

    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    /*
     * Get the "other" window from ClientData. We set it
     * in post_crossings() in nucleus/input.c when it generates
     * the exit or enter events. If this is a leave event then
     * "other" is the window we are going to. If this is an enter
     * event then "other" is the window we came from.
     */
    if (e->corpus.event.client_data.type != xn_canvas_type) {
	assert(0);
	return typecheck_error_code;
    }
    ocv = getref(&e->corpus.event.client_data);

    xe->u.u.sequenceNumber = client->sequence;
    xe->u.enterLeave.time = TSTOMILLI(e->corpus.event.time);

    /*
     * Figure out the root canvas of the final pointer position.
     */
    scv = cs_locatecanvasinglobalroot(e->corpus.event.loc_x,
	e->corpus.event.loc_y);
    assert(!cs_isglobalroot(scv));

    assert(xcs_x(ecv));
    samescreen = (cs_screeninfo(scv) == cs_screeninfo(ecv)) ? 1 : 0;

    /*
     * Root is the root window containing the final position
     * of the mouse as reported in the x and y coordinates. This
     * is true for both enter and leave events.
     */
    xe->u.enterLeave.root = x_root_window(scv);
    xe->u.enterLeave.event = xcs_wid(ecv);

    /*
     * If the "other" window is an inferior of the event
     * window then set child to be the ancestor of "other"
     * that is the direct child of the event window.
     */
    xe->u.enterLeave.child = x_child_window(ecv, ocv);

    xe->u.enterLeave.rootX = (e->corpus.event.loc_x -
    	canvas_get_x((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));
    xe->u.enterLeave.rootY = (e->corpus.event.loc_y -
    	canvas_get_y((RCANVAS) entity_addr(cs_screeninfo(scv)->canvases)));

    if (samescreen) {
        xe->u.enterLeave.flags |= ELFlagSameScreen;
	x_coords_from_NeWS(ee, e, ecv, &xe->u.enterLeave.eventX,
            &xe->u.enterLeave.eventY);
    } else {
        xe->u.enterLeave.flags &= ~ELFlagSameScreen;
	xe->u.enterLeave.eventX = 0;
	xe->u.enterLeave.eventY = 0;
    }

    xe->u.enterLeave.state = (KeyButMask) get_mod_mask(e);
    xe->u.u.detail = e->corpus.event.action.value.integer;

    /*
     * If the current input focus is the global root (PointerRoot)
     * then ELFlagFocus should always be set.
     */
    fcv = get_currentinputfocus();
    if (fcv.type == xn_canvas_type &&
	(cs_isglobalroot(fcv) || (xcs_x(fcv) && is_a_child_of(ecv, fcv))))
	xe->u.enterLeave.flags |= ELFlagFocus;
    else
	xe->u.enterLeave.flags &= ~ELFlagFocus;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}


/*ARGSUSED*/
static enum error_type
enter_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF ecv;
    enum error_type error = no_error_code;
    Mask mask;
    extern ActiveGrab pointer_grab;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    if (!xcs_x(e->corpus.event.canvas))
       return no_error_code;

    if (is_grabbed(PTR_ID)) {
	mask = (equal_ref(e->corpus.event.canvas, pointer_grab.grab->window))
		? pointer_grab.grab->eventMask
		: 0;
	if (pointer_grab.grab->ownerEvents)
	    mask |=
		x_window_client_mask(getref(&e->corpus.event.canvas), client);
    } else {
	mask = x_window_client_mask(getref(&e->corpus.event.canvas), client);
    }

    if (mask & EnterWindowMask) {
	xe->u.u.type = EnterNotify;
	if (e->corpus.event.synthetic)
	    xe->u.u.type |= SYNTHETIC_BIT;
	xe->u.u.sequenceNumber = client->sequence;
	xe->u.enterLeave.mode = Normal;

	ecv = is_grabbed(PTR_ID) ? owner_event_grab_window(ee, e, PTR_ID)
	    : getref(&e->corpus.event.canvas);
	if (ecv.type == xn_canvas_type)
	    error = enterleave_event(ee, e, xe, client, ecv);
    }
    if (mask & KeymapStateMask) {
	error = keymapnotify_handler(ee, e, xe);
	if (error != no_error_code)
	    return error;
    }
    return error;
}

/*ARGSUSED*/
static enum error_type
grabenter_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    enum error_type error = no_error_code;
    Mask mask;
    REF ecv;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    if (!xcs_x(e->corpus.event.canvas))
       return no_error_code;

    mask = x_window_client_mask(getref(&e->corpus.event.canvas), client);

    xe->u.u.type = EnterNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.enterLeave.mode = e->corpus.event.grab_event ? Grab : Ungrab;
    ecv = getref(&e->corpus.event.canvas);
    error = enterleave_event(ee, e, xe, client, ecv);

    if (mask & KeymapStateMask) {
	error = keymapnotify_handler(ee, e, xe);
	if (error != no_error_code)
	    return error;
    }
    return error;
}

/*ARGSUSED*/
static enum error_type
exit_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF ecv;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = LeaveNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.enterLeave.mode = Normal;

    ecv = is_grabbed(PTR_ID) ? owner_event_grab_window(ee, e, PTR_ID)
	    : getref(&e->corpus.event.canvas);
    if (ecv.type != xn_canvas_type)
	 return no_error_code;
    return enterleave_event(ee, e, xe, client, ecv);
}

/*ARGSUSED*/
static enum error_type
grabexit_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF ecv;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    xe->u.u.type = LeaveNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.enterLeave.mode = e->corpus.event.grab_event ? Grab : Ungrab;
    ecv = getref(&e->corpus.event.canvas);
    return enterleave_event(ee, e, xe, client, ecv);
}

static enum error_type
focus_notify(xe, ee, type, win, mode, detail)
    register xEvent *xe;
    struct execution_environment *ee;
    int              type, mode, detail;
    struct object    win;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient)
	return rangecheck_error_code;
    assert(client->clientXInitDone);
    xe->u.focus.mode = mode;
    xe->u.u.type = type;
    xe->u.u.detail = detail;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.focus.window = x_event_window(getref(&win));
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/

/* Sends FocusChange event of specified type and mode. 
 * Also sends a keymap notify event if necessary. 
 */

static enum error_type
generic_focus_handler(ee, e, xe, type, mode)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
    int type, mode;
{
    Mask mask;
    ClientPtr client;
    enum error_type error = no_error_code;

    if ((client = clients[ee->xcid]) == NullClient)
	return rangecheck_error_code;
    assert(client->clientXInitDone);

    if (!xcs_x(e->corpus.event.canvas))
       return no_error_code;

    if (e->corpus.event.synthetic)
	type |= SYNTHETIC_BIT;

    mask = x_window_client_mask(getref(&e->corpus.event.canvas), client);

    if (mask & FocusChangeMask)
	error = focus_notify(xe, ee, type,
			e->corpus.event.canvas, mode,
			e->corpus.event.action.value.integer);

    if ((type == FocusIn) && (mask & KeymapStateMask)) {
	error = keymapnotify_handler(ee, e, xe);
	if (error != no_error_code)
	    return error;
    }

    return error;
}

/*ARGSUSED*/
static enum error_type
acceptfocus_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    int type, mode;
    enum error_type error = no_error_code;

    type = FocusIn;
    mode = e->corpus.event.grab_event ? WhileGrabbed : Normal;

    error = generic_focus_handler(ee, e, xe, type, mode);
    return error;
}

/*ARGSUSED*/
static enum error_type
grabfocus_in_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    enum error_type error = no_error_code;
    int type, mode;

    type = FocusIn;
    mode = e->corpus.event.grab_event ? Grab : Ungrab;

    error = generic_focus_handler(ee, e, xe, type, mode);
    return error;
}

/*ARGSUSED*/
static enum error_type
losefocus_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    int type, mode;
    enum error_type error = no_error_code;

    type = FocusOut;
    mode = e->corpus.event.grab_event ? WhileGrabbed : Normal;

    error = generic_focus_handler(ee, e, xe, type, mode);
    return error;
}

/*ARGSUSED*/
static enum error_type
grabfocus_out_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    int type, mode;
    enum error_type error = no_error_code;

    type = FocusOut;
    mode = e->corpus.event.grab_event ? Grab : Ungrab;

    error = generic_focus_handler(ee, e, xe, type, mode);
    return error;
}

/*ARGSUSED*/
static enum error_type
motion_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    XInterest *inter;
    REF		cv;
    Mask	eventmask;
    Mask	buttons;
    extern ActiveGrab pointer_grab;
    int 	button_selected;

#    define BUTTONMASKS ( \
	Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask )


    if ((client = clients[ee->xcid]) == NullClient) {
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    inter = (XInterest *) entity_addr(e->corpus.event.inter);
    cv = getref(&e->corpus.event.canvas);
    buttons = ((Mask) get_mod_mask(e) & BUTTONMASKS);

    /* see if we really want this one */
    /*
     * if its grabbed, we defintely want it, otherwise we need to look
     * around to see if we care.
     */
    if (!is_grabbed(PTR_ID))	{
	assert(!inter->suppress);
	/*
	 * find this client to see if it wants button motion
	 */
	eventmask = x_window_client_mask(cv, client);

	/* see if we're interested in button motion and if corresponding button is down */
	button_selected = (buttons && (eventmask & ButtonMotionMask)) 
			  || (buttons & eventmask);
	
	/* if we're not interested in pointermotion or buttonmotion we're done */
	if (!((eventmask & PointerMotionMask) 
	      || (eventmask & PointerMotionHintMask) 
	      || button_selected ))
	    return no_error_code;
    } else {
	if (pointer_grab.grab->ownerEvents) {
	    cv = owner_event_grab_window(ee, e, PTR_ID);
	    if (is_ref_zero(cv))
		return no_error_code;
	    eventmask = x_window_client_mask(cv, client);
	    if (equal_ref(cv, pointer_grab.grab->window))
		eventmask |= pointer_grab.grab->eventMask;
	} else {
	    eventmask = pointer_grab.grab->eventMask;
	    cv = pointer_grab.grab->window;
	}
        button_selected = (buttons && (eventmask & ButtonMotionMask)) || (buttons & eventmask);
    }
    
    /* to handle PointerMotionHintMask case when no buttons are down */
    if (!button_selected && !(eventmask & PointerMotionMask))
      return no_error_code;

    /* send the event */
    xe->u.u.type = MotionNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    /* if PointerMotionHintMask is set then send only one hint event */
    if ((eventmask & PointerMotionHintMask)) {
	if ((XNCANVAS) entity_addr(cv) == motionHintCanvas) {
	     return no_error_code;
	}
	motionHintCanvas = (XNCANVAS) entity_addr(cv);
	xe->u.u.detail = NotifyHint;
    } else {
	xe->u.u.detail = NotifyNormal;
    }
    if (!keyButtonPointer_fields(ee, e, xe, PTR_ID, NULLREF))
	return no_error_code;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
map_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = MapNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.mapNotify.event =
	x_event_window(getref(&e->corpus.event.canvas));
    xe->u.mapNotify.window = xcs_wid(window);
    xe->u.mapNotify.override = xcs_override(window);
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
unmap_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type
    ||  e->corpus.event.client_data.type != boolean_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = UnmapNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.unmapNotify.event =
	x_event_window(getref(&e->corpus.event.canvas)) ;
    xe->u.unmapNotify.window = xcs_wid(window);
    xe->u.unmapNotify.fromConfigure =
	e->corpus.event.client_data.value.boolean;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
gravity_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = GravityNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.gravity.event =
	x_event_window(getref(&e->corpus.event.canvas));
    xe->u.gravity.window = xcs_wid(window);
    x_canvas_origin(window, &xe->u.gravity.x, &xe->u.gravity.y);
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
resize_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    if (e->corpus.event.client_data.type != integer_type)
	return typecheck_error_code;

    xe->u.u.type = ResizeRequest;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.resizeRequest.window =
	x_event_window(getref(&e->corpus.event.canvas));
    xe->u.resizeRequest.width = e->corpus.event.action.value.integer;
    xe->u.resizeRequest.height = e->corpus.event.client_data.value.integer;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
configure_request_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    struct object *found;
    DICT *dict;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != dictionary_type)
	return typecheck_error_code;
    dict = dict_of(e->corpus.event.action);
    xe->u.u.type = ConfigureRequest;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    if (found =
	FindObjectInDict(get_cache(configure_window_object), dict))
	xe->u.configureRequest.window = found->value.integer;
    else
	return invalidaccess_error_code;

    if (found =
	FindObjectInDict(get_cache(configure_sibling_object), dict))
	xe->u.configureRequest.sibling = found->value.integer;
    else
	return invalidaccess_error_code;

    if (found =
	FindObjectInDict(get_cache(configure_detail_object), dict))
	xe->u.u.detail = found->value.integer;
    else
	return invalidaccess_error_code;

    if (found = FindObjectInDict(get_cache(configure_x_object), dict)) {
	integer_val(found, xe->u.configureRequest.x);
    } else
	return invalidaccess_error_code;
    if (found = FindObjectInDict(get_cache(configure_y_object), dict)) {
	integer_val(found, xe->u.configureRequest.y); 
    } else
	return invalidaccess_error_code;
    if (found =
	FindObjectInDict(get_cache(configure_width_object), dict)) {
	integer_val(found, xe->u.configureRequest.width);
    } else
	return invalidaccess_error_code;
    if (found =
	FindObjectInDict(get_cache(configure_height_object), dict)) {
	integer_val(found, xe->u.configureRequest.height);
    } else
	return invalidaccess_error_code;
    if (found =
	FindObjectInDict(get_cache(configure_border_object), dict)) {
	integer_val(found, xe->u.configureRequest.borderWidth); 
    } else
	return invalidaccess_error_code;
    if (found =
	FindObjectInDict(get_cache(configure_mask_object), dict)) {
	integer_val(found, xe->u.configureRequest.valueMask);
    } else
	return invalidaccess_error_code;

    xe->u.configureRequest.parent =
	x_event_window(getref(&e->corpus.event.canvas));
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
circulate_request_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = CirculateRequest;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    xe->u.circulate.window = e->corpus.event.action.value.integer;
    if (e->corpus.event.client_data.type != boolean_type)
	return typecheck_error_code;
    xe->u.circulate.place =
	e->corpus.event.client_data.value.boolean ? PlaceOnTop : PlaceOnBottom;
    xe->u.circulate.parent =
	x_event_window(getref(&e->corpus.event.canvas));
    /*
     * a quote from Xproto.h to certify correctness of the following
     * obscure statement:
     * The event field in the circulate record is really the parent when
     * this is used as a CirculateRequrest instead of a CirculateNotify
     */
    xe->u.circulate.event = xe->u.circulate.parent;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
map_request_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = MapRequest;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    xe->u.mapRequest.window = e->corpus.event.action.value.integer;
    xe->u.mapRequest.parent =
	x_event_window(getref(&e->corpus.event.canvas));
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
reparent_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;
    REF x_tmp;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = ReparentNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.reparent.event =
	x_event_window(getref(&e->corpus.event.canvas));
    xe->u.reparent.window = xcs_wid(window);
    x_tmp = get_nearest_X11_parent(window);
    xe->u.reparent.parent = xcs_wid(x_tmp);
    xe->u.reparent.override = xcs_override(window);
    x_canvas_origin(window,
		    &xe->u.reparent.x, &xe->u.reparent.y);
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
subcreate_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;
    REF x_tmp;

    if ((client = clients[ee->xcid]) == NullClient)
	return rangecheck_error_code;
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = CreateNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    x_tmp = get_nearest_X11_parent(window);
    xe->u.createNotify.parent = xcs_wid(x_tmp);
    xe->u.createNotify.window = xcs_wid(window);
    x_canvas_origin(window,
		    &xe->u.createNotify.x, &xe->u.createNotify.y);
    xe->u.createNotify.width = cs_width(window) - 2 * xcs_borderwidth(window);
    xe->u.createNotify.height = cs_height(window) - 2 * xcs_borderwidth(window);
    xe->u.createNotify.borderWidth = xcs_borderwidth(window);
    xe->u.createNotify.override = xcs_override(window);
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}


/*ARGSUSED*/
static enum error_type
destroy_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;

    if ((client = clients[ee->xcid]) == NullClient)
	return rangecheck_error_code;
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
        return typecheck_error_code;
    if (e->corpus.event.client_data.type != xn_canvas_type)
        return typecheck_error_code;

    window = getref(&e->corpus.event.action);
    xe->u.u.type = DestroyNotify;
    if (e->corpus.event.synthetic)
        xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.destroyNotify.event =
	x_event_window(getref(&e->corpus.event.client_data));
    xe->u.destroyNotify.window = xcs_wid(window);
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}



/*ARGSUSED*/
static enum error_type
configure_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    /*
     * REMIND
     * DeliverEvents should be modified to put a dict in
     * the ConfigureNotify action instead of a canvas;
     * For now, allow both forms.
     */
    if (e->corpus.event.action.type == xn_canvas_type) {
    	REF window, sibling;

	window = getref(&e->corpus.event.action);
	sibling = cs_canvasbelow(window);
	xe->u.configureNotify.aboveSibling = !is_ref_zero(sibling)
	    ? xcs_wid(sibling)
	    : None;
	x_canvas_origin(window,
		    &xe->u.configureNotify.x, &xe->u.configureNotify.y);
	xe->u.configureNotify.width =
	    cs_width(window) - 2*xcs_borderwidth(window);
	xe->u.configureNotify.height =
	    cs_height(window) - 2*xcs_borderwidth(window);
	xe->u.configureNotify.borderWidth = xcs_borderwidth(window);
	xe->u.configureNotify.override = xcs_override(window);

    } else if (e->corpus.event.action.type == dictionary_type) {
	DICT *dict;

	/*
	 * A ConfigureNotify event should have a dict in the action,
	 * specifying all the contents of the X event, rather than
	 * depending on writeXevent to fill in the details, to avoid
	 * potential race conditions.  However, it's better to risk
	 * a race than barf if everything isn't there.
	 * The fields are:
	 *	X, Y, Width, Height, Border: obvious
	 *	Window:		id of window being configured
	 *	Sibling:	id of window below Window, or null
	 *	Mask:		boolean indicating override-redirect
	 */

	dict = dict_of(e->corpus.event.action);
	integer_val(FindObjectInDict(get_cache(configure_window_object), dict),
	xe->u.configureNotify.window);
	integer_val(FindObjectInDict(get_cache(configure_sibling_object), dict),
	xe->u.configureNotify.aboveSibling);
	integer_val(FindObjectInDict(get_cache(configure_x_object), dict),
	xe->u.configureNotify.x);
	integer_val(FindObjectInDict(get_cache(configure_y_object), dict),
	xe->u.configureNotify.y);
	integer_val(FindObjectInDict(get_cache(configure_width_object), dict),
	xe->u.configureNotify.width);
	integer_val(FindObjectInDict(get_cache(configure_height_object), dict),
	xe->u.configureNotify.height);
	integer_val(FindObjectInDict(get_cache(configure_border_object), dict),
	xe->u.configureNotify.borderWidth);
	integer_val(FindObjectInDict(get_cache(configure_mask_object), dict),
	xe->u.configureNotify.override);
    }
    xe->u.u.type = ConfigureNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.configureNotify.event =
	x_event_window(getref(&e->corpus.event.canvas));
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
circulate_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF window;
    REF x_tmp;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.action.type != xn_canvas_type)
	return typecheck_error_code;
    window = getref(&e->corpus.event.action);
    xe->u.u.type = CirculateNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.detail = 0;
    xe->u.u.sequenceNumber = client->sequence;
    xe->u.circulate.event =
	x_event_window(getref(&e->corpus.event.canvas));
    xe->u.circulate.window = xcs_wid(window);
    x_tmp = get_nearest_X11_parent(window);
    xe->u.circulate.parent = xcs_wid(x_tmp);
    xe->u.circulate.place = is_ref_zero(cs_prev(window))
	? PlaceOnBottom
	: PlaceOnTop;
    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
client_message_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    struct object *filter;
    xEvent tmp_xe;
    REF cv;

    if ((client = clients[ee->xcid]) == NullClient) {
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    if (e->corpus.event.client_data.type != integer_type) {
	return typecheck_error_code;
    }
    filter = &e->corpus.event.client_data;
    if (filter->type != integer_type)
	return typecheck_error_code;
    cv = getref(&e->corpus.event.canvas);
    assert(cv.type == xn_canvas_type);
    if ((!filter->value.integer && client == xcs_client(cv))
    ||  (filter->value.integer & x_window_client_mask(cv, client))) {
	struct object *message = &e->corpus.event.action;

	if (!is_string_type(message->type))
	    return typecheck_error_code;
	xe = (xEvent *) corpus_of(*message)->corpus.string.chars;
        /*
         * KeymapNotify events do not have sequence numbers. Mask out
         * synthetic bit and check for a KeymapNotify event.
         */
        if ( ( xe->u.u.type & SYNTHETIC_BIT_MASK ) != KeymapNotify )
            xe->u.u.sequenceNumber = client->sequence;
	xe->u.u.type |= SYNTHETIC_BIT;
	WriteEventsToClient(client, 1, xe);
    }
    return no_error_code;
}

void
build_keymap(map)
    char *map;
{
    register struct object *objects, *limit;
    extern REF current_keystate;
    register int key;

    memset(map, 0, 32 * sizeof(char));
    if (raw_keyboard) {
        objects = corpus_of(current_keystate)->corpus.array.objects;
        limit = objects + 
		corpus_of(current_keystate)->corpus.array.size;
        while (objects < limit) {
            key = objects->value.integer - DEVIDKBD + 7;
            map[key / 8] |= (1 << (key % 8));
            objects++;
        }
	if (last_action == down) {
            key = last_name.value.integer - DEVIDKBD + 7;
            map[key / 8] |= (1 << (key % 8));
	}
    }
}

/* ARGSUSED */
static enum error_type
keymapnotify_handler(ee, e, xe)
    register struct execution_environment *ee;
    struct corpus *e;
    xEvent *xe;
{
    xKeymapEvent ke;
    register ClientPtr client;

    client = clients[ee->xcid];

    /* these two lines must be in this order */
    build_keymap((char *)&ke);
    ke.type = KeymapNotify;
    if (e->corpus.event.synthetic)
	ke.type |= SYNTHETIC_BIT;

    WriteEventsToClient(client, 1, ke);
    return no_error_code;
}


/*
 * /Name		/SelectionClear
 * /Action		Rank
 * /Canvas		Owner
 * /ClientData		Timestamp
 */
/*ARGSUSED*/
static enum error_type
selectionclear_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    register TimeStamp time;
    Atom atom;
    enum error_type err;

    err = ValidateTimeObj(&e->corpus.event.client_data, TRUE);
    if (err != no_error_code)
	return err;
    if ((client = clients[ee->xcid]) == NullClient)
        return rangecheck_error_code;
    assert(client->clientXInitDone);
    xe->u.u.type = SelectionClear;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    if (e->corpus.event.canvas.type != xn_canvas_type
      || !xcs_x(e->corpus.event.canvas))
	return typecheck_error_code;
    xe->u.selectionClear.window = xcs_wid(e->corpus.event.canvas);
    time = TimeObjToTimeStamp(&e->corpus.event.client_data);
    xe->u.selectionClear.time = TSTOMILLI(time);

    if (e->corpus.event.action.type != integer_type)
        return typecheck_error_code;
    atom = e->corpus.event.action.value.integer;
    if (atom != None)
    	xe->u.selectionClear.atom = atom;
    else 
	return rangecheck_error_code;

    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*
 * /Name		/SelectionNotify
 * /Action		Rank
 * /Canvas		Requestor
 * /ClientData		[ timestamp property target ]
 */
/*ARGSUSED*/
static enum error_type
selectionnotify_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    register struct corpus *cd;
    register struct object *val;
    register TimeStamp time;
    enum error_type err;

    if ((client = clients[ee->xcid]) == NullClient)
        return rangecheck_error_code;
    assert(client->clientXInitDone);
    xe->u.u.type = SelectionNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    if ((!is_array_type(e->corpus.event.client_data.type))
      || (cd = corpus_of(e->corpus.event.client_data)) == (struct corpus *) 0
      || cd->corpus.array.size != 3)
	return typecheck_error_code;

    if (!(val = cd->corpus.array.objects))
	return undefined_error_code;

    if((err = ValidateTimeObj(&val[0], TRUE)) != no_error_code)
	return err;

    if ((val[1].type != integer_type && val[1].type != null_type && val[1].type != name_type)
      || (val[2].type != integer_type && val[2].type != name_type))
	return typecheck_error_code;

    time = TimeObjToTimeStamp(&val[0]);
    xe->u.selectionNotify.time = TSTOMILLI(time);

    if (val[1].type == name_type) {
       struct name_data *kwd;
       kwd = (struct name_data *) entity_addr(val[1]);
       xe->u.selectionNotify.property = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
       xe->u.selectionNotify.property = val[1].value.integer;

    if (val[2].type == name_type) {
       struct name_data *kwd; 
       kwd = (struct name_data *) entity_addr(val[2]); 
       xe->u.selectionNotify.target = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
       xe->u.selectionNotify.target = val[2].value.integer;

    if (e->corpus.event.action.type != integer_type && e->corpus.event.action.type != name_type)
	return typecheck_error_code;
    if (e->corpus.event.action.type == name_type) {
       struct name_data *kwd;
       kwd = (struct name_data *) entity_addr(e->corpus.event.action);
       xe->u.selectionNotify.selection = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
       xe->u.selectionNotify.selection = e->corpus.event.action.value.integer;

    if (e->corpus.event.canvas.type != xn_canvas_type
      || !xcs_x(e->corpus.event.canvas))
	return typecheck_error_code;
    xe->u.selectionNotify.requestor = xcs_wid(e->corpus.event.canvas);

    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*
 * /Name		/SelectionRequest
 * /Action		Rank
 * /Canvas		Owner
 * /ClientData		[ timestamp requestor property target ]
 */
/*ARGSUSED*/
static enum error_type
selectionrequest_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    register struct corpus *cd;
    register struct object *val;
    TimeStamp time;
    enum error_type err;

    if ((client = clients[ee->xcid]) == NullClient)
        return rangecheck_error_code;
    assert(client->clientXInitDone);
    xe->u.u.type = SelectionRequest;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    if ((!is_array_type(e->corpus.event.client_data.type))
      || (cd = corpus_of(e->corpus.event.client_data)) == (struct corpus *) 0
      || cd->corpus.array.size != 4)
	return typecheck_error_code;

    if (!(val = cd->corpus.array.objects))
	return undefined_error_code;

    err = ValidateTimeObj(&val[0], TRUE);
    if (err != no_error_code)
	return err;

    if (val[1].type != xn_canvas_type
      || (val[2].type != integer_type && val[2].type != null_type && val[2].type != name_type)
      || (val[3].type != integer_type && val[3].type != name_type))
        return typecheck_error_code;

    time = TimeObjToTimeStamp(&val[0]);
    xe->u.selectionRequest.time = TSTOMILLI(time);

    if (!xcs_x(val[1]))
	return typecheck_error_code;
    xe->u.selectionRequest.requestor = xcs_wid(val[1]);

    if (val[2].type == name_type) {
       struct name_data *kwd;
       kwd = (struct name_data *) entity_addr(val[2]);
       xe->u.selectionRequest.property = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
        xe->u.selectionRequest.property = val[2].value.integer;

    if (val[3].type == name_type) {
       struct name_data *kwd;
       kwd = (struct name_data *) entity_addr(val[3]);
       xe->u.selectionRequest.target = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
       xe->u.selectionRequest.target = val[3].value.integer;

    if (e->corpus.event.action.type != integer_type && e->corpus.event.action.type != name_type)
	return typecheck_error_code;

    if (e->corpus.event.action.type == name_type) {
       struct name_data *kwd;
       kwd = (struct name_data *) entity_addr(e->corpus.event.action);
       xe->u.selectionRequest.selection = MakeAtom(kwd->name, kwd->namelen, TRUE);
    } else
       xe->u.selectionRequest.selection = e->corpus.event.action.value.integer;

    if (!xcs_x(e->corpus.event.canvas))
	return typecheck_error_code;
    xe->u.selectionRequest.owner = xcs_wid(e->corpus.event.canvas);

    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}


/*ARGSUSED*/
static enum error_type
propertynotify_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF cv;
    struct object *kwd;

    cv = getref(&e->corpus.event.canvas);
    if ((client = clients[ee->xcid]) == NullClient) {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = PropertyNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    xe->u.property.window = x_event_window(cv);

    if (e->corpus.event.action.type != integer_type)
	return typecheck_error_code;
    xe->u.property.atom = e->corpus.event.action.value.integer;

    kwd = &e->corpus.event.client_data;
    if (kwd->type != name_type)
	return typecheck_error_code;
    if (equal_object(kwd, &get_cache(deleted_keyword)))
	xe->u.property.state = PropertyDelete;
    else if (equal_object(kwd, &get_cache(newvalue_keyword)))
	xe->u.property.state = PropertyNewValue;
    else
	return rangecheck_error_code;

    xe->u.property.time = TSTOMILLI(e->corpus.event.time);

    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}

/*ARGSUSED*/
static enum error_type
visibility_handler(ee, e, xe)
    struct execution_environment *ee;
    struct corpus *e;
    register xEvent *xe;
{
    register ClientPtr client;
    REF cv;
    extern struct object obscured_keywords[];
    int state;

    cv = getref(&e->corpus.event.canvas);
    if ((client = clients[ee->xcid]) == NullClient) {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }
    assert(client->clientXInitDone);
    xe->u.u.type = VisibilityNotify;
    if (e->corpus.event.synthetic)
	xe->u.u.type |= SYNTHETIC_BIT;
    xe->u.u.sequenceNumber = client->sequence;

    xe->u.visibility.window = !is_ref_zero(cv) ? xcs_wid(cv) : 0;
    xe->u.visibility.state = 3;
    for (state = 0; state < 3; state++) {
	if (equal_object(&obscured_keywords[state], &e->corpus.event.action)) {
	    xe->u.visibility.state = state;
	    break;
	}
    }
    if (xe->u.visibility.state == 3) {
	ee->error_code = rangecheck_error_code;
	return rangecheck_error_code;
    }

    WriteEventsToClient(client, 1, xe);
    return no_error_code;
}


/*ARGSUSED*/
static enum error_type
reply_handler(ee, e, xe)
    register struct execution_environment *ee;
    register struct corpus *e;
    xEvent *xe;
{
    register ClientPtr client;

    if ((client = clients[ee->xcid]) == NullClient) {
        ee->error_code = rangecheck_error_code;
        return rangecheck_error_code;
    }
    assert(client->clientXInitDone);

    if (e->corpus.event.action.type != obptr_type
	|| e->corpus.event.client_data.type != integer_type) {
        ee->error_code = typecheck_error_code;
        return typecheck_error_code;
    }

    if (e->corpus.event.synthetic) {
	ee->error_code = invalidaccess_error_code;
	return invalidaccess_error_code;
    }

    WriteReplyToClient(client, 
        (int) e->corpus.event.client_data.value.integer,
        (unsigned char *) e->corpus.event.action.value.obptr);

    pfree(e->corpus.event.action.value.obptr);
    clear_object(&e->corpus.event.action);
    return no_error_code;
}
