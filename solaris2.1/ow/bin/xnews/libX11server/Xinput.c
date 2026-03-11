#ident "@(#)Xinput.c	24.12 92/02/26 LIBX11SERVER SMI"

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
 * Xinput.c
 *	Implements routines by which the X interpreter executes
 *	PostScript and deals with events.  X_handleeventq deals
 *	with any events that the interpreter may receive.  ExecuteDoIt
 *	executes any PostScript object on behalf of the X interpreter.
 *	deliverXkbdevent_prim routes keyboard events according
 *	to the X11 focus model.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <X11server/cache.h>
#include <X11/X.h>
#include <X11server/windowstr.h>
#include <X11server/dixstruct.h>

static struct object focus_interest;
struct execution_environment *global_system_event_mgr;

extern enum error_type run_recursed_process();

extern int X11_handshake();
extern int X11_exec();

/*
 * Pull events of of the processes eventq.  If the event has an
 * executable match, execute it.  If it doesn't, pass it to writeXevent.
 *
 * Returns TRUE if there was an error
 */
int
X_handleeventq(ee)
    struct execution_environment *ee;
{
    register struct corpus *e;
    REF evt;
    register struct execution_stack *es;
    register enum error_type err;
    struct object   runnable_match;

    assert(estack_p == X11_exec);

    if (ee->error_code != no_error_code)
	return TRUE;

    e = corpus_of(ee->eq_head);
    while (e != NULL) {
	evt = ee->eq_head;
        if (ee->eq_tail == e) {
	    zero_ref(ee->eq_head);
	    ee->eq_tail = NULL;
        } else {
	    ee->eq_head = e->corpus.event.next;
        }

        assert(e->type == event_type);
        assert(!e->corpus.event.is_interest);

        if (e->corpus.event.runnable_match.type == null_type) {
	    err = writeXevent(ee, e);
	    if (err != no_error_code)
		return TRUE;
	    decref(evt);
        } else {
	    /*
	     * push event onto processes operand stack
	     */
	    if (ee->ostack_ptr + 1 > ee->ostack_limit && grow_ostack(ee, 1)) {
		ee->error_code = stackoverflow_error_code;
		return TRUE;
	    }
	    set_object_from_ref(ee->ostack_ptr, evt);
            ee->ostack_ptr++;

            assert(estack_p == X11_exec);

            blockinputqueue(time_10secs);    /* ten seconds */
	    runnable_match = e->corpus.event.runnable_match;
            clear_object(&e->corpus.event.runnable_match);
            err = run_recursed_process(ee, &runnable_match);
            unblockinputqueue();

            if (err != no_error_code) {
                ee->error_code = err;
                return TRUE;
            }

            object_decref(&runnable_match);
            assert(estack_p == X11_exec);
	}

	e = corpus_of(ee->eq_head);
    }

    return FALSE;
}

/*
 * Execute a piece of PostScript.  Returns true if the execution generated
 * no errors.
 */
int
ExecuteDoIt(ee, exobj)
    register struct execution_environment *ee;
    register struct object *exobj;
{
    register enum error_type err;
    err = run_recursed_process(ee, exobj);

    if (err != no_error_code) {
       ee->error_code = 0;
       return FALSE;
    }

    return TRUE;
}


REF
get_currentinputfocus()
{
    register REF *obj;
    extern REF keyboard_focus;

    obj = &keyboard_focus;

    switch (obj->type) {
        case null_type:
            return NULLREF;
        case name_type:              /* ReDistribute */
            return global_root();
        case xn_canvas_type:
            return *obj;
        default:
            assert(obj->type != xn_canvas_type);
            return NULLREF;
    }
}


static void
tangleXfocusinterest(ev, prechild)
    struct corpus *ev;
    int prechild;
{
    if (!ev->corpus.event.is_interest) {
	ev->corpus.event.pre_child = prechild;
	tangle_event(global_system_event_mgr, ev);
    } else if (ev->corpus.event.pre_child != prechild) {
	/* untangle_event(ev); */
	remove_old_interest(ev, global_root(), FALSE);
	ev->corpus.event.pre_child = prechild;
	/* tangle_event(global_system_event_mgr, ev); */
	insert_new_interest(ev, global_root(), global_system_event_mgr, TRUE);
    }
    return;
}

void
X_setkeyboardfocus(cv)
    REF cv;
{
    struct corpus *ev = (struct corpus *) entity_addr(focus_interest);

    if (cv.type == xn_canvas_type && xcs_x(cv)) {
	tangleXfocusinterest(ev, TRUE);
    } else if (cv.type == name_type) {
	tangleXfocusinterest(ev, FALSE);
    } else {
	if (ev->corpus.event.is_interest) {
	    untangle_event(ev);
	}
    }
    return;
}


void
wack_focus_serialnum()
{
    struct corpus *i;
    EvConsCell *il;
    XNCANVAS cvent;

    i = (struct corpus *) entity_addr(focus_interest);
    cvent = xncv_ref(getref(&i->corpus.event.canvas));
    if (i->corpus.event.pre_child)
	il = cvent->preInterest;
    else
	il = cvent->postInterest;
  
   assert(cv_isglobalroot(rcv_ref(getref(&i->corpus.event.canvas))));

    while (il) {
	if (il->interest == (ENTITY *) i) {
	    il->serial = 0;
	    break;
	}
	il = il->next;
    }
    i->corpus.event.serial = 0;
}


#define LIST_SIZE 512

/*
 * compute the key distribution search path for the given focal point,
 * and canvas under the pointer.
 */
REF *
compute_search_path(cvunderpointer, focus, cvlist)
    REF cvunderpointer, focus;
    REF *cvlist;
{
    int foundfocus = FALSE;
    REF *ptr;
    REF cv;

    /*
     * Build the ancestory list starting at the canvas under the pointer
     * and ending at the globalroot(). If we don't find the focal point
     * in this list, we have the incorrect starting point (i.e. the canvas
     * under the pointer is not a child of the focus), and we have to
     * restart the search at the focus (see the next loop).
     */
    ptr = cvlist;
    cv = cvunderpointer;
    do {
	if (ptr - cvlist >= LIST_SIZE)
	    return (REF *) 0;
	*ptr++ = cv;
	if (equal_ref(cv, focus))
	    foundfocus = TRUE;
	cv = cs_parent(cv);
    } while (!is_ref_zero(cv));

    /*
     * if we didn't find the focus canvas in that ancestory chain
     * rebuild the list, starting at the focus
     */
    if (!foundfocus) {
	cv = focus;
	ptr = cvlist;
	do {
	    if (ptr - cvlist >= LIST_SIZE)
		return (REF *) 0;
	    *ptr++ = cv;
	    cv = cs_parent(cv);
	} while (!is_ref_zero(cv));
    }
    return --ptr;
}

/*
 * this routine enforces the X focus model.
 */
static int
deliverXkbdevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;
    REF focus, cv;
    REF interested;
    Mask mask;
    XWindowStuff *xcs;
    xev_handle_stuff *xevh;
    REF cvlist[LIST_SIZE], *cvptr, *cvtail;

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
        unblockinputqueue();
	declare_error(typecheck);
    }

    event = corpus_of(*evt);
    assert(is_ref_zero(event->corpus.event.canvas));
    focus = get_currentinputfocus();
    if (focus.type == null_type) {
        unblockinputqueue();
	object_decref(evt);
	adj_ostack(-1);
	JUMP_OLD;
    }
	
    /* zero out serial number of focus interest 
     * this ensures that replay events get delivered correctly 
     */
    wack_focus_serialnum();

    /* get outermost canvas at this point */
    cv = cs_locatecanvasinglobalroot((int) event->corpus.event.loc_x,
			(int) event->corpus.event.loc_y);
    if (equal_ref(focus, GlobalRoot->opaqueparent)) {
        focus = cs_screeninfo(cv)->canvases;
    }

    assert(xcs_x(focus));


    if (equal_object(&event->corpus.event.action, &up_keyword)) {
	mask = KeyReleaseMask;
    } else {
	assert(equal_object(&event->corpus.event.action, &down_keyword));
	mask = KeyPressMask;
    }

    /*
     * build the distribution search path inside cvlist.  The list starts
     * with either cv or focus, and ends with the globalroot().
     */
    if ((cvtail = compute_search_path(cv, focus, cvlist)) == 0) {
        unblockinputqueue();
	declare_error(VMerror);
    }

    /*
     * Start at the tail of the search list (which is the globalroot())
     * and search down for possible passive key grabs.  If one is found,
     * stop the search.
     */
    cvptr = cvtail;
    do {
	XNCANVAS xncv;
	xncv = xncv_ref(*cvptr);
        if (xncv->key_grab
             && event->corpus.event.keyboard_event
	           && possible_key_grab(event, xncv)) {
           unblockinputqueue();
	   object_decref(evt);
	   adj_ostack(-1);
	   JUMP_OLD;
	}
	cvptr--;
    } while (cvptr >= cvlist);

    /*
     * No passive key grab was found, so start searching at the tail of the
     * search list for a canvas interested in getting the key event.  Also
     * pay attention to possible suppresion of key events.
     */
    cvptr = &cvlist[0];
    zero_ref(interested);
    do {
	if (xcs = xcs_x(*cvptr)) {
	    /*
	     * If this canvas is interested in the event, break out
	     * of the loop
	     */
	    /* NOTE: xcs->eventMask == xcs_allmask */
	    if (is_ref_zero(interested) && (xcs->eventMask & mask)) {
		interested = *cvptr;
		break;
	    }
	    /*
	     * Now check and see if this client has the do-not-propogate
	     * mask set for this event.
	     */
	    if (xcs->suppressMask & mask) {
                unblockinputqueue();
	        object_decref(evt);
	        adj_ostack(-1);
	        JUMP_OLD;
	    }
	}
	cvptr++;
    } while (cvptr <= cvtail);


    /*
     * At this point, we will either have found a canvas that is interested in
     * getting the keyboard event, or interested will be null.
     *
     * Iterate over all clients wanting the event on this canvas, and deliver
     * it to their interpreter.
     */
    if (!is_ref_zero(interested)) {
	int clients = 0;
	struct corpus *evc;
	REF e;
	REF ocd;

	set_object_from_ref(&event->corpus.event.canvas, interested);
	incref(interested);

	/*
	 * Set ClientData to the "source" window for use in Xwrite.c by the
	 * mouse and keyboard event handlers. Go ahead and decref() the old
	 * client_data field even though it is probably null.
	 */
	ocd = getref(&event->corpus.event.client_data);
	set_object_from_ref(&event->corpus.event.client_data, cv);
	incref(cv);
	decref(ocd);

	event->corpus.event.name.value.integer -= 0x6F00 - 7;
	xevh = xcs_xevh(interested);
	while(xevh) {
	    if (xevh->eventMask & mask) {
		clients++;
		if (clients > 1) {
		    /*
		     * If we are delivering this event to more
		     * than one client then we have to make copies
		     * to give to the other clients. Otherwise, just
		     * deliver the event itself.
		     */
		    e = pnew(NO_POOL, event_type, 0);
		    evc = corpus_of(e);
		    corpus_copy(event, evc, corpus_of(getref(evt)));
		    event_inc_refs(&e);
		} else {
		    e = getref(evt);
		}
		deliverevent(&e, (struct execution_environment *)
			entity_addr(xevh->client->input_agent));
	    }
	    xevh = xevh->next;
	}
    } else {
	object_decref(evt);
    }

    unblockinputqueue();
    adj_ostack(-1);
    JUMP_OLD;
}

void
init_Xinput_ops()
{
    define_X_operator("deliverXkbdevent", deliverXkbdevent_prim); /* done */
}

void
init_Xinput_data()
{
    DICT *dict;
    struct corpus *ev;
    extern REF keyboard_focus;

    struct object *obj;

    createevent(&focus_interest);
    ev = corpus_of(focus_interest);
    ev->corpus.event.is_exclusive = TRUE;
    ev->corpus.event.sync = TRUE;
    ev->corpus.event.priority = fracti(3);

    set_object_from_ref(&ev->corpus.event.canvas, global_root());
    /* Name */
    set_typed_entity_object(&ev->corpus.event.name,
	dictionary_type, get_cache(XKeyNamesDict));
    /* Action */
    dict = (DICT *) new_composite(X_client_pool, &ev->corpus.event.action,
        dictionary_type, 3, 0);
    obj = FindObjectInDict(new_name_from_str("deliverXkbdevent"), X11Package);
    define_object_in_dictionary(up_keyword, *obj, dict, (ENTITY *) 0);
    define_object_in_dictionary(down_keyword, *obj, dict, (ENTITY *) 0);
    dict->access = readonly_access;

    /*
     * This sets the match masks in the event.  Don't try this at home
     */
    ev->corpus.event.is_interest = TRUE;
    ev->corpus.event.name_match = match_type(&ev->corpus.event.name);
    ev->corpus.event.action_match = match_type(&ev->corpus.event.action);
    setEventMatchMask(ev, TRUE, TRUE);
    ev->corpus.event.validMatchMask = TRUE;
    ev->corpus.event.is_interest = FALSE;
    ev->corpus.event.systeminterest = TRUE;

    obj = FindObjectInDict(new_name_from_str("XInputMgr"), X11Package);
    safe_lookup(obj, "XInputMgr", "X11Package");
    global_system_event_mgr = (struct execution_environment *) entity_addr(*obj);

    X_setkeyboardfocus(keyboard_focus);
}
