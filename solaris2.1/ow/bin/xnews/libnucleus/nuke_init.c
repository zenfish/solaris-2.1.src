#ident "@(#)nuke_init.c	24.16 91/09/12 LIBNUCLEUS SMI"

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

#include <palloc/memaccount.h>
#include <sys/types.h>
#include <NeWS/PostScript.h>
#include <NeWS/visual.h>
#include <nucleus/canvas.h>
#include <NeWS/input.h>

/*
 *	nuke_init.c - entity initialization for the nucleus level
 */

extern unsigned core_family;

extern REF
	CanvasUnderMouse,
	LastCanvasUnderMouse;

extern int free_corpus();
extern int free_visual_data();
extern int colormap_destroy_proc();
extern void focus_invalid();
extern void cs_clean_up_rooted_canvas();

int noop_proc();

static struct object Obsolete_keyword;

/*
 * This is the obsolete proc for all of the corpus types and 
 * several other nucleus types
 */
int
obsolete_entity(ref)
REF	ref;
{
    REF event;
    struct corpus *ev;
    register ENTITY *obsent;		/* obsolete entity */

    assert(entity_has_refcount(ref));
    obsent = entity_addr(ref);

    assert(obsent);
    assert((obsent)->refcount > 0);
    assert((obsent)->refcount == (obsent)->softcount);

    event = pnew(NO_POOL, event_type, 0);
    ev = corpus_of(event);

    /* name is /Obsolete */
    ev->corpus.event.name = Obsolete_keyword;

    /*
     * Action is a soft reference to obsent.
     * Don't call soften() here because it would be recursive.
     */
    set_object_from_ref(&(ev->corpus.event.action), ref);
    ev->corpus.event.action.soft = 1;

    assert(!is_packedarray_type(obsent->type));
    if (is_array_type(obsent->type) || is_string_type(obsent->type)) {
        ev->corpus.event.action.value.subarray.start = 0;
        ev->corpus.event.action.value.subarray.length =
		((struct corpus *)obsent)->corpus.array.size;
    }

    object_incref(&ev->corpus.event.action);
    ev->corpus.event.time = lastEventTime;
    assert((obsent)->refcount == (obsent)->softcount);
    enqueueEvent(event, FALSE);
    return(0);
}

/*
 * environ_type is similar to process_type in that the
 * refcount can go to 0 without destroying the object.
 * So this procedure doesn't perform any destruction
 * processing.  It must be here, though, because type
 * initialization requires that a destruction handler
 * be defined for all entitied types that is *not*
 * noop_proc().
 */
int
destroy_environ_type(ref)
REF 	ref;
{
    return(0);
}

/*
 * Initialize an xn_canvas - set the events consumed field
 * to be all events.
 */
int
init_xn_canvas_type(cvref)
REF	cvref;
{
    xncv_seteventsconsumed(cvref, AllEvents);
    return(0);
}

/*
 * Nucleus xn_canvas destruction processing.  The order of processing
 * is not always intuitive but is very important.
 *
 * The canvas must be unmapped to check mouse crossings, which must
 * be done before the canvas can be destroyed.  A cscript function is
 * called to clean up the cscript information.  Then the interest list
 * is cleaned up here.  Finally, storage is freed.
 */
int
destroy_xn_canvas_type(ref)
REF     ref;
{
    register XNCANVAS cv;
    extern REF ConstrainCanvas;
    extern REF keyboard_focus;

    cv = (XNCANVAS)(entity_addr(ref));

    /* 
     * REMINDJDN
     * Here for NeWS windows only?
     *
     * If the canvas is mapped, unmap it to be able to check mouse
     * crossings.  Crossings must be checked before the canvas is
     * destroyed.
     */
    if (cs_ismapped(ref)) {
	/* 
 	 * REMINDBJB: cruft - interface violation 
	 * Both of these calls are internal cscript calls.  cs_
	 * calls only should be made from this level.
	 */
	canvas_set_maprequested(cv, 0);
        cv_unmap((RCANVAS)cv, 0, 0, 0, 0);
    }
    if (equal_ref(CanvasUnderMouse, ref) ||
                                equal_ref(LastCanvasUnderMouse, ref))
        CheckCrossings(lastEventTime);

    /*
     * This will have already been handled if the focus window is
     * an X window (by DeleteWindowFromAnyEvents()). This is here
     * for NeWS windows only.
     */
    if (equal_ref(keyboard_focus, ref))
	focus_invalid(ref);

    /*
     * Only assert that CanvasUnderMouse is not equal to ref.
     * If CanvasUnderMouse *was* equal to ref, LastCanvasUnderMouse
     * will now equal ref after CheckCrossings() call.
     */
    assert(!equal_ref(CanvasUnderMouse, ref));
    assert(cv->refcount == 0);

    /*
     * REMINDJDN
     * This should have already been dealt with in DeleteWindowFromAnyEvent().
     * Only X canvases can be in ConstrainCanvas as part of an active
     * pointer grab.
     */
    assert(!equal_ref(ref, ConstrainCanvas));

    assert(!cv->preInterest);
    assert(!cv->postInterest);

    /*
     * Clean up the cscript information.
     */
    cs_clean_up_rooted_canvas(ref);

    pfree((char *)cv);
    return(0);
}

int
destroy_process_type(ref)
REF	ref;
{
    register struct execution_environment *ee;

    /*
     * Note: decref doesn't decrement the soft count if the total count
     * goes to zero.  So, if we aren't going to destroy the process, make
     * sure that the softcount goes to zero.
     */
    ee = (struct execution_environment *)entity_addr(ref);
    ee->softcount = 0;

    switch (ee->process_state) {
        case suspended_process:
            (void) kill_one_process(ee);
            break;
        case zombie_process:
	    determine_fate(ee);
            break;
	default:
            break;
    }
    return(0);
}

/*
 * Initialization of an event.  Set the time value and match bits.
 */
int
init_event_type(ref)
    REF ref;
{
    register struct corpus *e;

    e = corpus_of(ref);
    M_SET(NULLBIT, &e->corpus.event.nameMask);
    M_SET(NULLBIT, &e->corpus.event.actionMask);
    return(0);
}

static int
destroy_dict_type(ref)
    REF ref;
{
    register DICT *dict;
    struct object key;
    struct object value;
    DictEnumState es;
    struct object *psfobj;
    extern DICT *DictToFontMap;

    dict = dict_of(ref);
    assert(dict->interest_backptr == 0);

    set_typed_object(&key, obptr_type);
    key.value.obptr = (void *) dict;
    psfobj = FindObjectInDict(key, DictToFontMap);
    if (psfobj) {
	REF psfref = getref(psfobj);
	PSFONT psfont = (PSFONT) entity_addr(psfref);
	FONTFAMILY fam = (FONTFAMILY) entity_addr(psfont->family);
	DICT *idict;
	struct saveset *tmp_savelog_ptr;
	extern struct saveset *current_savelog;

	assert(instancedict_of(psfont) == dict);
	/*
	 * Now the instancedict pointer from the
	 * font to the dict becomes counted.
	 */
	incref(ref);

	if ((DICT *) fam->directory == dict) {
	    /*
	     * Now the user defined font dict pointer from the
	     * font family to the dict becomes counted.
	     */
	    incref(ref);
	}

	if (instancedict_of(fam) == dict) {
	    /*
	     * Now the user defined font dict pointer from the
	     * font family to the dict becomes counted.
	     */
	    incref(ref);
	}

	/* Now rescue the instance dict of the dict. */
	if (idict = instancedict_of(dict)) {
	    REF idref;

	    assign_ref(idref, idict);
	    incref(idref);
	}

	/* Adjust for the destroy accounting in call_destroy_proc(). */
	MA_create(core_family, dictionary_type, sizeof(DICT));

	assert(dict->refcount != 0);
	assert(dict->type == ref.type);

	/* At this point, the psfont and family contain the only
	 * references to the user's dict.  We no longer need to map
	 * the dict to the font since the user can't get his hands
	 * on the dict anyways.  We incref the psfont during this
	 * operation to ensure that the dict destruction doesn't
	 * recurse on us until the undef is complete.
	 */
	incref(psfref);
	tmp_savelog_ptr = current_savelog;
	current_savelog = NULL;
	DeleteObjectFromDict(key, DictToFontMap);
	current_savelog = tmp_savelog_ptr;
	decref(psfref);

	return;
    }

    es = DictEnumInit(dict);

    while (DictEnumNext(&key, &value, &es)) {
	object_decref(&key);
	object_decref(&value);
    }

    /*
     * REMIND: There should be a formal dict destructor handler.
     * REMIND: When this happens, get rid of IsRefDict.
     */
    if (IsRefDict(dict)) {
	pfree(dict->objects.refdict);
	MA_adjust(core_family, dictionary_type,
		(unsigned)(0-(dict->size * sizeof(struct refdict))));
    } else {
	pfree(dict->objects.genericdict);
	MA_adjust(core_family, dictionary_type,
		(unsigned)(0-(dict->size * sizeof(struct genericdict))));
    }

    DICT_TRACE_REPORT(p, 0, 0);
    DICT_STAT_REPORT(ds_free_type, p, 0);
    pfree(dict);

    return 0;
}


/*
 * Nucleus level initialization.
 * Initialization processing in the server is very order dependent. 
 *
 * DON'T DO ANYTHING IN THIS ROUTINE UNTIL THE TYPES ARE INITIALIZED.
 * And even then, think twice.  
 *
 * Both the cscript and nucleus type initialization must be done 
 * before any objects are created.
 */
initialize_0_nucleus()
{
    /*
     * Build the core table of entitied types used by object processing.
     */  
    register_type(array_type, "PS array", corpus_size(array),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(packedarray_type, "PS packedarray", corpus_size(array),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(visual_type, "visual", sizeof(struct visual_data),
		NO_POOL, noop_proc, free_visual_data, obsolete_entity);
    register_type(colormap_type, "colormap", sizeof(ColormapRec),
		NO_POOL, noop_proc, colormap_destroy_proc, obsolete_entity);
    register_type(dictionary_type, "dictionary", sizeof(DICT),
		NO_POOL, noop_proc, destroy_dict_type, obsolete_entity);
    register_type(environ_type, "environment", corpus_size(environ),
		NO_POOL, noop_proc, destroy_environ_type, noop_proc);
    register_type(event_type, "event", corpus_size(event),
		  CREATE_TYPE_POOL,
		init_event_type, free_corpus, obsolete_entity);
    register_type(file_type, "file", corpus_size(file),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(monitor_type, "monitor", corpus_size(monitor),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(opaque_type, "opaque", corpus_size(opaque),
		NO_POOL, noop_proc, free_corpus, noop_proc);
    register_type(process_type, "NeWS process", sizeof(struct execution_environment),
		NO_POOL, noop_proc, destroy_process_type, obsolete_entity);
    register_type(shape_type, "shape", corpus_size(shape),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(string_type, "PS string", corpus_size(string),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);
    register_type(xn_canvas_type, "rooted canvas", sizeof(struct xn_canvas),
		  CREATE_TYPE_POOL,
		init_xn_canvas_type, destroy_xn_canvas_type, obsolete_entity);
    register_type(vm_type, "PS VM object", corpus_size(vm),
		NO_POOL, noop_proc, free_corpus, obsolete_entity);

    Obsolete_keyword = new_name_from_str("Obsolete");
}
