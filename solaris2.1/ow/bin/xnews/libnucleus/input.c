#ident "@(#)input.c	24.40 92/01/27 LIBNUCLEUS SMI"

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

#include <sys/types.h>
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>
#include <nucleus/time.h>
#include <nucleus/canvas.h>
#include <nucleus/keyboard.h>

#ifndef NEWS_ONLY
#include <X11/X.h>
#include <X11server/windowstr.h>
#include <X11server/os.h>
#include <X11/Xproto.h>
#include <X11server/input.h>
#include <X11server/grabs.h>
#endif
#include <X11/keysym.h>

extern void     osi_setcursorposition();
extern void     osi_devicecontrol();
extern void     deliverevent();

#define ANCESTOR	0    /* X event details  */
#define VIRTUAL	    1
#define INFERIOR	2
#define NONLINEAR	3
#define NONLINEARVIRTUAL    4
#define POINTER	    5
#define POINTERROOT	6
#define DETAILNONE	7

REF	     CanvasUnderMouse,    /* The canvas under the mouse */
		LastCanvasUnderMouse;    /* previous canvas ditto */

struct queue_lock input_queue_lock;

struct object   any_keyword, enter_keyword, exit_keyword, exec_keyword, compressevents_keyword;

enum event_action last_action;
struct object   last_name;
REF	     current_keystate;

struct execution_environment *event_logger;

REF	     is_interesting();
static void     distributeToCanvas();
extern void     blockinputqueue();
extern void     unblockinputqueue();

extern struct object redistribute_keyword;

/* repeat key handlers */
void	    check_repeat_status();
void	    repeat_shuttle_arrived();

extern REF      last_event_keystate;

enum error_type event_copy();

extern RCANVAS  GlobalRoot;

#ifndef NEWS_ONLY
MotionBuf    motion_buf[MOTIONBUFFERSIZE];
int	     motion_head;
#endif


#ifdef    DEBUG
PSFILE	 *sysout, *syserr;
#endif		/* DEBUG */

extern int escape_sequence[];           /* The escape key sequence */
extern int escape_sequence_length;      /* Length of the escape sequence */

void
determine_keystate(e)
    register struct corpus *e;
{
    register enum event_action this_action;
    int	     keybd;
    int	     lock_key;
    static int escape_state = 0;

    /*
     * if the event already has the keystate field set, it is being
     * redistributed, and should not have the field reset.
     */
    if (!is_ref_zero(e->corpus.event.kstate))
	return;

    /*
     * We're maintaining a list of keys/buttons that are currently down.
     *
     * We're also handling pseudo-lock keys (keys that don't physically
     * stick down but act as if they did, e.g., CapsLock key).
     */

/*
 * Spec for handling generic lock key: (state table for event trace)
 *
 * name    phys lastname lastaction thisname thisaction keysdown lockstate   
 * ------- ---- -------- ---------- -------- ---------- -------- ------------
 * lock    down any      notdown    lock     down                any
 * notlock down lock     down       notlock  down       lock     any   =>down
 * notlock up   notlock  down       notlock  up         lock     down
 * lock    up   notlock  up         lock     neither    lock     down  =>locked
 * notlock down lock     neither    notlock  down       lock     locked
 * notlock up   notlock  down       notlock  up         lock     locked
 * lock    down notlock  up         lock     neither    lock     locked
 * notlock down lock     neither    notlock  down       lock     locked
 * notlock up   notlock  down       notlock  up         lock     locked
 * lock    up   notlock  up         lock     up                  locked=>up
 */

    this_action = neither;
    if (e->corpus.event.action.type == name_type) {
	if (equal_object(&e->corpus.event.action, &up_keyword)) {
	    this_action = up;
            escape_state = 0;   /* Reset server exit-escape state */

	    lock_key = check_if_lock_key(e->corpus.event.name.value.integer);
	    if (lock_key >= 0) {
		if (is_lock_key_locked_down(lock_key)) {
		    set_lock_key_up(lock_key);
		    set_led_off(lock_key);
		} else if (is_lock_key_down(lock_key)) {
		    set_lock_key_locked_down(lock_key);
		    this_action = neither;
		}
	    }
	} else if (equal_object(&e->corpus.event.action, &down_keyword)) {
	    this_action = down;

            /* Check for server exit-escape sequence */
            if ( escape_sequence[ESCAPE_FLAG] == TRUE ) {
                if ( e->corpus.event.name.value.integer ==
                     escape_sequence[escape_state] && 
		     !e->corpus.event.synthetic ) {
                    escape_state++;
                    if ( escape_state == escape_sequence_length )
                        osi_server_shutdown(SHUTDOWN,
                          "The escape key sequence was held down.",
                          "input.c:determine_keystate()");
                } else
                    escape_state = 0;
            }

	    lock_key = check_if_lock_key(e->corpus.event.name.value.integer);
	    if (lock_key >= 0) {
		if (is_lock_key_up(lock_key)) {
		    set_lock_key_down(lock_key);
		    set_led_on(lock_key);
		} else {  /* may have lost up (e.g., to SunView) so lock it */
		    set_lock_key_locked_down(lock_key);
		    this_action = neither;
		}
	    }
	}
    }

    /*
     * this is an up action so remove this key from the down list
     */
    if (this_action == up) {
        remove_keydown(&e->corpus.event.name);
    }

    /*
     * If the previous action was a down and this action is not an up
     * of the same key, then we add the **previous** key to the down list
     */
    if (last_action == down &&
	(this_action == neither ||
	 !(equal_object(&last_name, &e->corpus.event.name) ||
	   PerformCompare(&last_name, &e->corpus.event.name) == 2))) {
	add_keydown(&last_name);
    }

    object_decref(&last_name);
    last_name = e->corpus.event.name;
    object_incref(&last_name);
    last_action = this_action;

    decref(e->corpus.event.kstate);
    e->corpus.event.kstate = current_keystate;

    incref(current_keystate);
}

static
add_keydown(name)
    register struct object *name;
{
    register int    count;
    register struct object *limit, *objects;
    register struct corpus *c;
    REF	     new;

    count = corpus_of(current_keystate)->corpus.array.size;
    objects = corpus_of(current_keystate)->corpus.array.objects + count;
    limit = corpus_of(current_keystate)->corpus.array.objects;
    while (objects-- > limit) {
	if (equal_object(name, objects) ||
	    PerformCompare(name, objects) == 2)
	    return;
    }

    count += 1;
    c = new_composite(NO_POOL, (struct object *) 0, array_type,
	      count, (char *) NULL);
    assign_ref(new, c);
    xnewscopy((char *) c->corpus.array.objects,
	   (char *) corpus_of(current_keystate)->corpus.array.objects,
	   (count - 1) * sizeof(struct object));
    limit = c->corpus.array.objects + count - 1;
    *limit = *name;
    for (objects = c->corpus.array.objects; objects <= limit; objects++)
	object_incref(objects);
    decref(current_keystate);
    current_keystate = new;
}

static
remove_keydown(name)
    register struct object *name;
{
    register int    count, found = 0;
    register struct object *limit, *objects, *target;
    register struct corpus *b;
    register struct corpus *c = corpus_of(current_keystate);
    REF	     new;

    target = objects = c->corpus.array.objects;
    count = c->corpus.array.size - 1;
    limit = objects + count;
    while (target <= limit) {
	if (equal_object(name, target) ||
	    PerformCompare(name, target) == 2) {
	    found = 1;
	    break;
	}
	target++;
    }
    if (!found)
	return;
    b = new_composite(NO_POOL, (struct object *) 0, array_type,
	      count, (char *) NULL);
    assign_ref(new, b);
    for (objects = b->corpus.array.objects,
	 name = c->corpus.array.objects;
	 name <= limit;
	 name++) {
	if (name != target) {
	    *objects = *name;
	    object_incref(objects);
	    objects++;
	}
    }
    decref(current_keystate);
    current_keystate = new;
}




short	   eventq_last_x;
short	   eventq_last_y;


distributeevent(evt)
    REF	    *evt;
{
    register struct corpus *event = corpus_of(*evt);
    register int    i;
    struct object   cvobj;
    int	     motion_event = FALSE;
    extern REF      shuttle;
    extern XNCANVAS motionHintCanvas;


    assert(event->type == event_type);
    assert(!event->corpus.event.is_interest);
    assert(!event->corpus.event.is_queued);
    assert(event->corpus.event.inter.type == null_type
	   || event->corpus.event.inter.type == event_type
	   || event->corpus.event.inter.type == x_interest_type);
    if (entity_has_refcount(event->corpus.event.inter)) {
	assert(corpus_of(event->corpus.event.inter)->type == event_type);
	decref(event->corpus.event.inter);
	zero_ref(event->corpus.event.inter);
    }
    setEventMatchMask(event, TRUE, TRUE);

    /* motion hint */
    if (event->corpus.event.cancelmotionhint) {
	motionHintCanvas = (XNCANVAS) 0;
	event->corpus.event.cancelmotionhint = FALSE;
    }

    if (event->corpus.event.locationnotset) {
	event->corpus.event.locationnotset = FALSE;
	eventq_last_x += event->corpus.event.delta_x;
	eventq_last_y += event->corpus.event.delta_y;
	event->corpus.event.loc_x = eventq_last_x;
	event->corpus.event.loc_y = eventq_last_y;
    }
    if (event->corpus.event.motion_event) {
	motion_event = TRUE;
	lastEventX = fracti(event->corpus.event.loc_x);
	lastEventY = fracti(event->corpus.event.loc_y);
#ifndef NEWS_ONLY
	/*
	 * put event in motion buffer
	 */
	motion_buf[motion_head].x = event->corpus.event.loc_x;
	motion_buf[motion_head].y = event->corpus.event.loc_y;
	motion_buf[motion_head].time = event->corpus.event.time;
	motion_head++;
	if (motion_head >= MOTIONBUFFERSIZE)
	    motion_head = 0;
#endif
    }
    /*
     * See if this motion crosses canvas boundaries. If it does,
     * CheckCrossings() will generate enter/exit events and return 1.  If
     * the pointer is not grabbed (i.e. the Enter/Exit events are
     * meaningful), we through away the motion event.  Else
     * CheckCrossings will return 0 and we will go ahead and distribute
     * the motion event.
     */
    if (motion_event) {
	static unsigned int last_motion_serial;

	if (last_motion_serial < event->corpus.event.serial) {
	    last_motion_serial = event->corpus.event.serial;
	    if (CheckCrossings(event->corpus.event.time)
		&& !is_grabbed(PTR_ID))
		return;
	}
    }

    /* autorepeat check */
    if (event->corpus.event.keyboard_event) {
	check_repeat_status(event);
    } else if (event == corpus_of(shuttle)) {
	repeat_shuttle_arrived(event);
	return;		/* since recursive call */
    }

    if (event_logger) {
	REF	     ev;
	struct corpus  *e;

	ev = pnew(NO_POOL, event_type, 0);
	e = corpus_of(ev);
	corpus_copy(event, e, event);
	zero_ref(e->corpus.event.next);
	event_inc_refs(&ev);
	deliverevent(&ev, event_logger);
    }

    cvobj = event->corpus.event.canvas;
    assert(!is_packedarray_type(cvobj.type));
    switch (cvobj.type) {
    case null_type:{
	    REF	     cv;

	    cv = cs_locatecanvasinglobalroot(event->corpus.event.loc_x,
			 event->corpus.event.loc_y);
	    assert(!is_ref_zero(cv));
	    distributeToCanvas(event, (XNCANVAS) entity_addr(cv), FALSE, cv);
	    break;
	}
    case xn_canvas_type:{
	    XNCANVAS	cvent;

	    assert(refcount_of(cvobj) > 0);
	    cvent = (XNCANVAS) entity_addr(cvobj);
	    distributeToCanvas(event, cvent, TRUE, getref(&cvobj));
	    if (!distribution_count &&
		equal_object(&event->corpus.event.name, &damage_keyword)) {
		cvent->damage_in_q = 0;
	    }
	    break;
	}
    CaseArrayType:{
	    struct object  *cvlist;
	    XNCANVAS	cvent;

	    cvlist = corpus_of(cvobj)->corpus.array.objects;
	    for (i = cvobj.value.subarray.start;
		 i < (int)cvobj.value.subarray.length; i++) {
		cvent = (XNCANVAS) entity_addr(cvlist[i]);
		if (cvent && cvent->type == xn_canvas_type)
		    distributeToCanvas(event, cvent, TRUE, getref(&cvlist[i]));
	    }
	    break;
	}
    case dictionary_type:{
	    struct object   key;
	    struct object   value;
	    DictEnumState   es;
	    register XNCANVAS	    cvent;

	    es = DictEnumInit(dict_of(cvobj));

	    while(DictEnumNext(&key, &value, &es)) {
	       cvent = (XNCANVAS) entity_addr(key);
	       if (cvent && cvent->type == xn_canvas_type)
		   distributeToCanvas(event, cvent, TRUE, getref(&key));
	    }

	    break;
	}
    default:
	assert(0);
	break;	/* REMIND: error? */
    }
}

static void
distributeToCanvas(event, cvent, canvas_specified, scv)
    register struct corpus *event;
    register XNCANVAS cvent;
    int	     canvas_specified;
    REF	     scv;
{
    register int    interested;

    /*
     * FALSE means continue with search
     */
    if (!preChildWalkTree(event, cvent, scv)) {
	/*
	 * this loop only gets executed ONCE if canvas_specified is
	 * true
	 */
	do {
	    cvPostInterest(cvent, event, interested);
	    if ((interested && search_ilists(event, cvent, FALSE, scv))
		|| canvas_specified
		|| cvent->eventsconsumed == AllEvents)
		break;

	    cvPostAncesInterest(cvent, event, interested);
	    cvent = (XNCANVAS) entity_addr(cvent->parent);
	} while (cvent != 0 && interested);
    }
    return;
}


/*
 * walk tree calling search_ilists for possibly interesting canvases. return
 * TRUE if the search should stop here, and FALSE if the search should
 * continue.
 */
static int
preChildWalkTree(ev, cv, scv)
    struct corpus  *ev;
    register XNCANVAS cv;
    REF	     scv;
{
    register int    interested, desc_interested;
    register XNCANVAS cvent;

    /* Search preceding interests on parents */
    cvent = (XNCANVAS) entity_addr(cv->parent);
    if ((cvent != 0) && (desc_interested = preChildWalkTree(ev, cvent, scv)))
	return desc_interested;

#ifndef NEWS_ONLY
    /*
     * X11 passive grabs
     */
    if (cv->button_grab
	&& ev->corpus.event.mouse_event
	&& possible_button_grab(ev, cv))
	return TRUE;
    if (cv->key_grab
	&& ev->corpus.event.keyboard_event
	&& possible_key_grab(ev, cv))
	return TRUE;
#endif

    cvPreInterest(cv, ev, interested);
    return (interested && cv->preInterest && search_ilists(ev, cv, TRUE, scv));
}

/*
 * Walk interest-lists looking for a match. If pre-child, walk root down to
 * here, including this canvas' pre-child interests at tail of recursion, but
 * leaving its post-child interests. If post-child, just look at this canvas'
 * post-child interests. Return whether to stop here
 */
static int
search_ilists(ev, cv, pre_child, scv)
    struct corpus  *ev;
    XNCANVAS	cv;
    int	     pre_child;
    REF	     scv;
{
    register int    matched = 0, may_match;
    EvConsCell     *int_cell;
    REF	     e;
    extern int      compat_input_queue_lock;

    if (pre_child) {
	int_cell = cv->preInterest;
    } else {
	int_cell = cv->postInterest;
    }

    while (int_cell) {
#ifndef NEWS_ONLY
	assert((int_cell->interest->type == event_type
	    && ((struct corpus *) int_cell->interest)->corpus.event.is_interest)
	       || int_cell->interest->type == x_interest_type);
#else
	assert(int_cell->interest->type == event_type);
	assert(((struct corpus *) int_cell->interest)->corpus.event.is_interest);
#endif
	if (int_cell->interest->type == event_type) {
	    struct corpus  *inc;

	    inc = (struct corpus *) int_cell->interest;
	    interestMatch(inc, ev, may_match);
	    if (!may_match) {
		int_cell = int_cell->next;
		continue;
	    }
	    e = is_interesting(int_cell, ev, cv);
	    if (e.type == event_type) {
		deliverevent(&e,
			 (struct execution_environment *)
		    entity_addr(inc->corpus.event.process));
		distribution_count++;
		if (inc->corpus.event.sync)
		    blockinputqueue(time_10secs);    /* REMIND: ten*sec-fix */
		if (((struct execution_environment *)
		     entity_addr(inc->corpus.event.process))->compat_input_dist)
		    compat_input_queue_lock++;
		if (inc->corpus.event.is_exclusive)
		    return 1;
		matched = 1;
	    }
	}
#ifndef NEWS_ONLY
	else {
	    XInterest      *inc;
	    struct corpus  *evc;

	    inc = (XInterest *) int_cell->interest;
	    XinterestMatch(inc, ev, may_match);
	    if (!may_match
		|| (int_cell->serial >= ev->corpus.event.serial)
		|| ((entity_addr(ev->corpus.event.process) != (ENTITY *) inc->process)
		 && (!is_ref_zero(ev->corpus.event.process)))) {
		int_cell = int_cell->next;
		continue;
	    }
	    if (!inc->suppress) {
		e = pnew(NO_POOL, event_type, 0);
		evc = corpus_of(e);
		corpus_copy(event, evc, ev);
		assign_ref(evc->corpus.event.inter, inc);
		if (softcount_of(evc->corpus.event.inter)
		    == refcount_of(evc->corpus.event.inter))
		    evc->corpus.event.inter.soft = TRUE;
		evc->corpus.event.is_interest = 0;

		/*
		 * Set the "source" window into ClientData if
		 * we know that this event is only destined
		 * to be seen by the X event handlers in
		 * X11/Xwrite.c. Also set the "event" window
		 * into the Canvas field. We only set
		 * ClientData here for mouse and keyboard
		 * events since other parts of the system may
		 * set ClientData for other event types.
		 */
		if (evc->corpus.event.mouse_event ||
		    evc->corpus.event.motion_event ||
		    evc->corpus.event.keyboard_event) {
		    set_object_from_ref(&evc->corpus.event.client_data, scv);
		}
		assign_ref(evc->corpus.event.canvas, cv);

		event_inc_refs(&e);
		deliverevent(&e, inc->process);
		if (inc->sync)
		    blockinputqueue(time_10secs);    /* REMIND: ten*sec-fix */
	    }
	    distribution_count++;
	    int_cell->serial = ev->corpus.event.serial;
	    if (inc->is_exclusive)
		return 1;
	    matched = 1;
	}
#endif
	int_cell = int_cell->next;
    }
    /*
     * pre-child interests do not consume events
     */
    return (!pre_child
	&& (matched && cv->eventsconsumed == MatchedEvents
	    || cv->eventsconsumed == AllEvents));
}


/*
 * Does the interest *inc match the event *evc?
 */
REF
is_interesting(int_cell, evc, cv)
    register EvConsCell *int_cell;
    register struct corpus *evc;
    XNCANVAS	cv;
{
    register struct corpus *inc;
    int	     replace_action = 0, replace_name = 0, replace_canvas = 0;
    struct object   new_action, new_name, new_canvas, temp_canvas;
    register struct corpus *e;
    REF	     ret;
    int	     exec_match_length = 0;

    zero_ref(ret);
    inc = (struct corpus *) int_cell->interest;
    assert(evc->type == event_type);
    assert(inc->type == event_type);
    assert(inc->corpus.event.is_interest);
    if ((!equal_ref(evc->corpus.event.process, inc->corpus.event.process))
	&& (!is_ref_zero(evc->corpus.event.process)))
	return ret;
    if (!match_fields(&inc->corpus.event.name, &evc->corpus.event.name,
	    inc->corpus.event.name_match, &new_name, &replace_name))
	return ret;
    if (!match_fields(&inc->corpus.event.action, &evc->corpus.event.action,
	  inc->corpus.event.action_match, &new_action, &replace_action))
	return ret;
    if (int_cell->serial >= evc->corpus.event.serial)
	return ret;
    ret = pnew(NO_POOL, event_type, 0);
    e = corpus_of(ret);
    corpus_copy(event, e, evc);
    assign_ref(e->corpus.event.inter, inc);
    if (softcount_of(e->corpus.event.inter) == refcount_of(e->corpus.event.inter))
	e->corpus.event.inter.soft = TRUE;
    e->corpus.event.is_interest = 0;
    event_inc_refs(&ret);
    assert(corpus_of(ret) == e);
    assert(ret.type == event_type);
    assert(e->type == event_type);
    assert(e->corpus.event.inter.type == event_type);
    assert(corpus_of(e->corpus.event.inter) == inc);
    assert(inc->type == event_type);
    assert(inc->refcount >= 2);
    if (replace_name) {
	if (new_name.executable) {
	    e->corpus.event.runnable_match = new_name;
	} else {
	    object_decref(&e->corpus.event.name);
	    e->corpus.event.name = new_name;
	    if (!equal_object(&e->corpus.event.name, &new_name)
		&& !inc->corpus.event.systeminterest)
		e->corpus.event.synthetic = TRUE;
	}
	object_incref(&new_name);
    }
    if (replace_action) {
	if (new_action.executable) {
	    if (e->corpus.event.runnable_match.type != null_type) {
		add_runnable_match(e, &new_action, exec_match_length);
		exec_match_length++;
	    } else
		e->corpus.event.runnable_match = new_action;
	} else {
	    object_decref(&e->corpus.event.action);
	    e->corpus.event.action = new_action;
	    if (!equal_object(&e->corpus.event.action, &new_action)
		&& !inc->corpus.event.systeminterest)
		e->corpus.event.synthetic = TRUE;
	}
	object_incref(&new_action);
    }
    /*
     * now check and see if the canvas field wants to be replaced
     */
    set_typed_entity_object(&temp_canvas, xn_canvas_type, cv);
    match_fields(&inc->corpus.event.canvas, &temp_canvas,
	     DirectMatch, &new_canvas, &replace_canvas);
    if (replace_canvas) {
	if (new_canvas.executable) {
	    if (e->corpus.event.runnable_match.type != null_type)
		add_runnable_match(e, &new_canvas, exec_match_length);
	    else
		e->corpus.event.runnable_match = new_canvas;
	} else {
	    object_decref(&e->corpus.event.canvas);
	    e->corpus.event.canvas = new_canvas;
	    if (!equal_object(&e->corpus.event.canvas, &new_canvas)
		&& !inc->corpus.event.systeminterest)
		e->corpus.event.synthetic = TRUE;
	}
	object_incref(&new_canvas);
    }
    inc->corpus.event.serial = e->corpus.event.serial;
    int_cell->serial = e->corpus.event.serial;

    return ret;
}

/*
 * The 'exec' operator.  We use it to build executable matches.  Initialized
 * in initialize_input().
 */
static struct object exec;

/*
 * If there already is a runnable match on the name or action field,
 * add_runnable_match must be called to get all to execute.
 */
static int
add_runnable_match(e, match, len)
    register struct corpus *e;
    register struct object *match;
    int	     len;
{
    register struct object *objp = &e->corpus.event.runnable_match;
    struct object   orig;
    register struct corpus *form;

    /*
     * Exec operator; used in add_runnable_match
     */
    if (exec.type == null_type) {
	struct object  *tmp;

	tmp = FindObjectInDict(exec_keyword, system_dictionary);
	assert(tmp != NULL);
	assert(tmp->type == operator_type);
	assert(tmp->executable);
	exec = *tmp;
    }
    orig = *objp;

    form = new_composite(NO_POOL, objp, array_type, len * 2 + 4, (char *) NULL);
    objp->executable = 1;

    if (len == 0) {
	form->corpus.array.objects[0] = orig;
	form->corpus.array.objects[1] = exec;
    } else {
	assert(len > 0);
	assert(is_array_type(orig.type));
	assert(orig.value.subarray.start == 0);
	assert(orig.value.subarray.length == ((len - 1) * 2 + 4));

	xnewscopy(
	       (char *) form->corpus.array.objects,
	       (char *) corpus_of(orig)->corpus.array.objects,
	       orig.value.subarray.length * sizeof(struct object));

	/*
	 * We zero the old array at this point.  This is too keep the
	 * contents from being decref'ed when we destroy the array
	 * (they have been moved to the new array).  Alternatively,
	 * we could just incref them.
	 */
	memset(
	       (char *) corpus_of(orig)->corpus.array.objects, 0,
	       orig.value.subarray.length * sizeof(struct object));

	object_decref(&orig);
    }

    form->corpus.array.objects[len * 2 + 2] = *match;
    form->corpus.array.objects[len * 2 + 3] = exec;
}



static int
match_fields(i_field, e_field, match_type, replacement, replace_flag)
    register struct object *i_field, *e_field, *replacement;
    unsigned int    match_type;
    int	    *replace_flag;
{
    if (match_type == SimpleAnyMatch)
	return 1;    /* matches anything */
    switch (i_field->type) {
    case null_type:
	return 1;    /* Null matches anything */

    case boolean_type:
    case obptr_type:
    case color_type:
    case marker_type:
    case operator_type:
    case event_type:
    CaseFileType:
    case xn_canvas_type:
    case orphan_canvas_type:
    case cs_gc_type:
    case process_type:
    case colormap_type:
    case cursor_type:
    case psfont_type:
    case visual_type:

	/*
	 * This is here for 1.1beta. Revisit packed array semantics
	 * for 1.1 FCS.
	 */
    CasePackedarrayType:

    case shape_type:    /* These lack sensible interpretations, but
		 * allowing a direct match is harmless */
    case integer_type:
    case real_type:
    case name_type:
	return (equal_object(e_field, i_field));

    CaseStringType:
	return (is_string_type(e_field->type) &&
	    PerformCompare(e_field, i_field) == 2);

    CaseArrayType:    /* Match on any of the elements in the array */
	{
	    register int    st = i_field->value.substring.start;
	    register int    ln = i_field->value.substring.length;
	    register struct corpus *ar = corpus_of(*i_field);

	    if (st > (int)ar->corpus.array.size)
		return 0;
	    if (st + ln > (int)ar->corpus.array.size)
		ln = ar->corpus.array.size - st;
	    assert(ispacked_array_corpus(ar) == 0);
	    while (ln--) {
		if (equal_object(e_field, &(ar->corpus.array.objects[st])) ||
		    PerformCompare(e_field, &ar->corpus.array.objects[st]) == 2)
		    return 1;
		/*
		 * compound object for array element allows
		 * match to array
		 */
		st++;
	    }
	    return 0;
	}

    case dictionary_type:{
	    register struct object *val;

	    val = FindObjectInDict(*e_field, dict_of(*i_field));
	    if (val == 0) {
		val = FindObjectInDict(any_keyword, dict_of(*i_field));
		if (val == 0)
		    return 0;
	    }
	    *replace_flag = 1;
	    *replacement = *val;
	    return 1;
	}

    default:
	assert(0);
    }
    return 0;	/* default, and to keep Lint happy */
}


void
deliverevent(ev, ee)
    REF	    *ev;
    register struct execution_environment *ee;
{
    register struct corpus *b = corpus_of(*ev);

    assert(ev->type == event_type);
    assert(b->type == event_type);
    assert(ee->process_state != dead_process);
    assert(ee->process_state != zombie_process);

    zero_ref(b->corpus.event.next);
    if (corpus_of(ee->eq_head) == NULL) {    /* queue was empty */
	ee->eq_head = *ev;
	if (ee->process_state == event_wait
	    || (ee->process_state != runnable_process && ee->events_awaken_me)) {
	    unhook_process(ee);
	    ee->process_state = runnable_process;
	    enqueue_runnable(ee, TRUE);
	}
    } else {
	ee->eq_tail->corpus.event.next = *ev;
    }
    ee->eq_tail = b;
}



/*
 * x y [ boolean ] /setcursorlocation --
 * 
 * x and y are the new cursor location.  the boolean, if present determines
 * whether this request generates any motion events.  If true, event are
 * generated.  If false, they are not.  True is default.
 */











/*
 * if time == 0, don't post any events
 * 
 * Return value of 1 means don't generate a motion event if we were called from
 * CheckCrossings and it was called from distributeevent().
 */
static
set_canvas_under_mouse(x, y, time)
    int	     x, y;
    TimeStamp	   time;
{
    REF	     cv;
    struct object   cvin, cvout;
    extern struct corpus *last_event_queued;
    extern XNCANVAS motionHintCanvas;

    cv = cs_locatecanvasinglobalroot(x, y);
    LastCanvasUnderMouse = CanvasUnderMouse;
    CanvasUnderMouse = cv;

    /*
     * don't need to check softness of cv (CanvasUnderMouse) because
     * cs_locatecanvasinglobalroot takes care of it
     */
    set_object_from_ref(&cvin, CanvasUnderMouse);
    set_object_from_ref(&cvout, LastCanvasUnderMouse);
    if (cvout.type == xn_canvas_type && refcount_of(cvout) == softcount_of(cvout))
	cvout.soft = TRUE;

    if (!equal_ref(CanvasUnderMouse, LastCanvasUnderMouse)) {
	if (CompareTimeStamps(&time, &time_0) != SAMETIME) {
	    post_crossings(&cvout, &cvin,
		       &exit_keyword, &enter_keyword,
		       FALSE, fracti(x), fracti(y), time, FALSE);
	    if (last_event_queued == (struct corpus *) 0)
		motionHintCanvas = (XNCANVAS) 0;
	    else
		last_event_queued->corpus.event.cancelmotionhint = TRUE;
	}
	/* Change the cursor tracking image NEW */
	cs_cursorisincanvas(CanvasUnderMouse);
	return 1;
    }
    return 0;
}

int
CheckCrossings(time)
    TimeStamp	   time;
{
    int	     x, y;

    /*
     * Use the "logical" position of the mouse.
     */
    x = floorfr(lastEventX);
    y = floorfr(lastEventY);

    return set_canvas_under_mouse(x, y, time);
}


#define LISTSIZE    256
struct object  *
compute_ancestry(cv, buffer)
    struct object   cv, *buffer;
{
    register struct object *bufp = buffer;

    do {
	assert(bufp < buffer + LISTSIZE);
	*bufp++ = cv;
	if (cv.type == xn_canvas_type) {
	    if (refcount_of(cv) == softcount_of(cv))
		cv.soft = TRUE;
	    set_object_from_ref(&cv, cs_parent(getref(&cv)));
	}
    } while (cv.type == xn_canvas_type);

    clear_object(bufp);
    bufp++;
    return bufp;
}


void
senddetailevent(event, cv)
    REF	    *event;
    REF	     cv;
{
    REF	     newe;
    struct corpus  *newb, *b = corpus_of(*event);

    assert(cv.type == xn_canvas_type);
    if (refcount_of(cv) > 0) {
	b->corpus.event.action.value.integer = POINTER;
	set_object_from_ref(&b->corpus.event.canvas, cv);
	incref(cv);
	newe = pnew(NO_POOL, event_type, 0);
	newb = corpus_of(newe);
	corpus_copy(event, newb, b);
	object_incref(&b->corpus.event.client_data);
	add_event_to_queue(newe, FALSE);
    }
}

typedef enum {
    Across, Down, Up
}	       Direction;


/*
 * name is the event name. direction is the direction of the crossing.
 * actioncv is the canvas that we are taking action on. othercv is the other
 * canvas involved in the crossing.
 */
void
send_detailpointer(name, direction, actioncv, othercv, event)
    struct object  *name;
    Direction       direction;
    struct object  *actioncv, *othercv;
    REF	    *event;
{
    struct object   pointers[LISTSIZE];
    register struct object *list_ptr, *pointers_ptr, *othercvdup;
    struct object   cv;
    REF	     cvref, root_ref;
    extern REF x_root_of();

    if (name->type != null_type && actioncv->type == xn_canvas_type) {
	set_object_from_ref(&cv, CanvasUnderMouse);
	othercvdup = othercv;
	if (othercv->type == name_type) { /* Redistribute keyword */
	    /* set othercvdup to root window of CanvasUnderMouse */
	    root_ref = x_root_of(CanvasUnderMouse);
	    set_object_from_ref(othercvdup, root_ref);
        }
	pointers_ptr = compute_ancestry(cv, pointers);
	pointers_ptr--;
	while (pointers_ptr > pointers
	       && !equal_object(actioncv, pointers_ptr)) {
	    pointers_ptr--;
	}
	/* if true, then P is an inferior of actioncv */
	if (pointers_ptr != pointers) {
	    /*
	     * find out it is a descendent of or equivalent to
	     * othercv
	     */
	    list_ptr = pointers_ptr - 1;
	    while (list_ptr > pointers && !equal_object(list_ptr, othercvdup)) {
		list_ptr--;
	    }
	    if (!equal_object(list_ptr, othercvdup) || direction == Down) {
		/*
		 * not a descendent of othercv, check if P is
		 * an ancestor
		 */
		cvref = getref(othercvdup);
		while (cvref.type == xn_canvas_type
		       && !equal_ref(cvref, getref(&cv)))
		    cvref = cs_parent(cvref);
		if (cvref.type != xn_canvas_type || direction == Down) {
		    /*
		     * P is not an ancestor or othercv -
		     * send events
		     */
		    if (direction == Up) {
			do {
			    senddetailevent(event, getref(&pointers_ptr[-1]));
			    pointers_ptr--;
			} while (pointers_ptr > pointers);
		    } else {
			list_ptr = pointers;
			do {
			    senddetailevent(event, getref(&list_ptr[0]));
			    list_ptr++;
			} while (list_ptr < pointers_ptr);
		    }
		}
	    }
	}
    }
    return;
}

void
pointerroot_detail(name, direction, event)
    struct object  *name;
    Direction       direction;
    REF	    *event;
{
    struct object   pointers[LISTSIZE];
    register struct object *list_ptr, *pointers_ptr;
    struct object   cv;

    set_object_from_ref(&cv, CanvasUnderMouse);

    pointers_ptr = compute_ancestry(cv, pointers);
    pointers_ptr--;

    if (direction == Down) {
	do {
	    senddetailevent(event, getref(&pointers_ptr[-1]));
	    pointers_ptr--;
	} while (pointers_ptr > pointers);
    } else {
	list_ptr = pointers;
	do {
	    senddetailevent(event, getref(&list_ptr[0]));
	    list_ptr++;
	} while (list_ptr < pointers_ptr);
    }
    return;
}

void
send_detail_allroots(b)
struct corpus *b;
{
    REF cv, ev, newe;
    struct corpus *newb;

    for(cv = GlobalRoot->topchild; !is_ref_zero(cv);
 	  cv = ((RCANVAS) entity_addr(cv))->prev) {
	set_object_from_ref(&b->corpus.event.canvas, cv);
	object_incref(&b->corpus.event.canvas);
	newe = pnew(NO_POOL, event_type, 0);
	newb = corpus_of(newe);
	corpus_copy(event, newb, b);
	object_incref(&b->corpus.event.client_data);
	add_event_to_queue(newe, FALSE);
    } 
    return;
}

void
post_crossings(from, to, out_name, in_name, detailpointer, x, y, time, is_grab_event)
    struct object  *from, *to;
    struct object  *out_name, *in_name;
    int		detailpointer;
    fract	x, y;
    TimeStamp	time;
    int		is_grab_event;
{
    register struct object *entries_ptr, *exits_ptr;
    struct object   entries[LISTSIZE], exits[LISTSIZE];

    assert(from->type == null_type
	   || (from->type == name_type
	   && equal_object(from, &redistribute_keyword))
	   || from->type == xn_canvas_type);
    assert(to->type == null_type
	   || (to->type == name_type
	   && equal_object(to, &redistribute_keyword))
	   || to->type == xn_canvas_type);

    if (equal_object(from, to))
	return;
    exits_ptr = compute_ancestry(*from, exits);
    entries_ptr = compute_ancestry(*to, entries);

    while (entries_ptr > entries && exits_ptr > exits
	   && equal_object(&entries_ptr[-1], &exits_ptr[-1])) {
	entries_ptr--;
	exits_ptr--;
    }
    assert(entries[0].type == null_type
	   || exits[0].type == null_type
	   || (equal_object(&entries_ptr[0], &exits_ptr[0])
	   && (!equal_object(&entries_ptr[-1], &exits_ptr[-1])
	       || exits_ptr == exits
	       || entries_ptr == entries)));

    /*
     * Now both exits_ptr and entries_ptr point to least common ancestor
     * which may be null.
     */
    {
	register int    detail;
	register Direction direction;
	struct corpus *b, *newb;
	REF	     ev, newe;
	register struct object *list_ptr;

	ev = pnew(NO_POOL, event_type, 0);
	b = corpus_of(ev);
	set_typed_object(&b->corpus.event.action, integer_type);
	b->corpus.event.name = *out_name;
	b->corpus.event.loc_x = floorfr(x);
	b->corpus.event.loc_y = floorfr(y);
	b->corpus.event.time = time;
	b->corpus.event.grab_event = is_grab_event;
	if (from->type != xn_canvas_type || refcount_of(*from) > 0) {
	    b->corpus.event.client_data = *from;
	    object_incref(from);
	}
	if (exits[0].type == null_type) {    /* Null */
	    assert(exits == exits_ptr - 1);
	    direction = Across;
	    detail = DETAILNONE;
	} else if (exits[0].type == name_type) {    /* /ReDistribute */
	    assert(exits == exits_ptr - 1);
	    direction = Across;
	    detail = POINTERROOT;
	    /* 
	     * Oldfocus is PointerRoot so generate Out 
	     * events with detail Pointer on each window 
	     * from P up to and including P's root (in order)
	     */
	    if (detailpointer)
		pointerroot_detail(out_name, Up, &ev);
	} else if (exits_ptr != exits && entries_ptr != entries) {
	    direction = Across;
	    detail = NONLINEAR;
	    /*
	     * if P is an inferior of TO, generate out events on
	     * each window from P up to TO exclusive.
	     */
	    if (detailpointer)
		send_detailpointer(out_name, Down, from, to, &ev); 
	} else if (exits_ptr == exits) {
	    direction = Down;
	    detail = INFERIOR;
	    /*
	     * if P is an inferior of FROM, but P is not an
	     * inferior of TO or an ancestor of TO, generate out
	     * events on each window from P up to FROM exclusive
	     * Note: X Protocol says it's OK if P is same as TO 
	     */
	    if (detailpointer)
		send_detailpointer(out_name, Down, from, to, &ev);
	} else {
	    assert(entries_ptr == entries);
	    direction = Up;
	    detail = ANCESTOR;
	}
	/*
	 * the sending of out events can be disabled by sending in a
	 * null
	 */
	if (out_name->type != null_type) {
	    list_ptr = exits;
	    do {
		if (list_ptr->type != xn_canvas_type
		    || refcount_of(*list_ptr) > 0) {
		    int do_all_roots = FALSE;
		    assert(list_ptr->type == xn_canvas_type
			   || list_ptr == exits_ptr - 1);
		    b->corpus.event.action.value.integer = detail;
		    if (list_ptr->type == xn_canvas_type)
			b->corpus.event.canvas = *list_ptr;
		    else {
			/*
			 * X protocol requires that this event get
			 * delivered to every framebuffer so
			 * send first event to GlobalRoot and 
			 * set flag to handle all other fbs
			 */
			set_object_from_ref(&b->corpus.event.canvas,
					 global_root());
			do_all_roots = TRUE;
			assert(list_ptr == exits);
			assert(list_ptr == exits_ptr - 1);
		    }
		    object_incref(&b->corpus.event.canvas);
		    newe = pnew(NO_POOL, event_type, 0);
		    newb = corpus_of(newe);
		    corpus_copy(event, newb, b);
		    object_incref(&b->corpus.event.client_data);
		    add_event_to_queue(newe, FALSE);
		    if (do_all_roots) 
			send_detail_allroots(b);
		}
		detail = (direction == Across) ? NONLINEARVIRTUAL : VIRTUAL;
		list_ptr++;
	    } while (list_ptr < exits_ptr);
	    zero_ref(b->corpus.event.canvas);
	} else {
	    detail = (direction == Across) ? NONLINEARVIRTUAL : VIRTUAL;
	}

	/*
	 * In events can be disabled by sending in a null
	 */
	if (in_name->type != null_type) {
	    b->corpus.event.name = *in_name;
	    if (to->type != xn_canvas_type || refcount_of(*to) > 0) {
		if (b->corpus.event.client_data.type != null_type)
		    object_decref(&b->corpus.event.client_data);
		b->corpus.event.client_data = *to;
		object_incref(to);
	    }
	    for (list_ptr = entries_ptr - 1; list_ptr > entries; list_ptr--) {
		assert(list_ptr->type == xn_canvas_type);
		if (refcount_of(*list_ptr) > 0) {
		    b->corpus.event.action.value.integer = detail;
		    b->corpus.event.canvas = *list_ptr;
		    object_incref(list_ptr);
		    newe = pnew(NO_POOL, event_type, 0);
		    newb = corpus_of(newe);
		    corpus_copy(event, newb, b);
		    object_incref(&b->corpus.event.client_data);
		    add_event_to_queue(newe, FALSE);
		}
	    }
	    switch (entries[0].type) {
	    case xn_canvas_type:
		switch (direction) {
		case Across:
		    /*
		     * if P is an inferior of TO,
		     * generate in events on each window
		     * below TO down to P inclusive.
		     */
		    /*
		     * we want these events to be enqueued after 
		     * the last enter event
		     */
		    if (detailpointer) {
			b->corpus.event.time =
			       AddTimeStamps(&b->corpus.event.time, &time_1msec);
			send_detailpointer(in_name, Up, to, from, &ev);
			b->corpus.event.time = 
			      SubTimeStamps(&b->corpus.event.time, &time_1msec);
		    }
		    b->corpus.event.action.value.integer = NONLINEAR;
		    break;
		case Down:
		    b->corpus.event.action.value.integer = ANCESTOR;
		    break;
		case Up:
		    /*
		     * if P is an inferior of TO, but P
		     * is not FROM or an inferior of FROM
		     * or an ancestor of FROM, generate
		     * in events on each window below TO
		     * down to P inclusive.
		     */
		    if (detailpointer) {
			b->corpus.event.time =
			       AddTimeStamps(&b->corpus.event.time,&time_1msec);
			send_detailpointer(in_name, Up, to, from, &ev);
			b->corpus.event.time = 
		              SubTimeStamps(&b->corpus.event.time, &time_1msec);
		    }
		    b->corpus.event.action.value.integer = INFERIOR;
		    break;
		}
		b->corpus.event.canvas = entries[0];
		break;
	    case null_type:
		b->corpus.event.action.value.integer = DETAILNONE;
		send_detail_allroots(b);
		/* now do global_root */
		set_object_from_ref(&b->corpus.event.canvas, global_root());
		break;
	    case name_type:
	        /* 
	         * New focus is PointerRoot so generate In 
	         * events with detail Pointer on each window 
	         * from P's root down to and including P root (in order)
	         */
		if (detailpointer)
         	    pointerroot_detail(in_name, Down, &ev);
		b->corpus.event.action.value.integer = POINTERROOT;
		send_detail_allroots(b);
		/* now do global root */
		set_object_from_ref(&b->corpus.event.canvas, global_root());
		break;
	    default:
		assert(0);
	    }
	    object_incref(&b->corpus.event.canvas);
	    add_event_to_queue(ev, FALSE);
	} else {
	    decref(ev);
	}
    }
}



void
blockinputqueue(timeout)
    TimeStamp	   timeout;
{
    TimeStamp t;
    if (input_queue_lock.count < 0) {
	input_queue_lock.count = 1;
	input_queue_lock.timer = time_0;
#ifdef DEBUG
	Printf("Input lock count reset to 1 when a block operation followed a timeout.\n");
#endif
    } else {
	input_queue_lock.count++;
    }

    t = GetCurrentTime();
    timeout = AddTimeStamps(&timeout, &t);

    if (CompareTimeStamps(&timeout, &input_queue_lock.timer) == LATER)
	input_queue_lock.timer = timeout;
}


void
unblockinputqueue()
{
    if (input_queue_lock.count < 0)
	++input_queue_lock.count;
    else if (input_queue_lock.count > 0)
	--input_queue_lock.count;

    if (input_queue_lock.count == 0)
	input_queue_lock.timer = time_0;
}


int	     global_damage_interest;

/*
 * enqueue a damage event with no nucleus level optimizations.  Used when we
 * know that we need to enqueue one, but the interest tree may not be up to
 * date yet.
 */
void
really_enqueueDamageEvent(cvent)
    XNCANVAS	cvent;
{
    REF	     evt;
    register struct corpus *ev;
    REF	     canvas;

    assert(cvent->type == xn_canvas_type);
    assign_ref(canvas, cvent);
    if (!cs_hasdamagearea(canvas))
	return;
    if (!cs_retained(canvas) && !cs_mapped(canvas)) {
	/*
	 * Don't deliver damage messages on canvases that can't have
	 * any valid pixels
	 */
	cs_cleardamagearea(canvas);
	return;
    }
    if (cvent && !cvent->damage_in_q) {
	evt = pnew(NO_POOL, event_type, 0);
	if ((ev = corpus_of(evt)) == 0)
	    return;
	ev->corpus.event.name = damage_keyword;
	set_object_from_ref(&ev->corpus.event.canvas, canvas);
	incref(canvas);
	ev->corpus.event.time = currentTime;
	enqueueEvent(evt, FALSE);
	cvent->damage_in_q = 1;
    }
    return;
}


void
enqueueDamageEvent(cvent)
    XNCANVAS	cvent;
{
    REF	     canvas;

    assert(cvent->type == xn_canvas_type);
    assign_ref(canvas, cvent);
    if (global_damage_interest || !cv_interested_in(canvas, &damage_keyword)) {
#ifndef NEWS_ONLY
	if (xcs_x(canvas))
	    cs_cleardamagearea(canvas);
#endif
	return;
    }
    really_enqueueDamageEvent(cvent);
}

void
enqueueUnmapEvent(cvent, from_configure, indirect)
    XNCANVAS	cvent;
    int	     from_configure, indirect;
{
    REF	     evt, subevt;
    register struct corpus *ev, *subev;
    extern struct object unmapped_keyword, unviewable_keyword;
    extern struct object subunmapped_keyword, subunviewable_keyword;
    REF	     canvas;

    /*
     * REMIND: this is going to be turned off in cscript
     */
    if (indirect)
	return;

    assert(cvent->type == xn_canvas_type);
    assign_ref(canvas, cvent);

    if (cv_interested_in(canvas, &unmapped_keyword)) {
	evt = pnew(NO_POOL, event_type, 0);
	if ((ev = corpus_of(evt)) == 0)
	    return;
	ev->corpus.event.name = unmapped_keyword;
	set_typed_entity_object(&ev->corpus.event.action, xn_canvas_type, cvent);
	incref(canvas);
	set_boolean_object(&(ev->corpus.event.client_data),
		   from_configure != 0);
	ev->corpus.event.time = currentTime;
	set_object_from_ref(&ev->corpus.event.canvas, canvas);
	incref(canvas);
	enqueueX11Event(evt, FALSE);
    }
    /*
     * need a second event for the parent
     */
    if (cv_interested_in(cs_parent(canvas), &subunmapped_keyword)) {
	subevt = pnew(NO_POOL, event_type, 0);
	subev = corpus_of(subevt);
	subev->corpus.event.name = subunmapped_keyword;
	set_object_from_ref(&subev->corpus.event.action, canvas);
	incref(canvas);
	set_boolean_object(&(subev->corpus.event.client_data),
		   from_configure != 0);
	subev->corpus.event.time = currentTime;
	set_object_from_ref(&subev->corpus.event.canvas, cs_parent(canvas));
	incref(cs_parent(canvas));
	enqueueX11Event(subevt, FALSE);
    }
    CheckCrossings(lastEventTime);
}

void
enqueueGravityEvent(cvent)
    XNCANVAS	cvent;
{
    REF	     evt, subevt;
    register struct corpus *ev, *subev;
    extern struct object gravity_keyword, subgravity_keyword;
    REF	     canvas;

    assert(cvent->type == xn_canvas_type);
    assign_ref(canvas, cvent);
    evt = pnew(NO_POOL, event_type, 0);
    if ((ev = corpus_of(evt)) == 0)
	return;
    ev->corpus.event.name = gravity_keyword;
    set_typed_entity_object(&ev->corpus.event.action, xn_canvas_type, cvent);
    incref(canvas);
    ev->corpus.event.time = currentTime;

    /*
     * need second event for the parent
     */
    subevt = pnew(NO_POOL, event_type, 0);
    if (subev = corpus_of(subevt)) {
	event_copy(&subevt, &evt);
	subev->corpus.event.name = subgravity_keyword;
	set_object_from_ref(&subev->corpus.event.canvas, cs_parent(canvas));
	object_incref(&subev->corpus.event.canvas);
	enqueueEvent(subevt, FALSE);
    }
    set_object_from_ref(&ev->corpus.event.canvas, canvas);
    incref(canvas);
    enqueueX11Event(evt, FALSE);
}

void
enqueueVisibilityEvent(cvent, state)
    XNCANVAS	cvent;
    enum visibility state;
{
    REF	     evt;
    register struct corpus *ev;
    extern struct object obscured_keywords[];
    extern struct object visibility_keyword;

    assert(cvent->type == xn_canvas_type);
    evt = pnew(NO_POOL, event_type, 0);
    if ((ev = corpus_of(evt)) == 0)
	return;
    ev->corpus.event.name = visibility_keyword;
    assign_ref(ev->corpus.event.canvas, cvent);
    object_incref(&ev->corpus.event.canvas);
    assert(canvas_get_visibility(cvent) >= Unobscured
	   && canvas_get_visibility(cvent) <= Totally_Obscured);
    ev->corpus.event.action = obscured_keywords[(unsigned) state];
    ev->corpus.event.time = currentTime;
    enqueueX11Event(evt, FALSE);
}

enqueueSubstructureRedirectEvent(cvent, flag)
     XNCANVAS	cvent;
     int flag;
{
  REF	     evt;
  register struct corpus *ev;
  extern struct object substruct_redirect_object;

  assert(cvent->type == xn_canvas_type);
  evt = pnew(NO_POOL, event_type, 0);
  if ((ev = corpus_of(evt)) == 0)
    return;
  ev->corpus.event.name = substruct_redirect_object;
  assign_ref(ev->corpus.event.canvas, cvent);
  object_incref(&ev->corpus.event.canvas);

  set_boolean_object(&(ev->corpus.event.action), flag);

  ev->corpus.event.time = currentTime;

  enqueueEvent(evt, FALSE);
}

enqueueResizeRedirectEvent(cvent, flag)
     XNCANVAS	cvent;
     int flag;
{
  REF	     evt;
  register struct corpus *ev;
  extern struct object resize_redirect_object;

  assert(cvent->type == xn_canvas_type);
  evt = pnew(NO_POOL, event_type, 0);
  if ((ev = corpus_of(evt)) == 0)
    return;
  ev->corpus.event.name = resize_redirect_object;
  assign_ref(ev->corpus.event.canvas, cvent);
  object_incref(&ev->corpus.event.canvas);

  set_boolean_object(&(ev->corpus.event.action), flag);

  ev->corpus.event.time = currentTime;

  enqueueEvent(evt, FALSE);
}


#ifdef DEBUG
#ifdef    notdef
static char     nolabel[] = "", alabel[] = "add: ", rlabel[] = "rem: ";
#endif	/* notdef */

p_obj(label, obj)
    char	   *label;
    struct object  *obj;
{
    struct corpus  *b;

    Printf(label);
    if (ref_has_entity(getref(obj))) {
	b = corpus_of(*obj);
	if (get_type(obj) != b->type) {
	    Printf("*obj/corpus mismatch*");
	    return;
	}
    }
    switch (obj->type) {
    case null_type:
	Printf("null");
	break;
    CasePackedarrayType:
    CaseArrayType:
	Printf("%c0X%x%c", (obj->executable ? '{' : '['),
	       b, (obj->executable ? '}' : ']'));
	break;
    case dictionary_type:
	Printf("dict[0X%x]", b);
	break;
    case name_type:{
	    struct name_data *kwd = (struct name_data *) entity_addr(obj);
	    Printf("/%s", kwd->namelen, kwd->name);
	    break;
	}
    case event_type:
	Printf("event(0x%x)", b);
	break;
    default:
	Printf("0x%x");
    }
}

p_event(e)
    struct corpus  *e;
{
    Printf("ev(%x): ", e);
    if (e)
	if (e->type != event_type) {
	    Printf("not an event\n");
	    return;
	}
    Printf("refs: %d time: [%d %d] ser: %d [%d %d] cv: 0X%x proc: 0X%x ",
	   e->refcount,
	   e->corpus.event.time.wsec,
	   e->corpus.event.time.fsec,
	   e->corpus.event.serial,
	   e->corpus.event.loc_x,
	   e->corpus.event.loc_y,
	   entity_addr(e->corpus.event.canvas),
	   entity_addr(e->corpus.event.process));
    if (e->corpus.event.is_interest)
	Printf("%s interest, priority %d ",
	       e->corpus.event.is_exclusive ? "excl." : "",
	       e->corpus.event.priority);
    Printf("\n");
    p_obj("\tname", &e->corpus.event.name);
    p_obj(" action", &e->corpus.event.action);
    p_obj(" c_data", &e->corpus.event.client_data);
    Printf("\n");
}

p_q()
{
    register struct corpus *e;

    Printf("queue: %x\n", eventq);
    for (e = corpus_of(eventq); e; e = corpus_of(e->corpus.event.next))
	p_event(e);
    Printf("\n");
}

check_q()
{
    register struct corpus *e = corpus_of(eventq);

    while (e) {
	if (e->refcount <= 0) {
	    Printf("eventq contains freed event!\n");
	    abort();
	}
	if (e->type != event_type) {
	    Printf("eventq contains non-event!\n");
	    abort();
	}
	if (corpus_of(e->corpus.event.next) == e) {
	    Printf("eventq cycle!\n");
	    abort();
	}
	e = corpus_of(e->corpus.event.next);
    }
}

#endif		/* DEBUG */

free_event_queue(ee)
    register struct execution_environment *ee;
{
    struct corpus  *e;
    REF	     next;
    while (e = corpus_of(ee->eq_head)) {

        if (!is_ref_zero(e->corpus.event.inter)
	    && corpus_of(e->corpus.event.inter)->corpus.event.sync)
	    unblockinputqueue();
        if (equal_object(&e->corpus.event.name, &damage_keyword)
	    && !is_ref_zero(e->corpus.event.canvas))
	    ((XNCANVAS) entity_addr(e->corpus.event.canvas))->damage_in_q = 0;
        next = e->corpus.event.next;
        decref(ee->eq_head);
        ee->eq_head = next;
    }
}


enum error_type
get_EventQueue_as_object(ee, value)
    register struct execution_environment *ee;
    register struct object *value;
{
    register struct corpus *p;
    register struct corpus *c;
    struct object  *dst;
    REF	     event;
    int	     length;

    if (ee->process_state == dead_process) {
	clear_object(value);
	return no_error_code;
    }

    p = corpus_of(ee->eq_head);

    if (p == NULL)
	length = 0;
    else if (ee->eq_tail == p)
	length = 1;
    else
	for (length = 0; p; p = corpus_of(p->corpus.event.next))
	    length++;

    c = new_composite(current_pool, value, array_type, length, (char *) NULL);

    if (c == NULL)
	return VMerror_error_code;

    assert(is_array_type(value->type));

    /* REMIND: add assert back after other access changes are in */
    /*
    assert c is writeable.
    */

    dst = c->corpus.array.objects + value->value.subarray.start;

    event = ee->eq_head;
    while (p = corpus_of(event)) {
	    incref(event);
	    set_object_from_ref(dst, event);
	    dst++;
	    event = p->corpus.event.next;
    }

    return no_error_code;
}


event_inc_refs(ref)
    REF	    *ref;
{
    register struct corpus *evc = corpus_of(*ref);
    if (evc != 0) {
	INCREF(evc->corpus.event.action);
	INCREF(evc->corpus.event.canvas);
	INCREF(evc->corpus.event.client_data);
	INCREF(evc->corpus.event.inter);
	INCREF(evc->corpus.event.kstate);
	INCREF(evc->corpus.event.name);
	INCREF(evc->corpus.event.process);
	INCREF(evc->corpus.event.runnable_match);
    }
}

event_dec_refs(ref)
    REF	    *ref;
{
    register struct corpus *evc = corpus_of(*ref);
    if (evc) {
	assert(!evc->corpus.event.is_interest);
	DECREF(getref(&evc->corpus.event.action));
	DECREF(getref(&evc->corpus.event.canvas));
	DECREF(getref(&evc->corpus.event.client_data)); 
	DECREF(evc->corpus.event.inter);
	DECREF(evc->corpus.event.kstate);
	DECREF(getref(&evc->corpus.event.name));
	DECREF(evc->corpus.event.process);
	DECREF(getref(&evc->corpus.event.runnable_match));
    }
}


void
initialize_input()
{
    assign_ref(current_keystate,
	   new_composite(NO_POOL, (struct object *) 0,
		 array_type, 0, (char *) NULL));

    any_keyword = new_name_from_str("AnyValue");
    enter_keyword = new_name_from_str("EnterEvent");
    exit_keyword = new_name_from_str("ExitEvent");
    exec_keyword = new_name_from_str("exec");
    compressevents_keyword = new_name_from_str("CompressEvents");

#ifdef    DEBUG
    sysout = psio_stdout;
    syserr = psio_stderr;
#endif		/* DEBUG */

    global_damage_interest = 0;
}
