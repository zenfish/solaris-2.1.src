#ident "@(#)interest.c	24.11 91/07/07 LIBNUCLEUS SMI"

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

#include <sys/time.h>
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <nucleus/canvas.h>
#include <nucleus/account.h>
#include <X11/X.h>
#include <X11server/input.h>

extern void really_enqueueDamageEvent();
extern int global_damage_interest;

/*
 * interest (event) handling code
 */

unsigned int
match_type(obj)
    register struct object *obj;
{
    extern struct object any_keyword;

    switch (obj->type) {
      case null_type:
	return SimpleAnyMatch;
      case name_type:
	return equal_object(obj, &any_keyword) ? SimpleAnyMatch : DirectMatch;
      CaseArrayType:{
	register int    st = obj->value.subarray.start;
	register int    ln = obj->value.subarray.length;
	register struct corpus *ar = corpus_of(*obj);
	while (ln-- > st) {
	    if (equal_object(&ar->corpus.array.objects[ln], &any_keyword))
		return SimpleAnyMatch;
	}
	return DirectMatch;
      }
      case dictionary_type:
	return (FindObjectInDict(any_keyword, dict_of(*obj)) ?
		DictAnyMatch : DirectMatch);
    }
    return DirectMatch;
}

#ifdef DEBUG

/*
 * walk a canvas interest list
 */
check_il(il)
    EvConsCell *il;
{
    while (il) {
	if (!il->interest) {
	    Printf("Interest list contains non-existent interest!\n");
	    abort();
	}
	if (il->interest->refcount <= 0) {
	    Printf("interest list contains freed event!\n");
	    abort();
	}
	switch(il->interest->type) {
	    case event_type:
		if (!((struct corpus *)il->interest)->corpus.event.is_interest){
		    Printf("interest list contains non-interest!\n");
		    abort();
		}
		break;
	    case x_interest_type:
		break;
	    default:
		Printf("interest list contains non-event!\n");
		abort();
	}
	il = il->next;
    }
}

#endif



/*
 * event [process] /expressinterest --
 *
 * Given an event, express interest in the event for the given process
 * (defaults to the process already in the event or currentprocess if none
 * is defined).  If someone has already expressed interest in the event,
 * pop it off the stack and return (no errors generated).
 */

void
insert_new_interest(ev, cv, ee, rebuild_tree)
    register struct corpus *ev;
    REF cv;
    struct execution_environment *ee;	/* needed only for pool */
    int rebuild_tree;
{
    XNCANVAS cvent;
    register EvConsCell **il, *newcell;

    assert(cv.type == xn_canvas_type);
    if (cs_isoverlay(cv)) {
	cv = cs_parent(cv);
	ev->corpus.event.pre_child = 1;
	assert(!cs_isoverlay(cv));
    }

    cvent = (XNCANVAS) entity_addr(cv);

    if (ev->corpus.event.pre_child)
	il = &cvent->preInterest;
    else
	il = &cvent->postInterest;

    while (*il) {
	if ((*il)->interest->type == event_type) {
	    struct corpus *inter;
	    inter = (struct corpus *)(*il)->interest;
	    if ((inter->corpus.event.priority < ev->corpus.event.priority)
		|| (inter->corpus.event.priority == ev->corpus.event.priority
		    && inter->corpus.event.is_exclusive
		    	<= ev->corpus.event.is_exclusive))
		break;
	} else {
	    XInterest *inter;
	    inter = (XInterest *)(*il)->interest;
	    assert(inter->type == x_interest_type);
	    if ((inter->priority < ev->corpus.event.priority)
		|| (inter->priority == ev->corpus.event.priority
		    && inter->is_exclusive
		    	<= ev->corpus.event.is_exclusive))
		break;
	}
	il = &(*il)->next;
    }

    newcell = (EvConsCell *) palloc(ee->private_pool, sizeof(EvConsCell));
    MA_create(interpreter_family, event_cons_cell, sizeof(EvConsCell));
    newcell->next = *il;
    *il = newcell;
    newcell->interest = (ENTITY *)ev;
    newcell->serial = 0;

    if (rebuild_tree)
        buildCanvasMasks(cv, TRUE, (ENTITY *)ev);

    if (ev->corpus.event.damage_interest && cs_hasdamagearea(cv))
	really_enqueueDamageEvent(cvent);
}


/*
 * Assume is_queued and is_interest are both false.
 *
 * NOTE!!!  Change in refcounting characteristics:
 *
 * tangle_event decrefs the the process that the event refers
 * to, and increfs the event.  In other words, the references from
 * the event to its process get reversed (so that the
 * process refers to the interest).
 */
void
tangle_event(ee, ev)
    register struct execution_environment *ee;
    register struct corpus *ev;
{
    register int i;
    int stop;
    struct object cvobj;
    struct object *cvlist;

    assert(ev->type == event_type);
    assert(!ev->corpus.event.is_interest);
    assert(!ev->corpus.event.is_queued);

    assert(ee->process_state != zombie_process && ee->process_state != dead_process);

    ev->corpus.event.is_interest = 1;
    ev->corpus.event.serial = 0;
    ev->corpus.event.name_match = match_type(&ev->corpus.event.name);
    ev->corpus.event.action_match = match_type(&ev->corpus.event.action);

    addInterestBackptr(ev, &ev->corpus.event.name);
    addInterestBackptr(ev, &ev->corpus.event.action);
    addInterestBackptr(ev, &ev->corpus.event.canvas);
    /*
     * This call needs to be after we set the is_interest bit
     */
    if (!ev->corpus.event.validMatchMask)
	setEventMatchMask(ev, TRUE, TRUE);
    ev->corpus.event.validMatchMask = TRUE;

    switch(ev->corpus.event.name.type) {
	case name_type:
	    if (equal_object(&ev->corpus.event.name, &damage_keyword))
		ev->corpus.event.damage_interest = 1;
	    break;
	CaseArrayType: {
		int i;
		struct object *ob =
			corpus_of(ev->corpus.event.name)->corpus.array.objects;
		for(i = ev->corpus.event.name.value.subarray.start;
		  i < (int)ev->corpus.event.name.value.subarray.length;
		  i++) {
		    if (equal_object(&damage_keyword, ob + i)) {
			ev->corpus.event.damage_interest = 1;
			break;
		    }
		}
	    }
	    break;
	case dictionary_type:
	    if (FindObjectInDict(damage_keyword,
			dict_of(ev->corpus.event.name)) != 0)
		ev->corpus.event.damage_interest = 1;
	    break;
    }

    /*
     * the interests reference to the process is not counted.  So, if this
     * event has a reference to a process, remove it.  Make the interest
     * now point at the process that is expressing interest, but don't incref
     * the process.  Remember, the reference from the canvas and the process
     * TO the event are counted.
     */
    if (!is_ref_zero(ev->corpus.event.process))
	decref(ev->corpus.event.process);
    assign_ref(ev->corpus.event.process, ee);
    ev->corpus.event.next = ee->interests;
    /*
     * we always want this to be a hard reference
     */
    assign_ref(ee->interests, ev);
    incref(ee->interests);

    /*
     * now add this interest to the canvas(es) interest list.
     */
    cvobj = ev->corpus.event.canvas;
    switch (cvobj.type) {
	case xn_canvas_type:
	    insert_new_interest(ev, getref(&cvobj), ee, TRUE);
#ifdef DEBUG
	    check_il(((XNCANVAS) corpus_of(cvobj))->preInterest);
	    check_il(((XNCANVAS) corpus_of(cvobj))->postInterest);
#endif
	    break;
	CaseArrayType:
	    cvlist = corpus_of(cvobj)->corpus.array.objects;
	    stop = cvobj.value.subarray.length;
	    for (i = cvobj.value.subarray.start; i < stop; i++) {
		if (cvlist[i].type == xn_canvas_type) {
		    insert_new_interest(ev, getref(cvlist + i), ee, TRUE);
#ifdef DEBUG
		    check_il(((XNCANVAS) corpus_of(cvlist[i]))->preInterest);
		    check_il(((XNCANVAS) corpus_of(cvlist[i]))->postInterest);
#endif
		}
	    }
	    break;
	case dictionary_type: {
	    DictEnumState es;
	    struct object key;
	    struct object value;

	    REF cv;

	    es = DictEnumInit(dict_of(cvobj));

	    while(DictEnumNext(&key, &value, &es)) {
		cv = *((REF *) &key);
		if (cv.type == xn_canvas_type) {
		    insert_new_interest(ev, cv, ee, TRUE);
#ifdef DEBUG
		    check_il(((XNCANVAS)entity_addr(cv))->preInterest);
		    check_il(((XNCANVAS)entity_addr(cv))->postInterest);
#endif
		}
	    }

	    break;
	}
	case null_type:
	    ev->corpus.event.pre_child = 1;
	    /* Fall through */
	default:
	    insert_new_interest(ev, global_root(), ee, TRUE);
#ifdef DEBUG
	    check_il(((XNCANVAS) entity_addr(global_root()))->preInterest);
	    check_il(((XNCANVAS) entity_addr(global_root()))->postInterest);
#endif
	    break;
    }
    if (ev->corpus.event.damage_interest && ev->corpus.event.pre_child)
       global_damage_interest++;
}


void
remove_old_interest(e, cv, rebuild_tree)
    ENTITY *e;
    REF cv;
    int rebuild_tree;
{
    register EvConsCell **il;
    EvConsCell *old;
#ifdef DEBUG
    int found = 0;
#endif

    if (e->type == event_type && ((struct corpus *)e)->corpus.event.pre_child) {
	if (cs_isoverlay(cv)) {
	    cv = cs_parent(cv);
	}
	il = &((XNCANVAS) entity_addr(cv))->preInterest;
    } else {
	assert(!cs_isoverlay(cv));
	il = &((XNCANVAS) entity_addr(cv))->postInterest;
    }

    while (*il) {
	if ((*il)->interest == e) {
	    old = *il;
	    *il = (*il)->next;
	    pfree(old);
	    MA_destroy(interpreter_family, event_cons_cell, sizeof(EvConsCell));
	    if (rebuild_tree)
		buildCanvasMasks(cv, FALSE, e);
#ifdef DEBUG
	    found = 1;
#endif
	    break;
	}
	il = &(*il)->next;
    }
    assert(found);
}


void
untangle_event(e)
    struct corpus *e;
{
    register struct execution_environment *ee;
    register REF *il;
    register struct corpus *ilc;
    REF evt;
    struct object *cvlist, cvobj;
    int stop, i;

    assert(e->type == event_type);
    assert(!e->corpus.event.is_queued);
    assert(e->corpus.event.is_interest);

    assign_ref(evt, e);
    ee = (struct execution_environment *) entity_addr(e->corpus.event.process);
    il = &ee->interests;
    assert(corpus_of(*il) != 0);

    /* Remove from process' interest list */
    for (; (ilc = corpus_of(*il)); il = &ilc->corpus.event.next) {
	if (ilc == e) {
	    *il = e->corpus.event.next;
	    break;
	}
    }

    /*
     * NOTE: The reference from the process to the event was counted
     * while the event was an interest.  Now that it is not an interest,
     * the reference from the event to the process is counted.  So,
     * we are going to incref the process.  Whoever calls this routine
     * should now destroy (or do whatever with) the event (assuming that
     * there are any more references to it).   For example, the 
     * revokeinterest primitive destroys the event.
     * Free_process does nothing, because there is no other reference
     * to the event (i.e. the object_decref a couple of lines down from
     * here destroys it).
     *
     * But (and this is important!), incref'ing the process when it
     * is in the middle of being destroyed will cause a cycle.  So,
     * check for a dead or zombie process (no process group), and if so,
     * just null the process field of the event.
     */
    if (ee->pgnext == 0) {
	zero_ref(e->corpus.event.process);
    } else {
	incref(e->corpus.event.process);
    }

    assert(corpus_of(*il) == corpus_of(e->corpus.event.next));
    zero_ref(e->corpus.event.next);

    if (e->corpus.event.damage_interest && e->corpus.event.pre_child)
	global_damage_interest--;

    /*
     * now clear interest off of canvas interest lists
     */
    cvobj = e->corpus.event.canvas;
    switch (cvobj.type) {
	case null_type:
	    remove_old_interest((ENTITY *)e, global_root(), TRUE);
	    break;
	case xn_canvas_type:
	    remove_old_interest((ENTITY *)e, getref(&cvobj), TRUE);
	    break;
	CaseArrayType:
	    cvlist = corpus_of(cvobj)->corpus.array.objects;
	    stop = cvobj.value.subarray.length;
	    for (i = cvobj.value.subarray.start; i < stop; i++) {
		if (cvlist[i].type == xn_canvas_type) {
		    remove_old_interest((ENTITY *)e, getref(&cvlist[i]), TRUE);
		}
	    }
	    break;
	case dictionary_type: {
	    struct object key;
	    struct object value;
	    DictEnumState es;
	    REF cv;

	    es = DictEnumInit(dict_of(cvobj));

	    while(DictEnumNext(&key, &value, &es)) {
		cv = *((REF *) &key);
		if (cv.type == xn_canvas_type) {
		    remove_old_interest((ENTITY *)e, cv, TRUE);
		}
	    }
	    break;
	}
	default:
	    assert(0);
    }

    removeInterestBackptr(e, &e->corpus.event.name);
    removeInterestBackptr(e, &e->corpus.event.action);
    removeInterestBackptr(e, &e->corpus.event.canvas);
    e->corpus.event.is_interest = FALSE;
    e->corpus.event.validMatchMask = FALSE;
    if (corpus_of(ee->interests) == NULL && ee->process_state == event_wait) {
        unhook_process(ee);
        ee->process_state = runnable_process;
	enqueue_runnable(ee, TRUE);
    }
    decref(evt);
}


void
initialize_interest()
{
}

