#ident "@(#)Xevents.c	24.30 92/01/27 LIBX11SERVER SMI"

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
 * X11 stubs.
 * Routines for dealing with X events from the interpreter side.
 *
 * XEventSuppressForWindow, XEventSelectForWindow get called from
 * X requests that change window attributes in place of
 * EventSuppressForWindow and EventSelectForWindow, respectively.
 *
 * x_send_client_message constructs and sends a ClientMessage.
 *
 * DeliverEvents takes an xEvent that is not necessarily entirely
 * filled in, and constructs the NeWS event from which the input agent
 * will reconstruct the xEvent.
 *
 * MaySendEvent takes an xEvent that is not necessarily entirely
 * filled in, and decides whether to send it at all; if it decides to send it,
 * it proceeds the same way as DeliverEvents, but for different event types.
 *
 * AddClientMessageInt adds a client message interest to the X window
 *
 */

/*
 * X interest set processing
 *
 * X events and propagation masks are handled specially for efficiency.
 * The events are grouped such that a single interest can be expressed with
 * many /Name or /Action fields to use the exeutable-match features of
 * interest matching.  The groups are designed so that there is no
 * possibility of a mis-match -- the /Name & /Actions values are mutually 
 * exclusive.
 * This file contains all the C code to add and subtract entries from 
 * the executable-match interests.  Xinterests.ps and the #defines below
 * contain the groupings.  Xinterests.ps also contains arrays of 
 * { keyword, executable array } pairs.  These arrays are arranged so that the
 * major index is the event.  Each valid array element is then a 2-d array
 * containing the /Name and /Action fields for that interest.  In all
 * cases only one of the /Name & /Action are non-null (because of the
 * mutex requirement).  The /Name or /Action is also an array of
 * 1 or more {keyword, executable array} pairs which are placed in the
 * interest.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <ctype.h>
#include <sys/errno.h>

#include <palloc/palloc.h>
#include <nucleus/account.h>

#include <X11/X.h>
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/windowstr.h>
#undef NEED_EVENTS

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/psio.h>
#include <X11server/X11.h>
#include <X11server/cache.h>
#include <X11server/dixstruct.h>
#include <X11server/xcsmacros.h>
#include <X11server/input.h>

static struct object    XEventTemplates_obj[LASTEvent];
static struct object	 XSubEventTemplates_obj[LASTEvent];

extern enum error_type event_copy();
extern char *NameForAtom();

extern Mask x_window_client_mask();
extern ActiveGrab keyboard_grab, pointer_grab;
extern XNCANVAS motionHintCanvas;
extern REF keyboard_focus;

extern int OtherClientGone();

static MatchMask namemasks[32];
static MatchMask actionmasks[32];
static unsigned char syncmasks[32];

static MatchMask clientmessage;


/*
 * X interest sets
 */

#define	NOOP_SET	(NoEventMask | OwnerGrabButtonMask)
#define	BUTTON_SET	(ButtonPressMask | ButtonReleaseMask)
#define	MOTION_SET	(PointerMotionMask |	\
			 PointerMotionHintMask | \
			 Button1MotionMask |	\
			 Button2MotionMask |	\
			 Button3MotionMask |	\
			 Button4MotionMask |	\
			 Button5MotionMask |	\
			 ButtonMotionMask)
#define	NORMAL_SET	(EnterWindowMask | LeaveWindowMask | 		\
			 KeymapStateMask | ExposureMask | 		\
			 MOTION_SET | 					\
			 StructureNotifyMask |				\
			 VisibilityChangeMask | ResizeRedirectMask |	\
			 SubstructureNotifyMask | 			\
			 SubstructureRedirectMask | 			\
			 FocusChangeMask | PropertyChangeMask |		\
			 ColormapChangeMask)

/* propagation masks */
#define	BUTTONPROP_SET	(BUTTON_SET)
#define	MOTIONPROP_SET	(MOTION_SET)

/* combinations of all valid mask bits */
#define	SET_MEMBER	(BUTTON_SET | NORMAL_SET | NOOP_SET)
#define	PROP_SET	(BUTTONPROP_SET | MOTIONPROP_SET)


void
insert_new_Xinterest(ev, cv, rebuild_tree)
    XInterest *ev;
    REF cv;
    int rebuild_tree;
{
    XNCANVAS cvent;
    register EvConsCell **il, *newcell;

    assert(cv.type == xn_canvas_type);
    cvent = (XNCANVAS) entity_addr(cv);

    il = &cvent->postInterest;
    while (*il) {
	if ((*il)->interest->type == event_type) {
	    struct corpus *inter;
	    inter = (struct corpus *)(*il)->interest;
	    if ((inter->corpus.event.priority < ev->priority)
		|| (inter->corpus.event.priority == ev->priority
		    && inter->corpus.event.is_exclusive
		    	<= ev->is_exclusive))
		break;
	} else {
	    XInterest *inter;
	    inter = (XInterest *)(*il)->interest;
	    assert(inter->type == x_interest_type);
	    if ((inter->priority < ev->priority)
		|| (inter->priority == ev->priority
		    && inter->is_exclusive
		    	<= ev->is_exclusive))
		break;
	}
	il = &(*il)->next;
    }

    newcell = (EvConsCell *) palloc(ev->process->private_pool,
		sizeof(EvConsCell));
    MA_create(interpreter_family, event_cons_cell, sizeof(EvConsCell));
    newcell->next = *il;
    *il = newcell;
    newcell->interest = (ENTITY *)ev;
    newcell->serial = 0;

    if (rebuild_tree)
        buildCanvasMasks(cv, TRUE, ev);
}


static int EventGenerated;

void
resetEventGenerated()
{
    EventGenerated = 0;
}

int
eventGenerated()
{
    return EventGenerated;
}

void
enqueueX11Event(event, collapse_motion)
    REF             event;
    int             collapse_motion;
{
    EventGenerated++;
    enqueueEvent(event, collapse_motion);
    return;
}



int
WriteReplyToClientViaEvent(client, action_size, action)
    ClientPtr client;
    unsigned int action_size;
    unsigned char *action;
{
    struct object evt;
    struct corpus *ev;
    struct execution_environment *ia;
    void *d;

    if (client == serverClient) /* can serverClient express interest? */
        return -1;

    ia = (struct execution_environment *) entity_addr(client->input_agent);
    createevent(&evt);
    ev = corpus_of(getref(&evt));
    if (!ev) {
        return -1;
    }
    set_access(&evt, readonly_access);
    ev->corpus.event.name = reply_keyword;

    d = (void *) palloc(X_client_pool, action_size);
    if (!d) {
	object_decref(&evt);
	return -1;
    }
    xnewscopy(d, action, action_size);
    ev->corpus.event.action.type = obptr_type;
    ev->corpus.event.action.value.obptr = d;
    set_integer_object(&ev->corpus.event.client_data, action_size);
    assign_ref(ev->corpus.event.process, ia);
    incref(ev->corpus.event.process);
    ev->corpus.event.time = currentTime;
    enqueueX11Event(getref(&evt), FALSE);
    return action_size;
}



int
DeliverEvents(pWin, xE, count, otherParent)
    REF pWin, 			/* references to canvases */
		 otherParent;
    register xEvent *xE;
    int count;
{
    struct object evt, subevt;
    struct corpus *ev, *subev;
    struct object name;

    if (!count)
	return 0;

    switch (xE->u.u.type) {
#ifdef DEBUG
    case GraphicsExpose:
    case ColormapNotify:
    case UnmapNotify:
    case NoExpose:
	assert(0);
	return 0;
#endif
    case MapNotify:
    case CirculateNotify:
    case ReparentNotify:
    case ConfigureNotify:
	if (is_ref_zero(pWin))
	    return 0;

	/*
	 * need to send 2 events; one to pWin, one to pWin.parent
	 */
	name = XEventTemplates_obj[xE->u.u.type];

	/*
	 * first the event to pWin
	 */
	if (cv_interested_in(pWin, &name)) {

	    createevent(&evt);
	    if (!(ev = corpus_of(getref(&evt))))
		return 0;
	    ev->corpus.event.name = name;
	    ev->corpus.event.time = currentTime;
 
           /*
            * A ConfigureNotify event should have a dict in the action,
            * specifying all the contents of the X event, rather than
            * depending on writeXevent to fill in the details, to avoid
            * potential race conditions.  However, it's better to risk
            * a race than barf if everything isn't there.
            * The fields are:
            *      X, Y, Width, Height, Border: obvious
            *      Window:          id of window being configured
            *      Sibling:         id of window below Window, or null
            *      Mask:            boolean indicating override-redirect
            *
            * This is a sample of what needs to be done to avoid race
            * conditions in other types of events, that assign a canvas
            * ref to the event action field instead of a dict.
            */

            if (xE->u.u.type == ConfigureNotify) {
        	DICT *dict;
        	struct object obt;
	        int usecanvas = 0;

        	if (dict = (DICT *)new_composite(NO_POOL,
		    &ev->corpus.event.action, dictionary_type,
		    20, (char *)NULL)) {
        	    set_integer_object(&obt, xE->u.configureNotify.window);
        	    if (define_object_in_dictionary(
                	get_cache(configure_window_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.aboveSibling);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_sibling_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.x);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_x_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.y);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_y_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.width);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_width_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.height);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_height_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.borderWidth);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_border_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
        	    set_integer_object(&obt, xE->u.configureNotify.override);
        	    if (!usecanvas && define_object_in_dictionary(
                	get_cache(configure_mask_object), obt,
			dict, (ENTITY *)0) != no_error_code)
			usecanvas = 1;
		    if (!usecanvas)
        	        dict->access = readonly_access;
        	} else {
 	    	    set_object_from_ref(&ev->corpus.event.action, pWin);
	    	    object_incref(&ev->corpus.event.action);
		}
		if (usecanvas) {
		    object_decref(&ev->corpus.event.action);
 	    	    set_object_from_ref(&ev->corpus.event.action, pWin);
	    	    object_incref(&ev->corpus.event.action);
		}
	    } else {
 	    	set_object_from_ref(&ev->corpus.event.action, pWin);
	    	object_incref(&ev->corpus.event.action);
	    }

	    set_object_from_ref(&ev->corpus.event.canvas, pWin);
	    incref(pWin);
	    enqueueX11Event(getref(&evt), FALSE);
	}

	/*
	 * now send the Sub event to the parent of pWin
	 */
	name = XSubEventTemplates_obj[xE->u.u.type];
	if (cv_interested_in(cs_parent(pWin), &name)) {

	    createevent(&subevt);
	    if (!(subev = corpus_of(getref(&subevt))))
		return 0;
	    subev->corpus.event.name = name;
	    subev->corpus.event.time = currentTime;

            if (xE->u.u.type == ConfigureNotify) {
                DICT *dict;
                struct object obt;
                int usecanvas = 0;

                if (dict = (DICT *)new_composite(NO_POOL,
                    &subev->corpus.event.action, dictionary_type,
		    20, (char *)NULL)) {
		    set_integer_object(&obt, xE->u.configureNotify.window);
                    if (define_object_in_dictionary(
                        get_cache(configure_window_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.aboveSibling);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_sibling_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.x);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_x_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.y);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_y_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.width);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_width_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.height);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_height_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.borderWidth);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_border_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    set_integer_object(&obt, xE->u.configureNotify.override);
                    if (!usecanvas && define_object_in_dictionary(
                        get_cache(configure_mask_object), obt,
                        dict, (ENTITY *)0) != no_error_code)
                        usecanvas = 1;
                    if (!usecanvas)
                        dict->access = readonly_access;
                } else {
                    set_object_from_ref(&subev->corpus.event.action, pWin);
                    object_incref(&subev->corpus.event.action);
                }
                if (usecanvas) {
                    object_decref(&subev->corpus.event.action);
                    set_object_from_ref(&subev->corpus.event.action, pWin);
                    object_incref(&subev->corpus.event.action);
                }
            } else {
                set_object_from_ref(&subev->corpus.event.action, pWin);
                object_incref(&subev->corpus.event.action);
            }

	    set_object_from_ref(&subev->corpus.event.canvas, cs_parent(pWin));
	    incref(cs_parent(pWin));
	    enqueueX11Event(getref(&subevt), FALSE);
	}

	if (xE->u.u.type == ReparentNotify && !is_ref_zero(otherParent)) {
	    if (cv_interested_in(otherParent, &name)) {

		createevent(&subevt);
		if (subev = corpus_of(getref(&subevt))) {
		    subev->corpus.event.name = name;
		    subev->corpus.event.time = currentTime;
		    set_object_from_ref(&subev->corpus.event.action, pWin);
		    object_incref(&subev->corpus.event.action);
		    set_object_from_ref(&subev->corpus.event.canvas,
			otherParent);
		    incref(otherParent);
		    enqueueX11Event(getref(&subevt), FALSE);
		}
	    }
	}
	break;

    case DestroyNotify: {
	/*
	 * Event:
	 *	Name: /DestroyNotify
	 *	Action: canvas being destroyed
	 *	Canvas: null
	 *	ClientData: event window (canvas or parent)
	 *	Process: client interested in /DestroyNotify
	 *	Time: currenttime
	 */
	xev_handle_stuff *evh;
	
	if (is_ref_zero(pWin))
	    return 0;
	
	name = XEventTemplates_obj[xE->u.u.type];

	/*
	 * First check to see if the window being destroyed is
	 * interested in StructureNotify
	 */
	evh = xcs_xevh(pWin);
	while (evh) {
	    if (evh->eventMask & StructureNotifyMask) {
		createevent(&evt);
		if (!(ev = corpus_of(getref(&evt))))
		    return 0;
		ev->corpus.event.name = name;
		set_object_from_ref(&ev->corpus.event.action, pWin);
		incref(pWin);
		set_object_from_ref(&ev->corpus.event.client_data, pWin);
		incref(ev->corpus.event.client_data);
		ev->corpus.event.time = currentTime;
		ev->corpus.event.process = evh->client->input_agent;
		incref(ev->corpus.event.process);
		enqueueX11Event(getref(&evt), FALSE);
	    }
	    evh = evh->next;
	}

	/*
	 * Now see if its parent is interested in SubstructureNotify
	 */
	evh = xcs_xevh(cs_parent(pWin));
	while (evh) {
	    if (evh->eventMask & SubstructureNotifyMask) {
		createevent(&evt);
		if (!(ev = corpus_of(getref(&evt))))
		    return 0;
		ev->corpus.event.name = name;
		set_object_from_ref(&ev->corpus.event.action, pWin);
		incref(pWin);
		set_object_from_ref(&ev->corpus.event.client_data,
			cs_parent(pWin));
		incref(ev->corpus.event.client_data);
		ev->corpus.event.time = currentTime;
		ev->corpus.event.process = evh->client->input_agent;
		incref(ev->corpus.event.process);
		enqueueX11Event(getref(&evt), FALSE);
	    }
	    evh = evh->next;
	}
	} break;


    /*
     * don't send a CreateNotify to the window, just to the
     * parent
     */
    case CreateNotify:
	if (is_ref_zero(pWin))
	    return 0;
	name = XSubEventTemplates_obj[xE->u.u.type];
	if (cv_interested_in(cs_parent(pWin), &name)) {

	    createevent(&evt);
	    if (!(ev = corpus_of(getref(&evt))))
		return 0;
	    ev->corpus.event.name = name;
	    ev->corpus.event.time = currentTime;
 	    set_object_from_ref(&ev->corpus.event.action, pWin);
	    object_incref(&ev->corpus.event.action);
	    set_object_from_ref(&ev->corpus.event.canvas, cs_parent(pWin));
	    incref(cs_parent(pWin));
	    enqueueX11Event(getref(&evt), FALSE);
	}
	break;

    case PropertyNotify: {
	/*
	 * name = /PropertyNotify
	 * action = atom
	 * canvas = pWin
	 * clientdata = state
	 * time = currentTime
	 */

	if (is_ref_zero(pWin))
	    return 0;

	name = XEventTemplates_obj[xE->u.u.type];
	if (cv_interested_in(pWin, &name)) {
	    createevent(&evt);
	    if (!(ev = corpus_of(getref(&evt))))
		return 0;
	    /* Name */
	    ev->corpus.event.name = name;
	    /* Action */
	    set_integer_object(&ev->corpus.event.action, xE->u.property.atom);
	    /* Canvas */
	    set_object_from_ref(&ev->corpus.event.canvas, pWin);
	    incref(pWin);
	    /* ClientData */
	    if (xE->u.property.state == PropertyNewValue) {
		ev->corpus.event.client_data = newvalue_keyword;
	    } else {
		ev->corpus.event.client_data = deleted_keyword;
	    }
	    /* Time */
	    ev->corpus.event.time = currentTime;

	    enqueueX11Event(getref(&evt), FALSE);
	}
	break;
    }
    default:
	return 0;
    }
    return 1;
}


int
MaySendEvent(pWin, xE, mask, notme)
    REF    pWin;		/* references a canvas */
    register xEvent *xE;
    Mask mask;
    ClientPtr notme;
{
    register ENTITY *cvent = entity_addr(pWin);
    register struct corpus 	*ev;
    register struct execution_environment *ia, *redir;
    struct object		 evt;
    struct object name;

    if (mask & (SubstructureRedirectMask|ResizeRedirectMask)) {
	struct object *ptmp;

	/* get name of redirect process */
	switch (mask) {
	case SubstructureRedirectMask:
	    name = substruct_redirect_object;
	    break;
	case ResizeRedirectMask:
	    name = resize_redirect_object;
	    break;
	default:
	    return 0;	/* should never happen. */
	}
	/* get redirect process from instance_dict */
	if (!instancedict_of(cvent)
	  || (!(ptmp = FindObjectInDict(name, instancedict_of(cvent))))
	  || (ptmp->type != process_type))
	    return 0;
	redir = (struct execution_environment *) entity_addr(getref(ptmp));
	/* if redirect process has died, unset mask */
	if (redir->process_state == zombie_process) {
	    DeleteObjectFromDict(name, instancedict_of(cvent));

	    switch(mask) {
	    case SubstructureRedirectMask:
	      enqueueSubstructureRedirectEvent(cvent, FALSE);
	      break;
	    case ResizeRedirectMask:
	      enqueueResizeRedirectEvent(cvent, FALSE);
	      break;
	    }
	    return 0;
	}
    }
    if (!notme)
	return 0;
    ia = current_process;
    if (redir == ia)
	return 0;

    name = XEventTemplates_obj[xE->u.u.type];
    if (!cv_interested_in(pWin, &name))
	return 0;

    createevent(&evt);
    if (!(ev = corpus_of(evt)))
	return 0;
    ev->corpus.event.name = name;
    ev->corpus.event.time = currentTime;
    set_object_from_ref(&ev->corpus.event.canvas, pWin);
    incref(pWin);

    switch (xE->u.u.type) {
    case ResizeRequest: {
	set_integer_object(&ev->corpus.event.action,
		xE->u.resizeRequest.width);
	set_integer_object(&ev->corpus.event.client_data,
		xE->u.resizeRequest.height);
	break;
    }
    case MapRequest:
	set_integer_object(&ev->corpus.event.action, xE->u.mapRequest.window);
	break;
    case ConfigureRequest: {
	DICT *dict;
	struct object obt;

	dict = (DICT *) new_composite(NO_POOL, &ev->corpus.event.action,
			     dictionary_type, 20, (char *)NULL);
	if (!dict) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.window);
	if (define_object_in_dictionary(
		get_cache(configure_window_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.sibling);
	if (define_object_in_dictionary(
		get_cache(configure_sibling_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.u.detail);
	if (define_object_in_dictionary(
		get_cache(configure_detail_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.x);
	if (define_object_in_dictionary(
		get_cache(configure_x_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.y);
	if (define_object_in_dictionary(
		get_cache(configure_y_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.width);
	if (define_object_in_dictionary(
		get_cache(configure_width_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.height);
	if (define_object_in_dictionary(
		get_cache(configure_height_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.borderWidth);
	if (define_object_in_dictionary(
		get_cache(configure_border_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
	set_integer_object(&obt, xE->u.configureRequest.valueMask);
	if (define_object_in_dictionary(
		get_cache(configure_mask_object), obt, dict, (ENTITY *)0) 
		!= no_error_code) {
	    object_decref(&evt);
	    return 0;
	}
        dict->access = readonly_access;
	break;
    }
    case CirculateRequest: {
	set_integer_object(&ev->corpus.event.action,
		xE->u.circulate.window);
	set_boolean_object(&ev->corpus.event.client_data,
		xE->u.circulate.place == PlaceOnTop ? fracti(1) : 0);
	break;
    }
    default:
	object_decref(&evt);
	return 0;
    }
    enqueueX11Event(getref(&evt), FALSE);
    return 1;
}

#define CantBeFiltered NoEventMask
int
x_send_client_message(cv, event_mask, to_focus, client_message)
    REF		  cv;
    Mask event_mask;
    Bool 	  to_focus;
    unsigned char *client_message;
{
    struct object evt;
    struct corpus *ev;
    REF owner;
    struct corpus *c;

    if ( event_mask ) {
	/*
	 * If this canvas is not an X canvas, or if no X client
	 * has a matching event mask, then check the NeWS event mask.
	 */
	if ( !xcs_x(cv) || !(xcs_allmask(cv) & event_mask)) {
	    DICT *idict;
	    struct object *maskval;
	    struct object maskname;
	    maskname = get_cache(evmaskname_object);
	    /*
	     * If the /Eventmask key of the instance dictionary
	     * does not match event_mask, then return 0.  This indicates
	     * that no one on this canvas is interested in this event.
	     */
	    if ( !(idict = instancedict_of(entity_addr(cv))) ||
		 !(maskval = FindObjectInDict(maskname, idict)) ||
		 (maskval->type != integer_type) ||
		 !(maskval->value.integer & event_mask)
	       )
		   return 0;
	}
	zero_ref(owner);
    } else {
        XNCANVAS xcv;

	xcv = (XNCANVAS)entity_addr(cv);
	if (xcs_x(cv) && xcs_client(cv) && !xcv->from_newXcanvas)
	    owner = xcs_client(cv)->input_agent;
	else
	    zero_ref(owner);
    }
    createevent(&evt);
    ev = corpus_of(getref(&evt));
    if (!ev) {
	return 0;
    }
    /* Name: /ClientMessage */
    ev->corpus.event.name = get_cache(messagename_object);

    /* Action: X event */
    c = new_composite(NO_POOL, &ev->corpus.event.action, string_type,
		sizeof(xEvent), (char *)client_message);
    set_access((REF *)(&ev->corpus.event.action), readonly_access);

    /* ClientData: event_mask */
    set_integer_object(&ev->corpus.event.client_data, event_mask);

    /* Canvas: target */
    set_object_from_ref(&ev->corpus.event.canvas, cv);
    incref(cv);

    /* Process: owner (may be null) */
    ev->corpus.event.process = owner;
    incref(ev->corpus.event.process);

    ev->corpus.event.time = currentTime;
    ev->corpus.event.synthetic = TRUE;
    enqueueX11Event(getref(&evt), FALSE);
    return 1;
}

int
AddClientMessageInt(client, pWin)
    ClientPtr	client;
    REF		pWin;		/* references a canvas */
{
    XInterest *in;
    REF inref;
    xev_handle_stuff *xevh;
    extern DICT *namematch_dict;


    inref = pnew(NO_POOL, x_interest_type, 0);
    in = (XInterest *) entity_addr(inref);

    in->nameMask = clientmessage;
    M_SET(OTHER, &in->actionMask);
    in->process = (struct execution_environment *)
		entity_addr(client->input_agent);

    insert_new_Xinterest(in, pWin, TRUE);

    xevh = xcs_xevh(pWin);
    while (xevh && xevh->client != client)
        xevh = xevh->next;
    assert(xevh);
    xevh->asyncinterest = in;
    incref(inref);

    return Success;
}

/*
 * express interest in a standard X event for the given canvas.
 *
 * this does all the work; handling the special cases for exclusive-interest
 * events, and actually expressing the interest through the server's
 * event mechanism.
 */
int
XEventSelectForWindow(cv, client, Xinterests)
    REF		cv;
    ClientPtr 	client;
    Mask 	Xinterests;
{
    int		rc;
    Mask	oldmask;
    Mask	changed;
    Mask	interest_bit;
    int		bit_index;
    xev_handle_stuff *xevh;
    MatchMask	aname, aaction, sname, saction;
    int sync;
    XInterest *in;

    /* handle exclusive interest processing */
    rc = EventSelectForWindow(cv, client, Xinterests, &xevh, &oldmask);
    if (rc != Success)
	return rc;

    changed = Xinterests;

    /*
     * always default to clientmessage
     */
    aname = clientmessage;
    M_SET(OTHER, &aaction);
    M_ZEROALL(&sname);
    M_ZEROALL(&saction);
    sync = 0;

    /*
     * serverClient can't express interest
     * note that this isn't an assert because we use this routine to
     * clean out the root window(s) event masks at init time
     */
    if (client == serverClient)
	return Success;

    for (bit_index = 0; changed; bit_index++) {
	interest_bit = 1 << bit_index;

	/* bounds check - catch people using ~0 for event mask */
	if (!(interest_bit & SET_MEMBER)) {
	    changed &= ~interest_bit;
	    continue;
	}
	
	if (changed & interest_bit) {
	    if (syncmasks[bit_index]) {
		sync = 1;
		M_BITOR(&sname, &sname, &namemasks[bit_index])
		M_BITOR(&saction, &saction, &actionmasks[bit_index])
	    } else {
		M_BITOR(&aname, &aname, &namemasks[bit_index])
		M_BITOR(&aaction, &aaction, &actionmasks[bit_index])
	    }
	    changed &= ~interest_bit;
	} else {
	    continue;
	}

	/*
	 * Handle special cases that require more work.
	 */
	oldmask &= ~interest_bit;	/* clear the bit */
	if (interest_bit & Xinterests)	{
	    rc = x_express_set_interest(interest_bit, client, cv, FALSE);
	} else {
	    /*
	     * the 'oldmask' being passed in keeps track of what we used
	     * to be interested in (and hence have an interest ptr to.)
	     * x_revoke_set_interest() takes care of wiping this ptr when
	     * there's noone else interested in anything in the set, so
	     * we need to be sure its not killed too soon.
	     *
	     * we don't want to remove the set when there's more events in the
	     * set to be cleared, and we don't want to remove it if a previous
	     * one has added to the set.
	     *
	     * this could be cleaner if it didn't kill the interest if a future
	     * (in this pass) bit would restore the set.
	     */
	    rc = x_revoke_set_interest(interest_bit, client,
					cv, FALSE, oldmask | Xinterests);
	}
	if (rc != Success) {
	    break;
	}
    }

    /*
     * We are *always* going to have a asyncinterest due to the need
     * for an interest in /ClientMessage
     */
    assert(xevh->asyncinterest);
    xevh->asyncinterest->nameMask = aname;
    xevh->asyncinterest->actionMask = aaction;
    buildCanvasMasks(cv, FALSE, xevh->asyncinterest);

    if (sync) {
	if (!xevh->syncinterest) {
	    REF inref;
	    inref = pnew(NO_POOL, x_interest_type, 0);
	    in = (XInterest *) entity_addr(inref);
	    in->process = (struct execution_environment *)
		entity_addr(client->input_agent);
	    in->nameMask = sname;
	    in->actionMask = saction;
	    in->sync = TRUE;
	    in->is_exclusive = TRUE;
	    insert_new_Xinterest(in, cv, TRUE);
	    xevh->syncinterest = in;
	    incref(inref);
	} else {
	    xevh->syncinterest->nameMask = sname;
	    xevh->syncinterest->actionMask = saction;
	    buildCanvasMasks(cv, FALSE, xevh->syncinterest);
	}
    } else if (xevh->syncinterest) {
	REF xin;
	remove_old_interest(xevh->syncinterest, cv, TRUE);
	assign_ref(xin, xevh->syncinterest);
	decref(xin); decref(xin);
	xevh->syncinterest = 0;
    }

    if ((Xinterests & ExposureMask) && cs_hasdamagearea(cv))
	really_enqueueDamageEvent(entity_addr(cv));

    return rc;
}

/*
 * x_express_set_interest() & x_revoke_set_interest() handle standard
 * X event interests.
 *
 * the interst is either added to an existing interest or a new
 * interest is created for it.  the interests are grouped so they
 * can share an executable-match interest without Name/Action collisions
 */

/*
 * express interest for the canvas for this client.  the 'prop' flag
 * tells if this is an event we're supressing propagation on.
 */

static int
x_express_set_interest(bit, client, cv, prop)
    Mask		bit;
    ClientPtr		client;
    REF			cv;
    Bool		prop;
{
    struct object	tmp;
    DICT		*iadict;
    struct execution_environment	*ia;

    if (bit & NOOP_SET)
	return Success;
    ia = (struct execution_environment *) entity_addr(client->input_agent);
    if (!ia || (ia->dstack_userdict >= ia->dstack_ptr))
	return BadImplementation;
    iadict = dict_of(ia->dstack_userdict->dict);

    /*
     * handle all the special cases
     */
    switch (bit)	{
    case	VisibilityChangeMask:
	cs_setvisinterest(cv);
	break;
    /* save a handle to the process so we can catch these events */
    case	SubstructureRedirectMask:
	set_typed_entity_object(&tmp, process_type, (ENTITY *) ia);
	object_incref(&tmp);
	define_object_in_dictionary(substruct_redirect_object, tmp,
	    magicdict_table[(int) xn_canvas_type], entity_addr(cv));
	enqueueSubstructureRedirectEvent(entity_addr(cv), TRUE);
	break;
    /* save a handle to the process so we can catch these events */
    case	ResizeRedirectMask:
	set_typed_entity_object(&tmp, process_type, (ENTITY *) ia);
	object_incref(&tmp);
	define_object_in_dictionary(resize_redirect_object, tmp,
	    magicdict_table[(int) xn_canvas_type], entity_addr(cv));
	enqueueResizeRedirectEvent(entity_addr(cv), TRUE);
	break;
    default:	/* many have no special action */
	break;
    }

    return Success;
}


/*
 * revokes an interest.  see x_express_set_interest() for more details.
 *
 * 'oldmask' contains the windows interest mask before this event
 * was removed, and is used to determine if the interest itself can be 
 * removed as well as the value.
 */
static int
x_revoke_set_interest(bit, client, cv, prop, oldmask)
    Mask		bit;
    ClientPtr		client;
    REF			cv;
    Bool		prop;
    Mask		oldmask;
{
    struct object	tmp;
    DICT		*iadict;
    struct execution_environment *ia;

    if (bit & NOOP_SET)
	return Success;
    /*
     * get the dictionaries 
     */
    ia = (struct execution_environment *) entity_addr(client->input_agent);
    if (!ia || (ia->dstack_userdict >= ia->dstack_ptr))
	return BadImplementation;
    iadict = dict_of(ia->dstack_userdict->dict);

    /*
     * special cases
     */
    switch (bit)	{
    case	SubstructureRedirectMask:
	clear_object(&tmp);
	define_object_in_dictionary(substruct_redirect_object, tmp,
	    magicdict_table[(int) xn_canvas_type], entity_addr(cv));
	enqueueSubstructureRedirectEvent(entity_addr(cv), FALSE);
	break;
    case	ResizeRedirectMask:
	clear_object(&tmp);
	define_object_in_dictionary(resize_redirect_object, tmp,
	    magicdict_table[(int) xn_canvas_type], entity_addr(cv));
	enqueueResizeRedirectEvent(entity_addr(cv), FALSE);
	break;
    case	VisibilityChangeMask:
	cs_clrvisinterest(cv);
	break;
    default:
	break;
    }

    return Success;
}

/*
 * removes *all* the interest accessors from the canvas
 *
 * called from DeleteWindowFromAnyEvents().
 *
 * Check for a null client pointer to see if we've been
 * through here before - this path is taken multiple times
 * during destruction processing.
 */

void
destroy_x_interests(cv)
    REF	cv;
{
    xev_handle_stuff	*xevh;
    XWindowStuff	*winstuff;

#ifdef XINPUT
    RemoveExtInterestList(cv);
    DeviceDestroyGrab(cv);
#endif XINPUT
    winstuff = xcs_x(cv);

    while (winstuff->xevh) {
	/*
	 * if this is our struct, we have no resource assoc. with it
	 */
	if (winstuff->xevh->client == winstuff->client) {
	    REF xin;
	    xevh = winstuff->xevh;
	    winstuff->xevh = xevh->next;
	    if (xevh->syncinterest) {
	        remove_old_interest(xevh->syncinterest, cv, TRUE);
	        assign_ref(xin, xevh->syncinterest);
	        decref(xin); decref(xin);
	    }
	    remove_old_interest(xevh->asyncinterest, cv, TRUE);
	    assign_ref(xin, xevh->asyncinterest);
	    decref(xin); decref(xin);
	    pfree(xevh);
            MA_adjust(interpreter_family, x_client,
                0 - sizeof(xev_handle_stuff));
	} else {
	    FreeResource(winstuff->xevh->resource, RT_NONE);
	}
    }
    if (winstuff->suppressinterest) {
	REF xin;
	remove_old_interest(winstuff->suppressinterest, cv, TRUE);
	assign_ref(xin, winstuff->suppressinterest);
	decref(xin); decref(xin);
	winstuff->suppressinterest = (XInterest *) 0;
    }

    /*
     * We know this window is on its way through destruction.
     * We will cycle through here more than once before the
     * windows are completely destroyed.  Somewhere in between
     * the client data will be freed.  So null this client 
     * pointer.  That way, when we cycle through here again, 
     * we won't try to use client data that's no longer there.
     */
    winstuff->client = NULL;
}


/*
 * Gets called in response to the CWDontPropagate window attribute.
 * CWDontPropagate > CWEventMask.  Therefore it will always be called
 * after XEventSelectForWindow.
 */
int
XEventSuppressForWindow(cv, client, XdontPropagate)
    REF	  cv;			/* references a canvas */
    ClientPtr client;
    Mask 	  XdontPropagate;
{
    int 	rc;
    Mask 	changed, oldmask;
    Mask 	dontpropagate_bit;
    int 	bit_index;
    XWindowStuff *xw;
    MatchMask	name, action;

    rc = EventSuppressForWindow(cv, client, XdontPropagate, &oldmask);
    if (rc != Success)
	return rc;

    if (client == serverClient)
	return Success;

    rc = FALSE;
    M_ZEROALL(&name);
    M_ZEROALL(&action);

    changed = XdontPropagate;

    while (changed && (bit_index = ffs(changed))) {
	dontpropagate_bit = 1 << (--bit_index);
	assert(dontpropagate_bit & changed);

	/* bounds check - bounce anything we con't supress propagation on */
	if (!(dontpropagate_bit & PROP_SET)) {
	    changed &= ~dontpropagate_bit;
	    continue;
	} else {
	    rc = TRUE;
	    M_BITOR(&name, &name, &namemasks[bit_index]);
	    M_BITOR(&action, &action, &actionmasks[bit_index]);
	    changed &= ~dontpropagate_bit;
	}
    }

    xw = xcs_x(cv);
    if (rc) {
	if (!xw->suppressinterest) {
            REF inref;
            XInterest *in;
            inref = pnew(NO_POOL, x_interest_type, 0);
            in = (XInterest *) entity_addr(inref);
            in->is_exclusive = TRUE;
            in->process = (struct execution_environment *)
                entity_addr(xw->client->input_agent);
	    in->nameMask = name;
	    in->actionMask = action;
	    in->priority = -1;
	    in->suppress = TRUE;
            insert_new_Xinterest(in, cv, FALSE);
            xw->suppressinterest = in;
	    incref(inref);
	} else {
	    xw->suppressinterest->nameMask = name;
	    xw->suppressinterest->actionMask = action;
	    buildCanvasMasks(cv, FALSE, xw->suppressinterest);
	}
    } else if (xw->suppressinterest) {
	REF xin;
	remove_old_interest(xw->suppressinterest, cv, TRUE);
	assign_ref(xin, xw->suppressinterest);
	decref(xin); decref(xin);
	xw->suppressinterest = (XInterest *) 0;
    }

    return Success;
}


void
DeleteWindowFromAnyEvents(pWin, freeResources)
    REF           	pWin;
    Bool                freeResources;
{
    /* Deactivate any grabs performed on this window, before making any
        input focus changes. */

    if (pointer_grab.grabbed &&
	(equal_ref(pointer_grab.grab->window, pWin) ||
	equal_ref(pointer_grab.grab->confineTo, pWin))) {
        deactivate_grab(PTR_ID, lastEventTime);
    }

    /* Deactivating a keyboard grab should cause focus events. */

    if (keyboard_grab.grabbed && equal_ref(keyboard_grab.grab->window, pWin)) {
        deactivate_grab(KBD_ID, lastEventTime);
    }

    /*
     * REMINDJDN
     * R4 has a check for root window here. This seems impossible
     * but maybe it's related to server reset which we don't do.
     */
    assert(!cs_isroot(pWin));

    if (equal_ref(pWin, keyboard_focus))
	focus_invalid(pWin);

    if (motionHintCanvas == (XNCANVAS) entity_addr(pWin))
        motionHintCanvas = (XNCANVAS) 0;

    if (freeResources)
    {
	/*
	 * These can safely be called more than once in
	 * case we get called here more than once with
	 * the same window and freeResources == TRUE.
	 */
	destroy_x_interests(pWin);
	cleanup_passivegrabs(pWin);
    }
}


void
enqueue_gfxexpose(cv, request, count)
    REF  cv;
    int	 request, count;
{
    register ClientPtr client;
    register SHAPE dam;
    register int        i;
    REF gc;
    xEvent xe;
    long	backpixel;
    unsigned short	bw = 0;
    int	ret;
    xRectangle	pRect[MAX_RECTS_TO_SEND];
    CONTEXT	ctx;
    GRAPHICS_CONTEXT	gcont;
    COLOR	color;

    client = clients[current_process->xcid];
    assert(client != NullClient);

    if (!client->clientXInitDone)
	return;

    xe.u.u.type = GraphicsExpose;
    xe.u.u.detail = 0;
    xe.u.u.sequenceNumber = client->sequence;
    xe.u.graphicsExposure.drawable = x_event_window(cv);
    gc = GetScratchGC(cs_visual_depth(cv), cs_screeninfo(cv));
    xe.u.graphicsExposure.majorEvent = (BYTE) request;
    xe.u.graphicsExposure.minorEvent = (CARD16) 0;

    xcs_setdrawableonly(gc, gcont, ctx, cv);
    xcs_validate_and_drop(cv, gcont);

    if (xcs_type(cv) == DRAWABLE_WINDOW)
	bw = xcs_borderwidth(cv);

    for (i = count - 1; i >= 0; i--) {

        dam = cs_getgraphicsdamagearea(cv);
	/* ignore any empty shapes that slip through */
	if (Get_Shape(dam, SHAPE_EMPTY))
	    goto noop;

        /* fill with our backmap if we have one */
        if (xcs_type(cv) == DRAWABLE_WINDOW
	 && xcs_backgroundstate(cv) != None) {
                if (xcs_backgroundstate(cv) == BackgroundPixmap) {
                        cs_setfillstyle(gc, CTX_FILL_TEXTURED);
                        cs_setfillcanvas(gc, xcs_backmap(cv));
                }
                /* if we're to use the parent's map, chase back to find it */
                else if (xcs_backgroundstate(cv) ==  ParentRelative) {
                        REF      cv2;

                        cv2 = cs_parent(cv);
                        /* get the parent map */
                        while (xcs_backgroundstate(cv2) == ParentRelative) {
                            cv2 = cs_parent(cv2);
			}
			if (xcs_backgroundstate(cv2) == None)
				goto nopaint;
			if (xcs_backgroundstate(cv2) == BackgroundPixel) {
				backpixel = xcs_backpixel(cv2);
				goto use_backpixel;
			}
                        cs_setfillstyle(gc, CTX_FILL_TEXTURED);
                        cs_setfillcanvas(gc, xcs_backmap(cv2));
                }
                /* else use the pixel value */
                else {
			backpixel = xcs_backpixel(cv);
use_backpixel:
			cs_setfillstyle(gc, CTX_FILL_SOLID);
			Set_Context(ctx, CTX_COLOR, 
				Color_Index(&color, backpixel));
		}
		xcs_rendershape(cv, ctx, dam);
        }

nopaint:
	/* translate damage by borderwidth */
	if (bw)
	    Translate_Shape(dam, -bw, -bw);

	ret = (int) Read_Shape(dam, pRect, MAX_RECTS_TO_SEND);
	if (ret == 0)
	    ret = 1;	/* didn't fit in the data area, use bbox */

	while (--ret >= 0)	{
	    /* fill in the geometry */
	    xe.u.graphicsExposure.x = pRect[ret].x;
	    xe.u.graphicsExposure.y = pRect[ret].y;
	    xe.u.graphicsExposure.width = pRect[ret].width;
	    xe.u.graphicsExposure.height = pRect[ret].height;

	    /* set the count */
	    xe.u.graphicsExposure.count = ret;

	    /* spit out the event */
	    WriteEventsToClient(client, 1, &xe);
	}

noop:
	/* destroy the copy */
        cs_destroyshape(dam);
        /* clear the damage */
        cs_cleargraphicsdamagearea(cv);
    }
    /* clean up */
    FreeScratchGC(gc);
}

void
enqueue_gfxNoexpose(cv, request)
    REF cv;			/* references a canvas */
    int	request;
{
    register ClientPtr client;
    xEvent xe;

    client = clients[current_process->xcid];
    assert(client != NullClient);
    if (!client->clientXInitDone)
	return;

    xe.u.u.type = NoExpose;
    xe.u.u.detail = 0;
    xe.u.u.sequenceNumber = client->sequence;
    xe.u.noExposure.drawable = x_event_window(cv);
    xe.u.noExposure.majorEvent = (BYTE) request;
    xe.u.noExposure.minorEvent = (CARD16) 0;
    WriteEventsToClient(client, 1, &xe);
}

/*
 * do some one shot init work
 */
init_x_events()
{
    extern DICT *namematch_dict;

    XEventTemplates_obj[GraphicsExpose] = new_name_from_str("GraphicsExpose");
    XEventTemplates_obj[NoExpose] = new_name_from_str("NoExpose");
    XEventTemplates_obj[CreateNotify] = new_name_from_str("CreateNotify");
    XEventTemplates_obj[DestroyNotify] = new_name_from_str("DestroyNotify");
    XEventTemplates_obj[MapNotify] = new_name_from_str("MapNotify");
    XEventTemplates_obj[MapRequest] = new_name_from_str("MapRequest");
    XEventTemplates_obj[ReparentNotify] = new_name_from_str("ReparentNotify");
    XEventTemplates_obj[ConfigureNotify] = new_name_from_str("ConfigureNotify");
    XEventTemplates_obj[ConfigureRequest] = new_name_from_str("ConfigureRequest");
    XEventTemplates_obj[ResizeRequest] = new_name_from_str("ResizeRequest");
    XEventTemplates_obj[CirculateNotify] = new_name_from_str("CirculateNotify");
    XEventTemplates_obj[CirculateRequest] = new_name_from_str("CirculateRequest");
    XEventTemplates_obj[PropertyNotify] = new_name_from_str("PropertyNotify");

    XSubEventTemplates_obj[CreateNotify] = new_name_from_str("SubCreateNotify");
    XSubEventTemplates_obj[MapNotify] = new_name_from_str("SubMapNotify");
    XSubEventTemplates_obj[ReparentNotify] = new_name_from_str("SubReparentNotify");
    XSubEventTemplates_obj[ConfigureNotify] =new_name_from_str("SubConfigureNotify");
    XSubEventTemplates_obj[CirculateNotify] = new_name_from_str("SubCirculateNotify");

    add_match_bit(&messagename_object, namematch_dict, &clientmessage);

    init_x_templates(namemasks, actionmasks, syncmasks);
}
