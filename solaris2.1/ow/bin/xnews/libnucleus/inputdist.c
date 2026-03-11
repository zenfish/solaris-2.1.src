#ident "@(#)inputdist.c	24.15 92/01/27 LIBNUCLEUS SMI"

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
#include <NeWS/input.h>
#include <nucleus/canvas.h>
#include <nucleus/account.h>
#include <X11/X.h>
#include <X11server/input.h>

/*
 * This code is responsible for the maintenence and manipulation of
 * match masks on events, interests, and the canvas hierarchy.
 */

/*
 * the size increment by which dict and array backptr arrays get realloc'ed.
 * In units of pointers size.
 */
#define BACKSIZEINC	4


/*
 * Local structures
 */
    
/*
 * Bit location hash tables; these are dictionaries that associate a
 * specific value with an integer (bit offset).
 */
DICT *namematch_dict;
DICT *actionmatch_dict;

/* /Name and /Action */
struct object nameKwd, actionKwd;

/* /AnyValue */
static struct object anyvalue_obj;		/* REMIND: this is redundant */

/*
 * externs
 */
unsigned int match_type(/* struct object * */);

void insert_new_interest();
void remove_old_interest();



/*
 * Given a value, a dictionary from which to find the associated bit offset,
 * and a match mask to manipulate, add the appropriate bit to the match mask.
 */
void
add_match_bit(value, dict, mask)
    register struct object *value;
    register DICT *dict;
    register MatchMask *mask;
{
    switch(value->type) {
	case null_type:
	    M_SET(NULLBIT, mask);
	    break;

	/*
	 * special case for keyboard device values
	 */
	case integer_type:
	    if ( value->value.integer >= DEVIDKBD
	      && value->value.integer <= DEVIDKBD + 0xFF) {
		M_SET(KBDBIT, mask);
		break;
	    }
	    /* Fall through */

        case name_type: {
	    register struct object *bit;

            bit = FindObjectInDict(*value, dict);
            if (bit) {
                /* bit offset found; set mask */
                assert(bit->type == integer_type);
                M_SET(bit->value.integer, mask);
                return;
            }
	    /* bit offset not found; fall through to default case */
	}
	/* Fall through */

	default:
	    M_SET(OTHER, mask);
	    break;
    }
    return;
}


/*
 * Set the bit fields in an interest's match masks.  Iterate through
 * dictionaries and arrays, adding match bits as necessary.
 *
 * NOTE: doesn't handle wildcards in the /Name or /Action fields!  This
 * is assumed to have been trapped already (see setEventMatchMask()).
 */
static void
set_interest_mask(value, dict, mask)
    struct object *value;
    register DICT *dict;
    register MatchMask *mask;
{
    register int i, size;

    switch(value->type) {
	case dictionary_type: {
	    DictEnumState es;
	    struct object key;
	    struct object val;

	    es = DictEnumInit(dict_of(*value));

	    while(DictEnumNext(&key, &val, &es)) {
		if (key.type != null_type)
		    add_match_bit(&key, dict, mask);
	    }

	    break;
	}
	CaseArrayType: {
	    register struct object *obj;
	    size = value->value.subarray.length;
	    for(i = 0, obj = corpus_of(*value)->corpus.array.objects
		      + value->value.subarray.start;
		i < size;
		obj++, i++)
		    add_match_bit(obj, dict, mask);
	    }
	    break;
	default:
	    add_match_bit(value, dict, mask);
	    break;
    }
    return;
}



/*
 * Set the appropriate match masks in the event.  Does not rebuild the
 * canvas match tree in any case.
 */
void
setEventMatchMask(event, name, action)
    register struct corpus *event;
    int name, action;
{
    /* clear the masks */
    if (name)
        M_ZEROALL(&event->corpus.event.nameMask);
    if (action)
        M_ZEROALL(&event->corpus.event.actionMask);

    /*
     * if this is an interest, we have to treat dicts, arrays and nulls
     * quite differently than if it is not.
     */
    if (event->corpus.event.is_interest) {
	if (name) {
	    /* name */
    	    if (event->corpus.event.name_match == DirectMatch) {
	        assert(event->corpus.event.name.type != null_type);
	        set_interest_mask(&event->corpus.event.name, namematch_dict,
				&event->corpus.event.nameMask);
            } else {
	        assert(event->corpus.event.name.type == null_type
		    || event->corpus.event.name.type == name_type
		    || is_array_type(event->corpus.event.name.type)
		    || event->corpus.event.name.type == dictionary_type);
	        M_SETALL(&event->corpus.event.nameMask);
	    }
	}

	if (action) {
            /* action */
            if (event->corpus.event.action_match == DirectMatch) {
	        assert(event->corpus.event.action.type != null_type);
	        set_interest_mask(&event->corpus.event.action,actionmatch_dict,
				&event->corpus.event.actionMask);
            } else {
	        assert(event->corpus.event.action.type == null_type
		    || event->corpus.event.action.type == name_type
		    || is_array_type(event->corpus.event.action.type)
		    || event->corpus.event.action.type == dictionary_type);
	        M_SETALL(&event->corpus.event.actionMask);
	    }
	}
    } else {
	if (name) {
            /* name */
	    add_match_bit(&event->corpus.event.name, namematch_dict,
				&event->corpus.event.nameMask);
	}
	if (action) {
	    /* action */
	    add_match_bit(&event->corpus.event.action, actionmatch_dict,
				&event->corpus.event.actionMask);
	}
    }
    return;
}


/*
 * Rebuild the canvas post-child match masks for all children of this canvas.
 * Recursive routine.
 */
static void
rebuildChildAncesMasks(canvas)
    REF canvas;
{
    register XNCANVAS cv, childcv;
    REF child;

    cv = (XNCANVAS) entity_addr(canvas);

    /* iterate over the children */
    child = cs_topchild(canvas);
    while (child.type != null_type) {
	childcv = (XNCANVAS) entity_addr(child);
	M_BITOR(&childcv->ancesPostName,
		&cv->ancesPostName,
		&cv->postName);
	M_BITOR(&childcv->ancesPostAction,
		&cv->ancesPostAction,
		&cv->postAction);
	rebuildChildAncesMasks(child);
	child = cs_prev(child);
    }
    return;
}

/*
 * 'canvas' has been reparented.  Its old parent is 'oldParent'.  Update
 * its masks.
 */
void
reparentCanvasMasks(canvas, oldParent)
    REF canvas, oldParent;
{
    XNCANVAS parent = (XNCANVAS)entity_addr(cs_parent(canvas));
    XNCANVAS cv = (XNCANVAS)entity_addr(canvas);

    M_BITOR(&cv->ancesPostName, &parent->ancesPostName, &parent->postName);
    M_BITOR(&cv->ancesPostAction,&parent->ancesPostAction,&parent->postAction);
    rebuildChildAncesMasks(canvas);
    return;
}


/*
 * build masks for this canvas.  If the masks change from their current
 * state, we have to update the parents of the canvas.  A Null REF means
 * operate on the global root.  Addition should be true when another
 * interest has been added to this canvas (used to optimize the tree
 * update).
 */
void
buildCanvasMasks(canvas, addition, interest)
    REF canvas;
    int addition;
    ENTITY *interest;
{
    register XNCANVAS cv;
    EvConsCell *il;

    assert(canvas.type == null_type || canvas.type == xn_canvas_type);
    assert(!addition
      || interest->type == event_type
      || interest->type == x_interest_type);

    if (canvas.type == null_type)
	canvas = global_root();
    cv = (XNCANVAS) entity_addr(canvas);

    if (interest->type == event_type
      && ((struct corpus *)interest)->corpus.event.pre_child) {
        if (addition) {
	    M_BITOR(&cv->preName, &cv->preName,
			&((struct corpus *)interest)->corpus.event.nameMask);
	    M_BITOR(&cv->preAction, &cv->preAction,
			&((struct corpus *)interest)->corpus.event.actionMask);
	} else {
            M_ZEROALL(&cv->preName);
            M_ZEROALL(&cv->preAction);
            il = cv->preInterest;
            while (il) {
		if (il->interest->type == event_type) {
		    struct corpus *ilc;
		    ilc = (struct corpus *)il->interest;
		    assert(ilc->type==event_type
			&& ilc->corpus.event.is_interest);
	            M_BITOR(&cv->preName,
		        &cv->preName, &ilc->corpus.event.nameMask);
	            M_BITOR(&cv->preAction,
		        &cv->preAction, &ilc->corpus.event.actionMask);
		} else {
		    XInterest *ilc;
		    ilc = (XInterest *) il->interest;
		    assert(ilc->type == x_interest_type);
	            M_BITOR(&cv->preName,
		        &cv->preName, &ilc->nameMask);
	            M_BITOR(&cv->preAction,
		        &cv->preAction, &ilc->actionMask);
		}
	        il = il->next;
            }
	}
    } else {
        if (addition) {
	    if (((struct corpus *)interest)->type == event_type) {
		M_BITOR(&cv->postName, &cv->postName,
			&((struct corpus *)interest)->corpus.event.nameMask);
		M_BITOR(&cv->postAction, &cv->postAction,
			&((struct corpus *)interest)->corpus.event.actionMask);
	    } else {
		M_BITOR(&cv->postName, &cv->postName,
			&((XInterest *)interest)->nameMask);
		M_BITOR(&cv->postAction, &cv->postAction,
			&((XInterest *)interest)->actionMask);
	    }
	} else {
            M_ZEROALL(&cv->postName);
            M_ZEROALL(&cv->postAction);
            il = cv->postInterest;
            while (il) {
		if (il->interest->type == event_type) {
		    struct corpus *ilc;
		    ilc = (struct corpus *)il->interest;
		    assert(ilc->type==event_type
			&& ilc->corpus.event.is_interest);
	            M_BITOR(&cv->postName,
		        &cv->postName, &ilc->corpus.event.nameMask);
	            M_BITOR(&cv->postAction,
		        &cv->postAction, &ilc->corpus.event.actionMask);
		} else {
		    XInterest *ilc;
		    ilc = (XInterest *)il->interest;
		    assert(ilc->type == x_interest_type);
	            M_BITOR(&cv->postName,
		        &cv->postName, &ilc->nameMask);
	            M_BITOR(&cv->postAction,
		        &cv->postAction, &ilc->actionMask);
		}
	        il = il->next;
            }
	}
    }

    rebuildChildAncesMasks(canvas);

    return;
}


/*
 * Initialize a new canvas with the correct match masks (post-child info).
 */
void
newCanvasMasks(canvas)
    REF canvas;
{
    register XNCANVAS cv, cvparent;
    
    assert(canvas.type == xn_canvas_type);
    cv = (XNCANVAS) entity_addr(canvas);
    cvparent = (XNCANVAS) entity_addr(cs_parent(canvas));

    M_BITOR(&cv->ancesPostName,
		&cvparent->postName,
		&cvparent->ancesPostName);
    M_BITOR(&cv->ancesPostAction,
		&cvparent->postAction,
		&cvparent->ancesPostAction);

    return;
}





/*
 * the following three routines are used to maintain a list of pointers
 * from arrays and dictionaries to interests.  This list is used
 * to detect changes to arrays and dictionaries that invalidate
 * the input speedup bitmaps cached on canvases.
 *
 * these arrays have the number of active pointers in slot zero.  They
 * are guarenteed to have an allocated size of some multiple of BACKSIZEINC,
 * so we don't have to store the allocation length anywhere (just the number
 * of actively used slots).
 */




static REF *invalid_canvases;
static int num_invalid_canvases;
static int invalid_canvases_size;

static int
grow_invalid_list(inc)
    int inc;
{
    if (num_invalid_canvases + inc >= invalid_canvases_size) {
	if (invalid_canvases) {
	    invalid_canvases_size += inc + invalid_canvases_size;
	    invalid_canvases = (REF *) prealloc((char *) invalid_canvases,
			invalid_canvases_size * sizeof(REF));
	} else {
    	    invalid_canvases_size += inc + 10;
	    invalid_canvases = (REF *) palloc(NO_POOL,
			invalid_canvases_size * sizeof(REF));
	}
    }
    return;
}

void
add_invalid_canvas(cvobj, delete)
    struct object *cvobj;
    int delete;
{
    struct object *cvlist;
    int i, j;

    switch (cvobj->type) {
	case null_type:
	    if (!delete || refcount_of(global_root()) > 1) {
		j = 0;
		while (j < num_invalid_canvases) {
		    if (equal_ref(global_root(), invalid_canvases[j]))
			return;
		    j++;
		}
	        grow_invalid_list(1);
		invalid_canvases[num_invalid_canvases++] = global_root();
	    }
	    break;
	case xn_canvas_type:
	    if (!delete || refcount_of(*cvobj) > 1) {
		j = 0;
		while (j < num_invalid_canvases) {
		    if (equal_ref(*cvobj, invalid_canvases[j]))
			return;
		    j++;
		}
	        grow_invalid_list(1);
		invalid_canvases[num_invalid_canvases++] = getref(cvobj);
	    }
	    break;
	CaseArrayType:
	    cvlist = corpus_of(*cvobj)->corpus.array.objects;
	    grow_invalid_list((int) cvobj->value.subarray.length);
	    for (i = cvobj->value.subarray.start;
				i < (int)cvobj->value.subarray.length; i++) {
		if (cvlist[i].type == xn_canvas_type
		  && (!delete || refcount_of(cvlist[i]) > 1))
		    add_invalid_canvas(cvlist + i, delete);
	    }
	    break;
	case dictionary_type: {
	    DictEnumState es;
	    struct object key;
	    struct object value;
	    DICT *dict;

	    dict = dict_of(*cvobj);
	    grow_invalid_list((int) dict->used);

	    es = DictEnumInit(dict);

	    while(DictEnumNext(&key, &value, &es)) {
	        if (key.type == xn_canvas_type
				&& (!delete || refcount_of(key) > 1))
		    add_invalid_canvas(&key, delete);
	    }

	    break;
	}
	default:
		assert(0);
    }
    return;
}


/*
 * refresh the canvases in this object
 */
refreshWinTree()
{
    register int i;
    register EvConsCell *il;
    XNCANVAS cv;

    for (i = 0; i < num_invalid_canvases; i++) {
	cv = (XNCANVAS) entity_addr(invalid_canvases[i]);
	M_ZEROALL(&cv->preName);
	M_ZEROALL(&cv->preAction);
	il = cv->preInterest;
	while (il) {
	    if (il->interest->type == event_type) {
		struct corpus *ilc;
		ilc = (struct corpus *)il->interest;
		assert(ilc->type==event_type && ilc->corpus.event.is_interest);
		M_BITOR(&cv->preName,
		    &cv->preName, &ilc->corpus.event.nameMask);
		M_BITOR(&cv->preAction,
		    &cv->preAction, &ilc->corpus.event.actionMask);
	    } else {
		XInterest *ilc;
		ilc = (XInterest *)il->interest;
		assert(ilc->type == x_interest_type);
		M_BITOR(&cv->preName,
		    &cv->preName, &ilc->nameMask);
		M_BITOR(&cv->preAction,
		    &cv->preAction, &ilc->actionMask);
	    }
	    il = il->next;
	}
	M_ZEROALL(&cv->postName);
	M_ZEROALL(&cv->postAction);
	il = cv->postInterest;
	while (il) {
	    if (il->interest->type == event_type) {
		struct corpus *ilc;
		ilc = (struct corpus *)il->interest;
		assert(ilc->type==event_type && ilc->corpus.event.is_interest);
		M_BITOR(&cv->postName,
		    &cv->postName, &ilc->corpus.event.nameMask);
		M_BITOR(&cv->postAction,
		    &cv->postAction, &ilc->corpus.event.actionMask);
	    } else {
		XInterest *ilc;
		ilc = (XInterest *)il->interest;
		assert(ilc->type == x_interest_type);
		M_BITOR(&cv->postName,
		    &cv->postName, &ilc->nameMask);
		M_BITOR(&cv->postAction,
		    &cv->postAction, &ilc->actionMask);
	    }
	    il = il->next;
	}
	rebuildChildAncesMasks(invalid_canvases[i]);
    }
    num_invalid_canvases = 0;

    return;
}


/*
 * this routine assumes that obj has already been added to the interest
 */
void
addInterestObj(backptr, obj)
    IntBackPtr *backptr;
    struct object *obj;
{
    long count;
    register struct corpus *ev;

    for (count = backptr->value.size; count > 0; count--) {
	ev = backptr[count].value.back.interest;
	assert(ev);
	assert(ev->type == event_type);
	assert(ev->corpus.event.is_interest);
	if (backptr[count].value.back.name) {
	    ev->corpus.event.name_match =
			match_type(&(ev->corpus.event.name));
	    if (ev->corpus.event.name_match == DirectMatch
	      && obj->type != null_type)
		add_match_bit(obj, namematch_dict,
					&ev->corpus.event.nameMask);
	    /*
	     * All of the canvases in this interest are now invalid
	     */
	    add_invalid_canvas(&ev->corpus.event.canvas, FALSE);
	} else if (backptr[count].value.back.action) {
	    ev->corpus.event.action_match =
			match_type(&(ev->corpus.event.action));
	    if (ev->corpus.event.action_match == DirectMatch
	      && obj->type != null_type)
		add_match_bit(obj, actionmatch_dict,
					&ev->corpus.event.actionMask);
	    /*
	     * All of the canvases in this interest are now invalid
	     */
	    add_invalid_canvas(&ev->corpus.event.canvas, FALSE);
	} else {
    	    XNCANVAS cv;
	    EvConsCell *il;

	    assert(backptr[count].value.back.canvas);
	    if (obj->type == xn_canvas_type) {
		/*
		 * if this is a dictionary in the canvas field, we only
		 * want one cons cell per canvas (ever!) and 
		 * define_object_in_dictionary may call us multiple times
		 * (because of the way grow_dict works).
		 */
		if (ev->corpus.event.canvas.type == dictionary_type) {
		    cv = (XNCANVAS) entity_addr(*obj);
		    il = cv->preInterest;
		    while (il) {
		        if ((struct corpus *)il->interest == ev)
			    return;
			il = il->next;
		    }
		    il = cv->postInterest;
		    while (il) {
		        if ((struct corpus *)il->interest == ev)
			    return;
			il = il->next;
		    }
		}
		/*
		 * If this is a damage interest, then we want the tree
		 * to get rebuilt immediately (insert_new_interest may
		 * generate a /Damaged event.
		 */
	        insert_new_interest(ev, getref(obj),
		    (struct execution_environment *)
			corpus_of(ev->corpus.event.process),
		    ev->corpus.event.damage_interest);
		/*
		 * Only this specific canvas in this interest is now invalid
		 */
		if (!ev->corpus.event.damage_interest)
		    add_invalid_canvas(obj, FALSE);
	    }
	}
    }
    return;
}

/*
 * this routine assumes that obj has already been removed from the interest
 */
void
deleteInterestObj(backptr, obj)
    IntBackPtr *backptr;
    struct object *obj;
{
    long count;
    register struct corpus *ev;

    /*
     * note: in the case of the mask adjustments, we have to use
     * pessimal assumptions and rebuild the entire mask
     */
    for (count = backptr->value.size; count > 0; count--) {
	ev = backptr[count].value.back.interest;
	assert(ev);
	assert(ev->type == event_type);
	assert(ev->corpus.event.is_interest);
	if (backptr[count].value.back.name) {
	    ev->corpus.event.name_match =
			match_type(&(ev->corpus.event.name));
	    setEventMatchMask(ev, TRUE, FALSE);
	    /*
	     * All of the canvases in this interest are now invalid
	     */
	    add_invalid_canvas(&ev->corpus.event.canvas, TRUE);
	} else if (backptr[count].value.back.action) {
	    ev->corpus.event.action_match =
			match_type(&(ev->corpus.event.action));
	    setEventMatchMask(ev, FALSE, TRUE);
	    /*
	     * All of the canvases in this interest are now invalid
	     */
	    add_invalid_canvas(&ev->corpus.event.canvas, TRUE);
	} else {
	    assert(obj->type == xn_canvas_type);
	    remove_old_interest(ev, getref(obj), FALSE);
	    /*
	     * Only this specific canvas in this interest is now invalid
	     */
	    add_invalid_canvas(obj, TRUE);
	}
    }
    return;
}


/*
 * Add the given event to corpus' back pointer list.
 */
void
addInterestBackptr(event, obj)
    register struct corpus *event;
    struct object *obj;
{
    register IntBackPtr **back_ptr;
    IntBackPtr back;

    /* find the back pointer.*/
    switch(obj->type) {
	case dictionary_type:
	    back_ptr = &dict_of(*obj)->interest_backptr;
	    break;
	CaseArrayType:
	    back_ptr = &corpus_of(*obj)->corpus.array.interest_backptr;
	    break;
	default:
	    return;
    }

    /* build the back pointer */
    back.value.back.interest = event;
    back.value.back.canvas = back.value.back.name = back.value.back.action = 0;
    if (corpus_of(*obj) == corpus_of(event->corpus.event.canvas))
	back.value.back.canvas = TRUE;
    else if (corpus_of(*obj) == corpus_of(event->corpus.event.name))
	back.value.back.name = TRUE;
    else if (corpus_of(*obj) == corpus_of(event->corpus.event.action))
	back.value.back.action = TRUE;

    assert(*back_ptr == 0 || (*back_ptr)->value.size > 0);

    /*
     * If there is not a back pointer array, alloc one.  Else realloc
     * if necessary.
     */
    if (*back_ptr == 0) {
	*back_ptr = (IntBackPtr *)
	    palloc(pool_of(obj), BACKSIZEINC * sizeof(IntBackPtr));
	/* set count */
	(*back_ptr)->value.size = 0;
	MA_create(interpreter_family, interest_backptr, 
			    BACKSIZEINC * sizeof(IntBackPtr));
    } else if (((*back_ptr)->value.size + 1) % BACKSIZEINC == 0) {
	*back_ptr = (IntBackPtr *) prealloc((*back_ptr),
	    ((*back_ptr)->value.size + 1 + BACKSIZEINC) * sizeof(IntBackPtr));
	MA_adjust(interpreter_family, interest_backptr,
			    BACKSIZEINC * sizeof(IntBackPtr));
    }

    /* increment the size of the array and add the event to it */
    (*back_ptr)->value.size++;
    (*back_ptr)[(*back_ptr)->value.size] = back;

    return;
}


/*
 * Remove the given event from corpus' back pointer list
 */
void
removeInterestBackptr(event, obj)
    register struct corpus *event;
    struct object *obj;
{
    register IntBackPtr **back_ptr;
    register int i;

    /* find the back pointer array */
    switch(obj->type) {
	case dictionary_type:
	    back_ptr = &dict_of(*obj)->interest_backptr;
	    break;
	CaseArrayType:
	    back_ptr = &corpus_of(*obj)->corpus.array.interest_backptr;
	    break;
	default:
	    return;
    }

    assert(*back_ptr != 0 && (*back_ptr)->value.size != 0);

    /* now find the event in the back pointer array */
    for (i = (*back_ptr)->value.size; i > 0; i--) {
	assert((*back_ptr)[i].value.back.interest->type == event_type);
	if ((*back_ptr)[i].value.back.interest == event)
	    break;
    }

    assert(i > 0);
    /* if it is the last event in the array, free the memory */
    if ((*back_ptr)->value.size == 1) {
	pfree((char *)*back_ptr);
	MA_destroy(interpreter_family, interest_backptr,
			    BACKSIZEINC * sizeof(IntBackPtr));
	*back_ptr = (IntBackPtr *) 0;
    } else {
        xnewscopy(
                (char *)(*back_ptr + i),
                (char *)(*back_ptr + i + 1),
                (unsigned) ((*back_ptr)->value.size - i) * sizeof(IntBackPtr));
	/*
	 * realloc the array smaller if it just shrank inside a mod 5 boundary
	 */
        if ((*back_ptr)->value.size % BACKSIZEINC == 0) {
	    *back_ptr = (IntBackPtr *)
		prealloc(*back_ptr,(*back_ptr)->value.size*sizeof(IntBackPtr));
	    MA_adjust(interpreter_family, interest_backptr,
			(unsigned)(0 - BACKSIZEINC * sizeof(IntBackPtr)));
	}
	(*back_ptr)->value.size--;
    }

    return;
}

int
cv_interested_in(cv, name)
    REF cv;
    struct object *name;
{
    MatchMask mask;
    XNCANVAS xncv = (XNCANVAS) entity_addr(cv);
    int interested;

    M_ZEROALL(&mask);
    add_match_bit(name, namematch_dict, &mask);

    cvInterest(xncv, mask, interested);
    return(interested);
}


/*
 *  Reserved match bits:
 *	OTHER is bit 0.			Misc values.
 *	KBDBIT is bit 1.		Keyboard device values.
 *	NULLBIT is bit 31.		Null value.
 *
 */

/*
 * Build the value=>bit offset dictionaries.  This routine enforces the above
 * reserved bit fields.
 *
 * value bitnum field /setmatchbit --
 */

/*
 * These routines are intended for debuging support only.
 */
#ifdef DEBUG

/*
 * return the value=>bit association dictionaries.
 */


/* 
 * This is used by verifyMatchTree to check backpointers.
 */
static void
checkforbackptr(event, obj)
    struct corpus *event;
    struct object *obj;
{
    int i, found;
    IntBackPtr *back_ptr;

    switch(obj->type) {
	case dictionary_type:
	    back_ptr = dict_of(*obj)->interest_backptr;
	    break;
	CaseArrayType:
	    back_ptr = corpus_of(*obj)->corpus.array.interest_backptr;
	    break;
	default:
	    return;
    }

    assert(back_ptr == 0 || back_ptr->value.size > 0);
    if (back_ptr == 0)
	return;
    else {
	found = 0;
        for (i = 1; i <= back_ptr->value.size; i++) {
	    assert(back_ptr[i].value.back.interest->type == event_type);
	    assert(back_ptr[i].value.back.interest->corpus.event.is_interest);
	    assert(!back_ptr[i].value.back.interest->corpus.event.is_queued);
	    if (back_ptr[i].value.back.interest == event)
		found++;
	}
        assert(found);
	assert(found <= 1
		|| equal_object(&event->corpus.event.name,
				&event->corpus.event.action)
		|| equal_object(&event->corpus.event.name,
				&event->corpus.event.canvas)
		|| equal_object(&event->corpus.event.action,
				&event->corpus.event.canvas));
    }

    return;
}

static int
array_contains(array, elmt)
    struct object array;
    REF elmt;
{
    struct object *obj;
    int size;

    assert(is_array_type(array.type));
    obj = corpus_of(array)->corpus.array.objects;
    size = array.value.subarray.length;
    while (size > (int)array.value.subarray.start) {
	if (equal_ref(getref(obj + size), elmt))
	    return TRUE;
    }
    return FALSE;
}

/*
 * Walk the canvas tree and verify that all match masks and backpointers
 * are correct.
 */
int
verifyMatchTree(canvas)
    REF canvas;
{
    register XNCANVAS cv, childcv;
    REF child;
    MatchMask tempName, tempAction;
    int result;
    EvConsCell *il, *iltmp;
    struct object cvobj;

    if (is_ref_zero(canvas))
	canvas = global_root();

    assert(canvas.type == xn_canvas_type);
    cv = (XNCANVAS) entity_addr(canvas);
    set_object_from_ref(&cvobj, canvas);

    il = cv->preInterest;
    M_ZEROALL(&tempName);
    M_ZEROALL(&tempAction);
    while (il) {
	if (il->interest->type == event_type) {
	    struct corpus *ilc;
	    ilc = (struct corpus *)il->interest;
	    assert(ilc->type == event_type && ilc->corpus.event.is_interest);
	    if (!(equal_object(&ilc->corpus.event.canvas, &cvobj)
		|| (ilc->corpus.event.canvas.type == null_type
			&& equal_ref(global_root(), canvas))
		|| (is_array_type(ilc->corpus.event.canvas.type)
			&& array_contains(ilc->corpus.event.canvas, canvas))
		|| (ilc->corpus.event.canvas.type == dictionary_type
			&& FindObjectInDict(cvobj,
				dict_of(ilc->corpus.event.canvas)))))
		assert(0);
	    if (ilc->corpus.event.canvas.type == dictionary_type) {
	        iltmp = il->next;
	        while (iltmp != 0) {
	            assert((struct corpus *)iltmp->interest != ilc);
	            iltmp = iltmp->next;
	        }
	    }
	    M_BITOR(&tempName,
		    &tempName, &ilc->corpus.event.nameMask);
	    M_BITOR(&tempAction,
		    &tempAction, &ilc->corpus.event.actionMask);
	    checkforbackptr(ilc, &ilc->corpus.event.name);
	    checkforbackptr(ilc, &ilc->corpus.event.action);
	} else {
	    XInterest *ilc;
	    ilc = (XInterest *)il->interest;
	    assert(ilc->type == x_interest_type);
	    M_BITOR(&tempName,
		    &tempName, &ilc->nameMask);
	    M_BITOR(&tempAction,
		    &tempAction, &ilc->actionMask);
	}
	il = il->next;
    }
    M_EQUAL(&tempName, &cv->preName, result);
    assert(result);
    M_EQUAL(&tempAction, &cv->preAction, result);
    assert(result);

    il = cv->postInterest;
    M_ZEROALL(&tempName);
    M_ZEROALL(&tempAction);
    while (il) {
	if (il->interest->type == event_type) {
	    struct corpus *ilc;
	    ilc = (struct corpus *)il->interest;
	    assert(ilc->type == event_type && ilc->corpus.event.is_interest);
	    if (!(equal_object(&ilc->corpus.event.canvas, &cvobj)
		|| (is_array_type(ilc->corpus.event.canvas.type)
			&& array_contains(ilc->corpus.event.canvas, canvas))
		|| (ilc->corpus.event.canvas.type == dictionary_type
			&& FindObjectInDict(cvobj,
				dict_of(ilc->corpus.event.canvas)))))
		assert(0);
	    if (ilc->corpus.event.canvas.type == dictionary_type) {
	        iltmp = il->next;
	        while (iltmp != 0) {
	            assert((struct corpus *)iltmp->interest != ilc);
	            iltmp = iltmp->next;
	        }
	    }
	    M_BITOR(&tempName,
		    &tempName, &ilc->corpus.event.nameMask);
	    M_BITOR(&tempAction,
		    &tempAction, &ilc->corpus.event.actionMask);
	    checkforbackptr(ilc, &ilc->corpus.event.name);
	    checkforbackptr(ilc, &ilc->corpus.event.action);
	} else {
	    XInterest *ilc;
	    ilc = (XInterest *)il->interest;
	    assert(ilc->type == x_interest_type);
	    M_BITOR(&tempName,
		    &tempName, &ilc->nameMask);
	    M_BITOR(&tempAction,
		    &tempAction, &ilc->actionMask);
	}
	il = il->next;
    }
    M_EQUAL(&tempName, &cv->postName, result);
    assert(result);
    M_EQUAL(&tempAction, &cv->postAction, result);
    assert(result);

    child = cs_topchild(canvas);
    while (child.type != null_type) {
	childcv = (XNCANVAS) entity_addr(child);

	verifyMatchTree(child);		/* recurse */

	/* check post */
	M_BITOR(&tempName, &cv->postName, &cv->ancesPostName);
	M_EQUAL(&tempName, &childcv->ancesPostName, result);
	assert(result);
	M_BITOR(&tempAction, &cv->postAction, &cv->ancesPostAction);
	M_EQUAL(&tempAction, &childcv->ancesPostAction, result);
	assert(result);

	child = cs_prev(child);
    }

    return(TRUE);
}


#endif


/*
 * Initialization code.
 */
void
initialize_inputdist()
{
    extern struct object any_keyword;

    namematch_dict = (DICT *) new_composite(NO_POOL, (struct object *)NULL,
			   dictionary_type, 5000, (char *)NULL);
    actionmatch_dict = (DICT *) new_composite(NO_POOL, (struct object *)NULL,
			     dictionary_type, 5000, (char *)NULL);

    nameKwd =   new_name_from_str("Name");
    actionKwd = new_name_from_str("Action");
    anyvalue_obj = any_keyword;

}

#ifndef NEWS_ONLY
void
init_x_templates(name, action, sync)
    MatchMask *name, *action;
    unsigned char *sync;
{
    struct object obj;
    int i;
    extern struct object visibility_keyword,
			unmapped_keyword,
			gravity_keyword,
			subgravity_keyword,
			accept_focus,
			restore_focus,
			lose_focus,
			colormap_keyword;

    /* KeyPressMask */
    M_SET(KBDBIT, &name[0]);
    obj = down_keyword;
    add_match_bit(&obj, actionmatch_dict, &action[0]);
    sync[0] = FALSE;

    /* KeyReleaseMask */
    M_SET(KBDBIT, &name[1]);
    obj = up_keyword;
    add_match_bit(&obj, actionmatch_dict, &action[1]);
    sync[1] = FALSE;

    /* ButtonPressMask */
    obj = but1_keyword;
    add_match_bit(&obj, namematch_dict, &name[2]);
    obj = but2_keyword;
    add_match_bit(&obj, namematch_dict, &name[2]);
    obj = but3_keyword;
    add_match_bit(&obj, namematch_dict, &name[2]);
    obj = but4_keyword;
    add_match_bit(&obj, namematch_dict, &name[2]);
    obj = but5_keyword;
    add_match_bit(&obj, namematch_dict, &name[2]);
    action[2] = action[0];
    sync[2] = TRUE;

    /* ButtonReleaseMask */
    name[3] = name[2];
    action[3] = action[1];
    sync[3] = TRUE;

    /* EnterWindowMask */
    obj = enter_keyword;
    add_match_bit(&obj, namematch_dict, &name[4]);
    obj = new_name_from_str("GrabEnterNotify");
    add_match_bit(&obj, namematch_dict, &name[4]);
    for (i=0; i<=7; i++) {
	set_integer_object(&obj, i);
	add_match_bit(&obj, actionmatch_dict, &action[4]);
    }
    sync[4] = FALSE;

    /* LeaveWindowMask */
    obj = exit_keyword;
    add_match_bit(&obj, namematch_dict, &name[5]);
    obj = new_name_from_str("GrabExitNotify");
    add_match_bit(&obj, namematch_dict, &name[5]);
    action[5] = action[4];
    sync[5] = FALSE;

    /* PointMotionMask */
    obj = motion_keyword;
    add_match_bit(&obj, namematch_dict, &name[6]);
    M_SET(NULLBIT, &action[6]);
    sync[6] = FALSE;

    /* PointerMotionHintMask */
    name[7] = name[6];
    action[7] = action[6];
    sync[7] = FALSE;

    /* Button1MotionMask */
    name[8] = name[6];
    action[8] = action[6];
    sync[8] = FALSE;

    /* Button2MotionMask */
    name[9] = name[6];
    action[9] = action[6];
    sync[9] = FALSE;

    /* Button3MotionMask */
    name[10] = name[6];
    action[10] = action[6];
    sync[10] = FALSE;

    /* Button4MotionMask */
    name[11] = name[6];
    action[11] = action[6];
    sync[11] = FALSE;

    /* Button5MotionMask */
    name[12] = name[6];
    action[12] = action[6];
    sync[12] = FALSE;

    /* ButtonMotionMask */
    name[13] = name[6];
    action[13] = action[6];
    sync[13] = FALSE;

    /* KeymapStateMask */
    obj = accept_focus;
    add_match_bit(&obj, namematch_dict, &name[14]);
    obj = restore_focus;
    add_match_bit(&obj, namematch_dict, &name[14]);
    M_BITOR(&name[14], &name[14], &name[4]);
    action[14] = action[4];
    sync[14] = FALSE;

    /* ExposureMask */
    obj = damage_keyword;
    add_match_bit(&obj, namematch_dict, &name[15]);
    M_SET(NULLBIT, &action[15]);
    sync[15] = FALSE;

    /* VisibilityChangeMask */
    obj = visibility_keyword;
    add_match_bit(&obj, namematch_dict, &name[16]);
    M_SET(OTHER, &action[16]);
    sync[16] = FALSE;

    /* StructureNotifyMask */
    obj = unmapped_keyword;
    add_match_bit(&obj, namematch_dict, &name[17]);
    obj = new_name_from_str("MapNotify");
    add_match_bit(&obj, namematch_dict, &name[17]);
    obj = new_name_from_str("ReparentNotify");
    add_match_bit(&obj, namematch_dict, &name[17]);
    obj = new_name_from_str("ConfigureNotify");
    add_match_bit(&obj, namematch_dict, &name[17]);
    obj = gravity_keyword;
    add_match_bit(&obj, namematch_dict, &name[17]);
    obj = new_name_from_str("CirculateNotify");
    add_match_bit(&obj, namematch_dict, &name[17]);
    M_SET(OTHER, &action[17]);
    sync[17] = FALSE;

    /* ResizeRedirectMask */
    obj = new_name_from_str("ResizeRequest");
    add_match_bit(&obj, namematch_dict, &name[18]);
    /* need all integers */
    action[18] = action[4];
    M_SET(OTHER,&action[18]);
    sync[18] = FALSE;

    /* SubstructureNotifyMask */
    obj = new_name_from_str("SubCreateNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = new_name_from_str("SubUnmapNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = new_name_from_str("SubMapNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = new_name_from_str("SubReparentNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = new_name_from_str("SubConfigureNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = subgravity_keyword;
    add_match_bit(&obj, namematch_dict, &name[19]);
    obj = new_name_from_str("SubCirculateNotify");
    add_match_bit(&obj, namematch_dict, &name[19]);
    M_SET(OTHER,&action[19]);
    sync[19] = FALSE;

    /* SubstructureRedirectMask */
    obj = new_name_from_str("MapRequest");
    add_match_bit(&obj, namematch_dict, &name[20]);
    obj = new_name_from_str("ConfigureRequest");
    add_match_bit(&obj, namematch_dict, &name[20]);
    obj = new_name_from_str("CirculateRequest");
    add_match_bit(&obj, namematch_dict, &name[20]);
    /* need all integers */
    action[20] = action[4];
    M_SET(OTHER, &action[20]);
    sync[20] = FALSE;

    /* FocusChangeMask */
    obj = accept_focus;
    add_match_bit(&obj, namematch_dict, &name[21]);
    obj = restore_focus;
    add_match_bit(&obj, namematch_dict, &name[21]);
    obj = lose_focus;
    add_match_bit(&obj, namematch_dict, &name[21]);
    action[21] = action[4];
    sync[21] = FALSE;

    /* PropertyChangeMask */
    obj = new_name_from_str("PropertyNotify");
    add_match_bit(&obj, namematch_dict, &name[22]);
    /* need all integers */
    action[22] = action[4];
    M_SET(OTHER, &action[22]);
    sync[22] = FALSE;

    /* ColormapChangeMask */
    obj = colormap_keyword;
    add_match_bit(&obj, namematch_dict, &name[23]);
    /* need all integers */
    action[22] = action[4];
    M_SET(OTHER, &action[23]);
    sync[23] = FALSE;

    /* OwnerGrabButtonMask */
    M_ZEROALL(&name[24]);
    M_ZEROALL(&action[24]);
    sync[24] = FALSE;

    return;
}
#endif
