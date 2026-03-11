#ident "@(#)ps_event.c	24.46 91/08/05 LIBNEWS SMI"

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

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>

#include "objectexec.h"

#include <NeWS/input.h>
#include <X11/X.h>
#include <nucleus/canvas.h>


extern void deliverevent();

extern struct object compressevents_keyword;
extern struct object redistribute_keyword;
extern struct object nameKwd;
extern struct object actionKwd;
extern struct object current_down;
extern struct object parent;

extern REF last_event_keystate;
REF shuttle;

REF keyboard_focus;			/* UNCOUNTED REFERENCE!!! */
unsigned keyboard_focus_revert;

extern DICT *namematch_dict;
extern DICT *actionmatch_dict;

struct execution_environment *event_logger;


static int
createevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *event_corp;
    struct object event;

    check_ostackoverflow(1);

    /* REMIND: do we really want createevent to be a macro? */
    createevent(&event);
    assert(event.type == event_type);

    event_corp = corpus_of(event);
    event_corp->corpus.event.synthetic = TRUE;

    ee->ostack_ptr[0] = event;

    adj_ostack(1);
    JUMP_OLD;
}


static int
deliverevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *event;
    register struct object *interest;
    register struct corpus *event_corp;
    register struct corpus *interest_corp;
    REF eref;
    EvConsCell int_cell;
    XNCANVAS cv;
    extern unsigned int event_serial_number;
    extern REF is_interesting();

    /*
     * event interest => -
     */

    check_ostackunderflow(2);
    event    = &ee->ostack_ptr[-2];
    interest = &ee->ostack_ptr[-1];

    if (interest->type != event_type || event->type != event_type) {
	declare_error(typecheck);
    }

    interest_corp = corpus_of(*interest);
    event_corp = corpus_of(*event);

    if (interest_corp->corpus.event.is_interest == 0) {
	declare_error(invalidaccess);
    }

    if (event_corp->corpus.event.is_queued
			|| event_corp->corpus.event.is_interest) {
	declare_error(invalidaccess);
    }

    int_cell.interest = (ENTITY *) interest_corp;
    int_cell.serial = interest_corp->corpus.event.serial;
    cv = (XNCANVAS) entity_addr(interest_corp->corpus.event.canvas);

    event_corp->corpus.event.serial = ++event_serial_number;

    /* BUG FIXED: comment about is_interesting was lies lies and more lies */

    eref = is_interesting(&int_cell, event_corp, cv);
    if (eref.type == event_type) {
	deliverevent(&eref, (struct execution_environment *)
              entity_addr(interest_corp->corpus.event.process));
    }

    object_decref(interest);
    object_decref(event);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
recallevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus   *e;
    register struct object *event;

    check_ostackunderflow(1);
    event = &ee->ostack_ptr[-1];

    if (event->type != event_type) {
	declare_error(typecheck);
    }

    e = corpus_of(*event);
    if (e->corpus.event.is_queued) {
	dequeueEvent(getref(event));
    }

    object_decref(event);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
redistributeevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *event_corp;
    register struct object *event;

    check_ostackunderflow(1);
    event = &ee->ostack_ptr[-1];

    if (event->type != event_type) {
	declare_error(typecheck);
    }

    event_corp = corpus_of(*event);
    if (event_corp->corpus.event.is_interest) {
	declare_error(invalidaccess);
    }

    distributeevent((REF *)event);
    distribution_count = 1;

    object_decref(event);

    adj_ostack(-1);
    JUMP_OLD; 
}


static int
sendevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *e;
    register struct object *name;
    register struct object *event;
    int compression;
    int argcnt;

    check_ostackunderflow(1);

    argcnt = 0;
    if (ee->ostack_ptr[-1].type == name_type) {
	check_ostackunderflow(2);
	if (ee->ostack_ptr[-2].type == event_type) {
	    event = &ee->ostack_ptr[-2]; 
	    name  = &ee->ostack_ptr[-1]; 
	    compression = equal_object(name, &compressevents_keyword);
	    e = corpus_of(*event);
	    argcnt = 2;
	}
    } else if (ee->ostack_ptr[-1].type == event_type) {
	event = &ee->ostack_ptr[-1]; 
	compression = FALSE;
	e = corpus_of(*event);
	argcnt = 1;
    }

    if (argcnt == 0) {
	declare_error(typecheck);
    }

    if (e->corpus.event.is_queued || e->corpus.event.is_interest) {
	declare_error(invalidaccess);
    }

    e->corpus.event.cancelmotionhint = FALSE;
    /*
     * Yes, these are gross.  Got any suggestions?
     */
    if (equal_object(&e->corpus.event.name, &motion_keyword))
	e->corpus.event.motion_event = TRUE;
    else
	e->corpus.event.motion_event = FALSE;

    if ((equal_object(&e->corpus.event.action, &up_keyword)
		|| equal_object(&e->corpus.event.action, &down_keyword))) {
	if (e->corpus.event.name.type == integer_type) {
	    if (e->corpus.event.name.value.integer >= 0x6f00
		&& e->corpus.event.name.value.integer <= 0x6fff)
		e->corpus.event.keyboard_event = TRUE;
	    else
		e->corpus.event.keyboard_event = FALSE;
	} else if (e->corpus.event.name.type == name_type) {
	    if (equal_object(&e->corpus.event.name, &but1_keyword)
		|| equal_object(&e->corpus.event.name, &but2_keyword)
		|| equal_object(&e->corpus.event.name, &but3_keyword)
		|| equal_object(&e->corpus.event.name, &but4_keyword)
		|| equal_object(&e->corpus.event.name, &but5_keyword))
		e->corpus.event.mouse_event = TRUE;
	    else
		e->corpus.event.mouse_event = FALSE;
	}
    }

    enqueueEvent(getref(event), compression);

    adj_ostack(-argcnt);
    JUMP_OLD;
}


static int
awaitevent_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *event_corp;
    register struct object *event;
    register int waited;

    assert(estack_cnt == 1);

    if (estack_ob1.type != boolean_type) {
        set_boolean_object(&estack_ob1, FALSE);	/* First try at waiting */
    }

    check_ostackoverflow(1);
    event = &ee->ostack_ptr[0];

    /*
     * if we blocked to wait for an event to appear,
     * we need to verify the event.
     */

    waited = estack_ob1.value.boolean;

    /* Wait if there are no events in the queue */

    if (corpus_of(ee->eq_head) == NULL) { /* no events in queue */
	if (corpus_of(ee->interests) == NULL) {
	    declare_error(invalidaccess);
	}

	set_boolean_object(&estack_ob1, TRUE); /* >= 2 times at waiting */

	if (!waited) {
	    check_estackoverflow(2);

	    adj_estack(1);

	    estack_p = flush_stdfile;
	    estack_cnt = 1;
            set_object_from_ref(&estack_ob1, ee->psstdout);
	    object_incref(&estack_ob1);

	    JUMP_NEW;
	}

	ee->process_state = event_wait;
	adj_estack(1);
	STOP;
    }

    /* Get the first event from the queue */

    set_object_from_ref(event, ee->eq_head);
    event_corp = corpus_of(*event);
    assert(event_corp);
    assert(event_corp->type == event_type);
    assert(!event_corp->corpus.event.is_interest);

    /* Remove the event from the queue */

    if (ee->eq_tail == event_corp) { /* 1 event in queue */
	zero_ref(ee->eq_head);
	ee->eq_tail = NULL;
    } else { /* > 1 events in queue */
	ee->eq_head = event_corp->corpus.event.next;
    }

    adj_ostack(1);	/* Do now, before JUMP_OLD or JUMP_NEW */

    if (event_corp->corpus.event.runnable_match.type != null_type) {
        struct object rm;
        rm = event_corp->corpus.event.runnable_match;
        clear_object(&event_corp->corpus.event.runnable_match);
        OBJECT_EXEC(&rm, TRUE, FALSE, TRUE);
    }

    JUMP_OLD;
}


static int
expressinterest_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *e;
    register struct object *event;
    register struct object *process;
    register struct execution_environment *p;
    register int argcnt;

    /* event => - */
    /* event process => - */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type == event_type) {
	event   = &ee->ostack_ptr[-1];
        process = NULL;

	p = ee;

	argcnt = 1;
    } else if (ee->ostack_ptr[-1].type == process_type) {
        check_ostackunderflow(2);

	event   = &ee->ostack_ptr[-2];
	process = &ee->ostack_ptr[-1];

	if (event->type != event_type) {
            declare_error(typecheck);
        }

        p = (struct execution_environment *) entity_addr(*process);

        argcnt = 2;
    } else {
        declare_error(typecheck);
    }

    e = corpus_of(*event);

    /*
     * if the event is queued, or has already had interest expressed upon
     * it, do nothing.  If the process is dead, do nothing.  Else, tangle
     * the event into the processes and canvas interest list.
     */

    if (!e->corpus.event.is_queued
            && !e->corpus.event.is_interest
                && p->process_state != zombie_process) {
        tangle_event(p, e);
    }

    object_decref(event);
    if (process != NULL) {
        object_decref(process);
    }

    adj_ostack(-argcnt);

    JUMP_OLD;
}


static int
revokeinterest_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *event;
    register struct object *process;
    register struct corpus *e;
    register struct execution_environment *p;
    register int argcnt;

    /* event => - */
    /* event process => - */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type == event_type) {
	event = &ee->ostack_ptr[-1];
        process = NULL;

	p = ee;

	argcnt = 1;
    } else if (ee->ostack_ptr[-1].type == process_type) {
	check_ostackunderflow(2);

	event   = &ee->ostack_ptr[-2];
	process = &ee->ostack_ptr[-1];

	if (event->type != event_type) {
            declare_error(typecheck);
        }

        p = (struct execution_environment *) entity_addr(*process);

        argcnt = 2;
    } else {
	declare_error(typecheck);
    }

    e = corpus_of(*event);

    /*
     * if the given event is an interest, and the process arguement (if any)
     * matches the process owning the interest, untangle it from both the
     * process and the canvas interest lists.
     */

    if (e->corpus.event.is_interest) {
        if (entity_addr(e->corpus.event.process) != (ENTITY *) p) {
	    declare_error(invalidaccess);
	}

        assert(p->process_state != zombie_process);
        untangle_event(e);
    }

    object_decref(event);
    if (process != NULL) {
        object_decref(process);
    }

    adj_ostack(-argcnt);

    JUMP_OLD;
}


enum error_type
return_interests(pre_list, post_list, obj)
    register EvConsCell *pre_list;
    register EvConsCell *post_list;
    register struct object *obj;
{
    register int  n;
    register struct corpus *ar;
    register struct object *dest;
    EvConsCell *in;
    struct object new;

    /*
     * this for loop counts the number of interests (and if compiled DEBUG
     * does some validation
     */

    /*
     * This filters out x_interest_type objects from the list
     */

    n = 0;
    for (in = pre_list; in; in = in->next) {
	if (in->interest->type == event_type) {
            assert(((struct corpus *)in->interest)->corpus.event.is_interest);
            n++;
        }
    }
    for (in = post_list; in; in = in->next) {
	if (in->interest->type == event_type) {
            assert(((struct corpus *)in->interest)->corpus.event.is_interest);
            n++;
        }
    }

    if ((ar = new_composite(current_pool, &new, array_type,
			n, (char *)NULL)) == NULL)
	return VMerror_error_code;

    dest = ar->corpus.array.objects;
    for (in = pre_list; in; in = in->next) {
	if (in->interest->type == event_type) {
            set_typed_entity_object(dest, event_type, in->interest);
            object_incref(dest);
            dest++;
        }
    }

    for (in = post_list; in; in = in->next) {
	if (in->interest->type == event_type) {
            set_typed_entity_object(dest, event_type, in->interest);
            object_incref(dest);
            dest++;
        }
    }

    *obj = new;
    return no_error_code;
}


static int
globalinterestlist_prim(ee)
    register struct execution_environment *ee;
{
    enum error_type err;

    check_ostackoverflow(1);

    err = return_interests(GlobalInterestList, (EvConsCell *) 0,
        ee->ostack_ptr);

    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
setcompateventdist_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *bool;

    /* bool => - */

    check_ostackunderflow(1);
    bool = &ee->ostack_ptr[-1];

    if (bool->type != boolean_type) {
	declare_error(typecheck);
    }

    ee->compat_input_dist = bool->value.boolean;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
getcompateventdist_prim(ee)
    register struct execution_environment *ee;
{
    /* - => bool */
    check_ostackoverflow(1);
    /* BUG FIXED: getcompateventdist returned integer object */
    set_boolean_object(&ee->ostack_ptr[0], ee->compat_input_dist);
    adj_ostack(1);
    JUMP_OLD;
}


static int
seteventlogger_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;
    REF logref;

    check_ostackunderflow(1);
    process = &ee->ostack_ptr[-1];

    /* saber complains, but it's okay to pass a struct object * */
    harden(process);

    switch (process->type) {
      case process_type:
	if (event_logger) {
	    assign_ref(logref, (ENTITY *)event_logger);
	    decref(logref);
	}
	event_logger = (struct execution_environment *) entity_addr(*process);
	break;
      case null_type:
	if (event_logger) {
	    assign_ref(logref, (ENTITY *)event_logger);
	    decref(logref);
	}
	event_logger = 0;
	break;
      default:
	declare_error(typecheck);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
geteventlogger_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *process;

    check_ostackoverflow(1);
    process = &ee->ostack_ptr[0];

    if (event_logger) {
	set_typed_entity_object(process, process_type, event_logger);
	object_incref(process);
    } else {
	clear_object(process);
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
setcursorlocation_prim(ee)
    register struct execution_environment *ee;
{
    int			xval, yval;
    float		fx, fy;
    int			motion_events;
    int			argcnt;
    register struct object *x;
    register struct object *y;
    enum error_type err;
    REF cvref;
    extern void osi_setcursorposition();
    extern void osi_lw_setcursorposition();

    /*
     * x y setcursorlocation => -
     * x y boolean setcursorlocation => -
     *
     * x & y are the new cursor locations. The bool determines if
     * motion events are to be generated. The default is true.
     */

    cvref = cs_currentcanvas(ee->gontext);
    if (cs_isglobalroot(cvref) || cvref.type != xn_canvas_type) {
        declare_error(invalidaccess);
    }


    check_ostackunderflow(2);

    argcnt = 0;
    if (ee->ostack_ptr[-1].type == boolean_type) {
	check_ostackunderflow(3);
	argcnt = 3;
	x = &ee->ostack_ptr[-3];	/* Copy into locals */
	y = &ee->ostack_ptr[-2];
	motion_events = !ee->ostack_ptr[-1].value.boolean;
    } else {
	argcnt = 2;
	x = &ee->ostack_ptr[-2];	/* Copy into locals */
	y = &ee->ostack_ptr[-1];
	motion_events = FALSE;
    }

    if ((x->type != real_type && x->type != integer_type) ||
	(y->type != real_type && y->type != integer_type)) {
      declare_error(typecheck);
    }

    if (x->type == integer_type)
      x->value.real = x->value.integer;
    
    if (y->type == integer_type)
      y->value.real = y->value.integer;

    cs_fltransform(ee->gontext, x->value.real, y->value.real, &fx, &fy);

    cs_canvastoscreen(cs_currentcanvas(ee->gontext), (int) fx, (int) fy,
                      &xval, &yval);

    if (motion_events)
        osi_lw_setcursorposition(xval, yval);
    else
        osi_setcursorposition(cs_screeninfo(cs_currentcanvas(ee->gontext)),
				xval, yval);

    adj_ostack(-argcnt);
    JUMP_OLD;
}


static int
currentcursorlocation_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *xresult;
    register struct object *yresult;
    int x, y;
    float xval, yval;
    REF cvref;

    check_ostackoverflow(2);

    xresult = &ee->ostack_ptr[0];
    yresult = &ee->ostack_ptr[1];

    cvref = cs_currentcanvas(ee->gontext);
    if (cvref.type == orphan_canvas_type
		|| equal_ref(cvref, GlobalRoot->opaqueparent)) {
        x = cfloorfr(lastEventX);
        y = cfloorfr(lastEventY);
    } else {
        cs_screentocanvas(cvref,
            cfloorfr(lastEventX),
	    cfloorfr(lastEventY), &x, &y);
    }

    cs_flitransform(ee->gontext, (float) x, (float) y, &xval, &yval);

    set_real_object(xresult, xval);
    set_real_object(yresult, yval);

    adj_ostack(2);
    JUMP_OLD;
}


static int
setfocusrevertmode_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *revert;
    check_ostackunderflow(1);
    revert = &ee->ostack_ptr[-1];

    if (is_ref_zero(*revert))
	keyboard_focus_revert = RevertToNone;
    else if (equal_object(revert, &redistribute_keyword))
	keyboard_focus_revert = RevertToPointerRoot;
    else if (equal_object(revert, &parent))
	keyboard_focus_revert = RevertToParent;
    else {
	declare_error(typecheck);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
getfocusrevertmode_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *result;
    check_ostackoverflow(1);

    result = &ee->ostack_ptr[0];
    switch(keyboard_focus_revert) {
	case RevertToNone:
	    clear_object(result);
	    break;
	case RevertToPointerRoot:
	    *result = redistribute_keyword;
	    break;
	case RevertToParent:
	    *result = parent;
	    break;
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
setkeyboardfocus_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *timearg;
    register struct object *bool;
    register struct object *canvas;
    struct object o;
    enum error_type err;
    int restore;

    /* time bool canvas => bool */

    check_ostackunderflow(3);

    timearg = &ee->ostack_ptr[-3];
    bool    = &ee->ostack_ptr[-2];
    canvas  = &ee->ostack_ptr[-1];

    if ((canvas->type != xn_canvas_type
		&& !is_ref_zero(*canvas)
		&& !equal_object(canvas, &redistribute_keyword))
      || bool->type != boolean_type) {
	    declare_error(typecheck);
    }

    if ((err = ValidateTimeObj(timearg, FALSE)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    if (canvas->type != xn_canvas_type || refcount_of(*canvas) > 1) {
	restore = bool->value.boolean;
	set_boolean_object(&o, setkeyboardfocus(getref(canvas),
					TimeObjToTimeStamp(timearg), restore));
    } else {
	set_boolean_object(&o, FALSE);
    }

    object_decref(timearg);
    object_decref(canvas);
    *timearg = o;
    adj_ostack(-2);

    JUMP_OLD;
}


static int
getkeyboardfocus_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *focus;

    /* - => canvas */

    check_ostackoverflow(1);

    focus = &ee->ostack_ptr[0];

    set_object_from_ref(focus, keyboard_focus);
    if (keyboard_focus.type == xn_canvas_type
          && softcount_of(keyboard_focus) == refcount_of(keyboard_focus))
	focus->soft = TRUE;

    object_incref(focus);
    adj_ostack(1);

    JUMP_OLD;
}


static int
setmatchbit_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *action;
    register struct object *match;
    register struct object *dictname;
    register DICT *dict;
    enum error_type err;

    check_ostackunderflow(3);

    action   = &ee->ostack_ptr[-3];
    match    = &ee->ostack_ptr[-2];
    dictname = &ee->ostack_ptr[-1];

    if ( dictname->type != name_type
      || match->type != integer_type
      || (action->type != name_type && action->type != integer_type)) {
	declare_error(typecheck);
    }

    if (match->value.integer <= KBDBIT	/* bottom bit */
      || match->value.integer >= NULLBIT) {	/* top bit */
	declare_error(rangecheck);
    }

    if (equal_object(dictname, &nameKwd))
	dict = namematch_dict;
    else if (equal_object(dictname, &actionKwd))
	dict = actionmatch_dict;
    else {
	declare_error(typecheck);
    }

    err = define_object_in_dictionary(*action, *match, dict, (ENTITY *) 0);
    if (err != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    adj_ostack(-3);
    JUMP_OLD;
}


static int
grabcursor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cursor;

    check_ostackunderflow(1);

    cursor = &ee->ostack_ptr[-1];

    if (cursor->type == null_type) {
        cs_releasecursor();
    } else if (cursor->type == cursor_type) {
        cs_grabcursor(getref(cursor), NULLREF);
        object_decref(cursor);
    } else {
	declare_error(typecheck);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
extenddamage_prim(ee)
    register struct execution_environment *ee;
{
    cs_extenddamage(ee->gontext, 0);
    JUMP_OLD;
}


static int
eoextenddamage_prim(ee)
    register struct execution_environment *ee;
{
    cs_eoextenddamage(ee->gontext, 0);
    JUMP_OLD;
}


static int
extenddamageall_prim(ee)
    register struct execution_environment *ee;
{
    cs_extenddamage(ee->gontext, 1);
    JUMP_OLD;
}


static int
eoextenddamageall_prim(ee)
    register struct execution_environment *ee;
{
    cs_eoextenddamage(ee->gontext, 1);
    JUMP_OLD;
}


static int
lasteventkeystate_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *c;

    check_ostackoverflow(1);

    assert(is_array_type(last_event_keystate.type)
        || last_event_keystate.type == null_type);

    if (is_array_type(last_event_keystate.type)) {
        set_object_from_ref(&ee->ostack_ptr[0], last_event_keystate);
        incref(last_event_keystate);
        ee->ostack_ptr[0].value.subarray.start = 0;
        ee->ostack_ptr[0].value.subarray.length =
                corpus_of(last_event_keystate)->corpus.array.size;
    } else {
        c = new_composite(NO_POOL, &ee->ostack_ptr[0],
            array_type, 0, (char *)0);

	/* BUG FIXED: lasteventkeystate_prim, VMerror not checked */

	if (c == NULL) {
	    declare_error(VMerror);
	}
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
lasteventtime_prim(ee)
    register struct execution_environment *ee;
{
    struct object newobj;
    enum error_type err;

    check_ostackoverflow(1);

    if((err = TimeStampToTimeObj(&newobj, &lastEventTime)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    ee->ostack_ptr[0] = newobj;

    adj_ostack(1);
    JUMP_OLD;
}

static void
lasteventxy(ee, xval, yval)
    register struct execution_environment *ee;
    register float *xval, *yval;
{
    int cvcoords_x, cvcoords_y;
    REF cvref;

    cvref = cs_currentcanvas(ee->gontext);
    if (cvref.type != xn_canvas_type) {
	cvcoords_x = cfloorfr(lastEventX);
	cvcoords_y = cfloorfr(lastEventY);
    } else {
	cs_screentocanvas(cvref,
            floorfr(lastEventX), floorfr(lastEventY),
            &cvcoords_x, &cvcoords_y);
    }

    cs_flitransform(ee->gontext,
	(float) cvcoords_x, (float) cvcoords_y, xval, yval);
}


static int
lasteventx_prim(ee)
    register struct execution_environment *ee;
{
  float xval, yval;

  check_ostackoverflow(1);

  lasteventxy(ee, &xval, &yval);

  set_real_object(&ee->ostack_ptr[0], xval);

  adj_ostack(1);
  JUMP_OLD;
}

static int
lasteventy_prim(ee)
    register struct execution_environment *ee;
{
  float xval, yval;

  check_ostackoverflow(1);

  lasteventxy(ee, &xval, &yval);

  set_real_object(&ee->ostack_ptr[0], yval);

  adj_ostack(1);
  JUMP_OLD;
}


static int
matchdicts_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *actiondict;
    register struct object *namedict;

    /* - => actiondict namedict */

    check_ostackoverflow(2);

    actiondict = &ee->ostack_ptr[0];
    namedict   = &ee->ostack_ptr[1];

    set_typed_entity_object(actiondict, dictionary_type, actionmatch_dict);
    set_typed_entity_object(namedict, dictionary_type, namematch_dict);

    object_incref(actiondict);
    object_incref(namedict);

    adj_ostack(2);
    JUMP_OLD;
}


static int
blockinputqueue_prim(ee)
    register struct execution_environment *ee;
{
    register TimeStamp timeout;
    register struct object *time;
    extern void blockinputqueue();
    enum error_type err;

    check_ostackunderflow(1);

    time = &ee->ostack_ptr[-1];

    switch (time->type) {
    CaseArrayType:
        if ((err = ValidateTimeObj(time, FALSE)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
        }
	timeout = TimeObjToTimeStamp(time);
	object_decref(time);
	break;
    case null_type:
	timeout = DEFAULT_INPUT_QUEUE_TIMEOUT;
	break;
    default:
	declare_error(typecheck);
    }

    blockinputqueue(timeout);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
countinputqueue_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *p;
    register int i;

    check_ostackoverflow(1);

    p = corpus_of(ee->eq_head);

    if (p == NULL)
	i = 0;
    else if (ee->eq_tail == p)
	i = 1;
    else
	for (i = 0; p; p = corpus_of(p->corpus.event.next))
	    ++i;

    set_integer_object(&ee->ostack_ptr[0], i);
    adj_ostack(1);

    JUMP_OLD;
}


static int
postcrossings_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *outcanvas;
    register struct object *incanvas;
    register struct object *outkwd;
    register struct object *inkwd;
    register struct object *detail;

    /*
     *  outcv incv outkwd inkwd detail => -
     */

    check_ostackunderflow(5);

    outcanvas = &ee->ostack_ptr[-5];
    incanvas  = &ee->ostack_ptr[-4];
    outkwd    = &ee->ostack_ptr[-3];
    inkwd     = &ee->ostack_ptr[-2];
    detail    = &ee->ostack_ptr[-1];

    if (detail->type != boolean_type
      		|| (inkwd->type != name_type && inkwd->type != null_type)
      		|| (outkwd->type != name_type && outkwd->type != null_type)
      		|| (incanvas->type != xn_canvas_type
	  		&& incanvas->type != null_type
	  		&& !equal_object(incanvas, &redistribute_keyword))
      		|| (outcanvas->type != xn_canvas_type
	  		&& outcanvas->type != null_type
	  		&& !equal_object(outcanvas, &redistribute_keyword))) {
	declare_error(typecheck);
    }

    post_crossings(outcanvas, incanvas,
			outkwd, inkwd, detail->value.boolean,
			lastEventX, lastEventY, lastEventTime, FALSE);

    object_decref(outcanvas);
    object_decref(incanvas);

    adj_ostack(-5);
    JUMP_OLD;
}


static int
stoprepeating_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *shev;

    shev = corpus_of(shuttle);
    if (current_down.type != null_type && shev->corpus.event.is_queued) {
	object_decref(&shev->corpus.event.name);
	object_decref(&shev->corpus.event.action);
	shev->corpus.event.name = current_down;
        clear_object(&current_down);
	shev->corpus.event.action = up_keyword;
	object_incref(&shev->corpus.event.action);

	assert(refcount_of(shuttle) == 2);
	decref(shuttle);

	shuttle = pnew(NO_POOL, event_type, 0);
	if (shuttle.type == null_type) {
	    declare_error(VMerror);
	}

	corpus_of(shuttle)->corpus.event.name =
					new_name_from_str("RepeatShuttle");
    }

    JUMP_OLD;
}


static int
unblockinputqueue_prim(ee)
    register struct execution_environment *ee;
{
    extern void unblockinputqueue();

    unblockinputqueue();
    JUMP_OLD;
}


static int
inputqueueblockcount_prim(ee)
    register struct execution_environment *ee;
{
    register int i;
    extern struct queue_lock input_queue_lock;

    i = input_queue_lock.count;

    check_ostackoverflow(1);
    set_integer_object(ee->ostack_ptr, i);
    adj_ostack(1);
    JUMP_OLD;
}

void
initialize_ps_event()
{
}


void
dno_ps_event(NeWSPackage)
    DICT *NeWSPackage;
{
    /*
     * REMIND: all of the matchbit stuff should get moved into C or obsoleted
     */
    define_package_operator("setmatchbit", setmatchbit_prim, NeWSPackage);	

    define_package_operator("createevent",
	createevent_prim, NeWSPackage);	
    define_package_operator("deliverevent",
	deliverevent_prim, NeWSPackage);
    define_package_operator("recallevent",
	recallevent_prim, NeWSPackage); 	
    define_package_operator("redistributeevent",
	redistributeevent_prim, NeWSPackage); 
    define_package_operator("sendevent",
	sendevent_prim, NeWSPackage);	
    define_package_operator("awaitevent",
	awaitevent_prim, NeWSPackage);	

    define_package_operator("expressinterest",
	expressinterest_prim, NeWSPackage); 
    define_package_operator("revokeinterest",
	revokeinterest_prim, NeWSPackage); 
    define_package_operator("globalinterestlist",
	globalinterestlist_prim, NeWSPackage); 

    define_package_operator("setcompateventdist",
	setcompateventdist_prim, NeWSPackage); 
    define_package_operator("getcompateventdist",
	getcompateventdist_prim, NeWSPackage); 

    define_package_operator("seteventlogger",
	seteventlogger_prim, NeWSPackage); 
    define_package_operator("geteventlogger",
	geteventlogger_prim, NeWSPackage); 

    define_package_operator("setcursorlocation",
	setcursorlocation_prim, NeWSPackage); 
    define_package_operator("currentcursorlocation",
	currentcursorlocation_prim, NeWSPackage); 
    define_package_operator("setfocusrevertmode",
	setfocusrevertmode_prim, NeWSPackage); 
    define_package_operator("getfocusrevertmode",
	getfocusrevertmode_prim, NeWSPackage); 
    define_package_operator("setkeyboardfocus",
	setkeyboardfocus_prim, NeWSPackage);	
    define_package_operator("getkeyboardfocus",
	getkeyboardfocus_prim, NeWSPackage);	
    define_package_operator("grabcursor",
	grabcursor_prim, NeWSPackage);	

    define_package_operator("extenddamage",
	extenddamage_prim, NeWSPackage);	
    define_package_operator("eoextenddamage",
	eoextenddamage_prim, NeWSPackage); 
    define_package_operator("extenddamageall",
	extenddamageall_prim, NeWSPackage); 
    define_package_operator("eoextenddamageall",
	eoextenddamageall_prim, NeWSPackage); 

    define_package_operator("lasteventkeystate",
	lasteventkeystate_prim, NeWSPackage); 
    define_package_operator("lasteventtime",
	lasteventtime_prim, NeWSPackage); 
    define_package_operator("lasteventx",
	lasteventx_prim, NeWSPackage);	
    define_package_operator("lasteventy",
	lasteventy_prim, NeWSPackage);	

    define_package_operator("matchdicts",
	matchdicts_prim, NeWSPackage);	

    define_package_operator("blockinputqueue",
	blockinputqueue_prim, NeWSPackage);
    define_package_operator("countinputqueue",
	countinputqueue_prim, NeWSPackage);
    define_package_operator("postcrossings",
	postcrossings_prim, NeWSPackage);
    define_package_operator("stoprepeating", 
	stoprepeating_prim, NeWSPackage);
    define_package_operator("unblockinputqueue",
	unblockinputqueue_prim, NeWSPackage);
    define_debug_operator("inputqueueblockcount",
        inputqueueblockcount_prim);
}
