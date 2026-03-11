#ident "@(#)Xgrabs.c	24.24 92/02/25 LIBX11SERVER SMI"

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
 * Xgrabs.c:	Private grabs code.  Special case hackery 
 *		to handle X11 grabs.
 *
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#define NEED_EVENTS
#define NEED_REPLIES

#include <palloc/palloc.h>
#include <NeWS/PostScript.h>
#include <NeWS/psio.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>
#include <nucleus/account.h>

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/cache.h>
#include <X11server/input.h>

#include <X11server/grabs.h>


/*
 * some misc access routines
 */
#define Interest(dev)			(dev==KBD_ID ? "XActiveGrabKeyboard" \
						: "XActiveGrabPointer")
#define Device_frozen(dev, grab)	(dev==KBD_ID ? grab->kbd_frozen \
						: grab->ptr_frozen)
#define OtherDevice_frozen(dev, grab)	(dev==KBD_ID ? grab->ptr_frozen \
						: grab->kbd_frozen)
#define Device_mode(dev, grab)		(dev==KBD_ID ? grab->keyboardMode \
						: grab->pointerMode)
#define OtherDev(dev)			((unsigned char)(dev==KBD_ID ? \
						PTR_ID : KBD_ID))

extern int overflow_check(); /* from dix/dispatch.c */


#define BUTTONMASK	PointerMotionMask | PointerMotionHintMask \
			| ButtonMotionMask | Button1MotionMask \
			| Button2MotionMask | Button3MotionMask \
			| Button4MotionMask | Button5MotionMask

#define BITMASK(i) (((Mask)1) << ((i) & 31))
#define MASKIDX(i) ((i) >> 5)
#define MASKWORD(buf, i) buf[MASKIDX(i)]
#define BITSET(buf, i) MASKWORD(buf, i) |= BITMASK(i)
#define BITCLEAR(buf, i) MASKWORD(buf, i) &= ~BITMASK(i)
#define GETBIT(buf, i) (MASKWORD(buf, i) & BITMASK(i))


/* local vars */
ActiveGrab		keyboard_grab, pointer_grab;
static REF		queued_events, *queue_tail;
TimeStamp		last_ptrgrab_time;
static int		cd_grabtype;
static struct object	anykey_object,
			anybutton_object,
			anymodifier_object;
struct object		keymapnotify_object;
GrabPtr			passive_grab_chain;

struct object         keyboard_template;
struct object         pointer_template;


/*
 * REMINDJDN
 * This is almost certainly wrong. Instead of setting this global
 * variable to 0 and then checking in routegrabbedevent(), the
 * code should simply reset the XXX_frozen structure member in
 * DeviceFrozen(dev_id, other_grab) to FALSE.
 *
 * this next variable tells routegrabbedevent() whether to buffer
 * an event or deliver in the case where DeviceFrozen(dev_id, active_grab)
 * is FALSE and DeviceFrozen(dev_id, other_grab) is TRUE
 */
static int		xgrab_should_buffer;

/* various local proc decls */
GrabPtr		create_grab();
void		remove_matching_grab();
void		remove_grab();
void		FreeGrab();
int		routegrabbedevent();
void		thaw_FreezeNextEvent();
void		completely_thaw();
void		release_queued_events();
void		thaw_FreezeBothNextEvent();
void		reprocess_event();
void		save_replay_event();
int		replay_freeze_event();
void		grabkbdup_dist(), grabkbddown_dist();
void		grabptrup_dist(), grabptrdown_dist();
void		grabptrmisc_dist(), grabptrmouse_dist();
int		try_to_insert_grab();

/* various external proc decls */
extern int	get_keybut_bit();
extern int	get_physical_button_num();
extern int	get_logical_button_num();
extern REF	get_currentinputfocus();
extern Mask	x_window_client_mask();
extern enum error_type event_copy();
extern void	ConfineCursorToWindow();

/* external data structures */
extern CARD16 maxKeysPerModifier;
extern KeyCode *modifierKeyMap;
extern XNCANVAS motionHintCanvas;



/********************************************/
/*  Internals: replace grabs.c, and others  */
/********************************************/

/*
 * build a grab structure.  This is not the active_grab structure (which
 * always exists), but a structure that reflects a paticular instantiation
 * of a grab.
 */
GrabPtr
create_grab(client, window, dev_id, X_key, modifiers,
	    owner_events, kbd_mode, ptr_mode, event_mask, confine_to, cursor)
    ClientPtr       client;
    REF             window;
    unsigned char   dev_id, X_key;
    unsigned short  modifiers;
    unsigned char   owner_events;
    unsigned char   kbd_mode, ptr_mode;
    Mask	    event_mask;
    REF             confine_to;
    REF             cursor;
{
    GrabPtr 	grab;

    grab = (GrabPtr) palloc(X_client_pool, sizeof(GrabRec));
    if (!grab)
	return (GrabPtr) 0;
    MA_adjust(interpreter_family, x_window_optional, sizeof(GrabRec));
    memset(grab, 0, sizeof(GrabRec));
    grab->client = client;

    grab->window = window;
    incref(grab->window);
    soften(&grab->window);

    grab->devid = dev_id;
    grab->detail.exact = X_key;
    grab->detail.pMask = NULL;
    grab->modifiersDetail.exact = modifiers;
    grab->modifiersDetail.pMask = NULL;
    grab->ownerEvents = owner_events;
    grab->keyboardMode = kbd_mode;
    grab->revert_keyboardMode = kbd_mode;
    grab->pointerMode = ptr_mode;
    grab->revert_pointerMode = ptr_mode;
    grab->eventMask = event_mask;
    grab->confineTo = confine_to;
    grab->cursor = cursor;
    incref(cursor);
    return grab;
}

/*
 * shoot a GrabRec
 */
void
FreeGrab(grab)
    register GrabPtr grab;
{
    if (grab->modifiersDetail.pMask != NULL)
        pfree(grab->modifiersDetail.pMask);

    if (grab->detail.pMask != NULL)
        pfree(grab->detail.pMask);

    assert(!(grab->passive || grab->active));
    if (grab->grab_interest.type != null_type)
	object_decref(&grab->grab_interest);
    if (grab->freeze_interest.type != null_type)
	object_decref(&grab->freeze_interest);

    assert(!is_ref_zero(grab->window) && ref_is_soft(grab->window));
    decref(grab->window);

    decref(grab->cursor);

    MA_adjust(interpreter_family, x_window_optional, - sizeof(GrabRec));
    pfree(grab);
}

/*
 * clear transient info out of a grab
 */
void
clear_passive_grab(grab)
    GrabPtr grab;
{
    object_decref(&grab->grab_interest);
    clear_object(&grab->grab_interest);
    object_decref(&grab->freeze_interest);
    clear_object(&grab->freeze_interest);
    grab->keyboardMode = grab->revert_keyboardMode;
    grab->pointerMode = grab->revert_pointerMode;

}

/*
 * unlink a grab from its canvas list and the passive_grab_chain.  Only
 * remove the *_grab bit from the window if there is not other grab of that
 * device type on it.
 */

static int
unlink_grab(grab)
    GrabPtr grab;
{
    register GrabPtr grab_chain;
    int firstonchain = FALSE;
    int key, button;
    XNCANVAS cv;

    /*
     * fetch the canvas chain.
     */

    grab_chain = xcs_passivegrabs(grab->window);

    if (!grab_chain)
	return;

    /*
     * check if the grab is the first on the list
     * if it is then canvas chain must be modified.
     */

    if (grab_chain == grab) {
	xcs_setpassivegrabs(grab->window, grab->win_next);
	firstonchain = TRUE;
    }

    key = button = 0;

    /*
     * If there are more grabs in the list, or the only grab doesn't
     * match, then need to find out if there are no key grabs or button
     * grabs.
     */

    if ((grab_chain->win_next != (GrabPtr) 0) || (firstonchain == FALSE))
    {

	/*
	 * In the case where the grab matched and there were more in the
	 * list, advance past the grab
	 */

	if (firstonchain)
	    grab_chain = grab_chain->win_next;

	/*
	 * We now know that the grab pointed to by grab_chain needs to be
	 * checked for it's type.
	 */

	while (grab_chain != (GrabPtr) 0) {

	    /*
	     * If the next grab in the list matches unlink it from the
	     * list.
	     */

	    if (grab_chain->win_next == grab) {
		grab_chain->win_next = grab->win_next;
	    }

	    /*
	     *	Count the grabs of each type.
	     *  REMIND - if there are grabs of any other type in this
	     *  list this code will be incorrect for key grabs.
	     */

	    if (grab_chain->devid == PTR_ID)
		button++;
	    else
		key++;
	    grab_chain = grab_chain->win_next;
	}
    }

    /*
     * Update the canvas cache for grabs. 
     */

    cv = (XNCANVAS) entity_addr(grab->window);
    cv->key_grab = (key != 0);
    cv->button_grab = (button != 0);

    /*
     * now the global list
     */
    grab_chain = passive_grab_chain;
    if (grab_chain == grab) {
        passive_grab_chain = grab_chain->all_next;
    } else {
        while (grab_chain->all_next != (GrabPtr) 0) {
	    if (grab_chain->all_next == grab) {
		grab_chain->all_next = grab->all_next;
		break;
	    }
	    grab_chain = grab_chain->all_next;
        }
    }
    if (!(key || button))
	CheckWindowOptionalNeed(grab->window);
    return;
}


static Mask *
DeleteDetailFromMask(pDetailMask, detail)
    Mask *pDetailMask;
    unsigned short detail;
{
    register Mask *mask;
    register int i;

    mask = (Mask *)palloc(X_client_pool, sizeof(Mask) * MasksPerDetailMask);
    if (mask)
    {
        if (pDetailMask)
            for (i = 0; i < MasksPerDetailMask; i++)
                mask[i]= pDetailMask[i];
        else
            for (i = 0; i < MasksPerDetailMask; i++)
                mask[i]= ~0L;
        BITCLEAR(mask, detail);
    }
    return mask;
}

static Bool
IsInGrabMask(firstDetail, secondDetail, exception)
    DetailRec *firstDetail, *secondDetail;
    unsigned short exception;
{
    if (firstDetail->exact == exception)
    {
        if (firstDetail->pMask == NULL)
            return TRUE;

        /* (at present) never called with two non-null pMasks */
        if (secondDetail->exact == exception)
            return FALSE;
 
        if (GETBIT(firstDetail->pMask, secondDetail->exact))
            return TRUE;
    }
       
    return FALSE;
}
 
static Bool
IdenticalExactDetails(firstExact, secondExact, exception)
    unsigned short firstExact, secondExact, exception;
{
    if ((firstExact == exception) || (secondExact == exception))
        return FALSE;
 
    if (firstExact == secondExact)
        return TRUE;
 
    return FALSE;
}


static Bool
DetailSupersedesSecond(firstDetail, secondDetail, exception)
    DetailRec *firstDetail, *secondDetail;
    unsigned short exception;
{
    if (IsInGrabMask(firstDetail, secondDetail, exception))
        return TRUE;
 
    if (IdenticalExactDetails(firstDetail->exact, secondDetail->exact,
                              exception))
        return TRUE;
 
    return FALSE;
}
 
static Bool
GrabSupersedesSecond(pFirstGrab, pSecondGrab)
    GrabPtr pFirstGrab, pSecondGrab;
{
    if (!DetailSupersedesSecond(&pFirstGrab->modifiersDetail,
                                &pSecondGrab->modifiersDetail,
                                (unsigned short)AnyModifier))
        return FALSE;
 
    if (DetailSupersedesSecond(&pFirstGrab->detail,
                               &pSecondGrab->detail, (unsigned short)AnyKey))
        return TRUE;
 
    return FALSE;
}

Bool
GrabMatchesSecond(pFirstGrab, pSecondGrab)
    GrabPtr pFirstGrab, pSecondGrab;
{
    if (pFirstGrab->devid != pSecondGrab->devid)
        return FALSE;
 
    if (GrabSupersedesSecond(pFirstGrab, pSecondGrab) ||
        GrabSupersedesSecond(pSecondGrab, pFirstGrab))
        return TRUE;
 
    if (DetailSupersedesSecond(&pSecondGrab->detail, &pFirstGrab->detail,
                               (unsigned short)AnyKey)
        &&
        DetailSupersedesSecond(&pFirstGrab->modifiersDetail,
                               &pSecondGrab->modifiersDetail,
                               (unsigned short)AnyModifier))
        return TRUE;
 
    if (DetailSupersedesSecond(&pFirstGrab->detail, &pSecondGrab->detail,
                               (unsigned short)AnyKey)
        &&
        DetailSupersedesSecond(&pSecondGrab->modifiersDetail,
                               &pFirstGrab->modifiersDetail,
                               (unsigned short)AnyModifier))
        return TRUE;
 
    return FALSE;
}

int
AddPassiveGrabToList(pGrab)
    GrabPtr pGrab;
{
    GrabPtr grab;
    XNCANVAS cv;
 
    for (grab = xcs_passivegrabs(pGrab->window); grab; grab = grab->win_next)
    {
        if (GrabMatchesSecond(pGrab, grab))
        {
            if (pGrab->client != grab->client)
            {
                FreeGrab(pGrab);
                return BadAccess;
            }
        }
    }
       
    if (!xcs_optional(pGrab->window) && !MakeWindowOptional (pGrab->window))
    {
        FreeGrab(pGrab);
        return BadAlloc;
    }
    pGrab->win_next = xcs_passivegrabs(pGrab->window);
    xcs_setpassivegrabs(pGrab->window, pGrab);

    /*
     * chain the grab onto the passive list
     */
    pGrab->all_next = passive_grab_chain;
    passive_grab_chain = pGrab;

    /*
     * mark the grab record as being a passive
     */
    pGrab->passive = TRUE;

    /*
     * mark the canvas as having a grab on it
     */
    cv = (XNCANVAS) entity_addr(pGrab->window);
    if (pGrab->devid == PTR_ID) {
	cv->button_grab = TRUE;
    } else {
	cv->key_grab = TRUE;
    }
    return Success;
}

/* the following is kinda complicated, because we need to be able to back out
 * if any allocation fails
 */
 
Bool
DeletePassiveGrabFromList(pMinuendGrab)
    GrabPtr pMinuendGrab;
{
    register GrabPtr grab;
    GrabPtr *deletes, *adds;
    Mask ***updates, **details;
    int i, ndels, nadds, nups;
    Bool ok;
 
#define UPDATE(mask,exact) \
        if (!(details[nups] = DeleteDetailFromMask(mask, exact))) \
          ok = FALSE; \
        else \
          updates[nups++] = &(mask)
 
    i = 0;
    for (grab = xcs_passivegrabs(pMinuendGrab->window); grab; grab = grab->win_next)
        i++;
    if (!i)
        return TRUE;
    deletes = (GrabPtr *)ALLOCATE_LOCAL(i * sizeof(GrabPtr));
    adds = (GrabPtr *)ALLOCATE_LOCAL(i * sizeof(GrabPtr));
    updates = (Mask ***)ALLOCATE_LOCAL(i * sizeof(Mask **));
    details = (Mask **)ALLOCATE_LOCAL(i * sizeof(Mask *));
    if (!deletes || !adds || !updates || !details)
    {
        if (details) DEALLOCATE_LOCAL(details);
        if (updates) DEALLOCATE_LOCAL(updates);
        if (adds) DEALLOCATE_LOCAL(adds);
        if (deletes) DEALLOCATE_LOCAL(deletes);
        return FALSE;
    }
    ndels = nadds = nups = 0;
    ok = TRUE;
    for (grab = xcs_passivegrabs(pMinuendGrab->window);
         grab && ok;
         grab = grab->win_next)
    {
        if ((grab->client != pMinuendGrab->client) ||
            !GrabMatchesSecond(grab, pMinuendGrab))
            continue;
        if (GrabSupersedesSecond(pMinuendGrab, grab))
        {
            deletes[ndels++] = grab;
        }
        else if ((grab->detail.exact == AnyKey)
                 && (grab->modifiersDetail.exact != AnyModifier))
        {
            UPDATE(grab->detail.pMask, pMinuendGrab->detail.exact);
        }
        else if ((grab->modifiersDetail.exact == AnyModifier)
                 && (grab->detail.exact != AnyKey))
        {
            UPDATE(grab->modifiersDetail.pMask,
                   pMinuendGrab->modifiersDetail.exact);
        }
        else if ((pMinuendGrab->detail.exact != AnyKey)
                 && (pMinuendGrab->modifiersDetail.exact != AnyModifier))
        {
            GrabPtr pNewGrab;
 
            UPDATE(grab->detail.pMask, pMinuendGrab->detail.exact);
 
            pNewGrab = create_grab(grab->client, grab->window,
                                  grab->devid,
                                  pMinuendGrab->detail.exact,
				  AnyModifier,
                                  (Bool)grab->ownerEvents,
                                  (Bool)grab->keyboardMode,
                                  (Bool)grab->pointerMode,
 				  (Mask)grab->eventMask,
                                  grab->confineTo, grab->cursor);
            if (!pNewGrab)
                ok = FALSE;
            else if (!(pNewGrab->modifiersDetail.pMask =
                       DeleteDetailFromMask(grab->modifiersDetail.pMask,
                                         pMinuendGrab->modifiersDetail.exact))
                     ||
                     (!xcs_optional(pNewGrab->window) &&
                      !MakeWindowOptional(pNewGrab->window)))
            {
                FreeGrab(pNewGrab);
                ok = FALSE;
            }
            else
                adds[nadds++] = pNewGrab;
        }
        else if (pMinuendGrab->detail.exact == AnyKey)
        {
            UPDATE(grab->modifiersDetail.pMask,
                   pMinuendGrab->modifiersDetail.exact);
        }
        else
        {
            UPDATE(grab->detail.pMask, pMinuendGrab->detail.exact);
        }
    }
       
    if (!ok)
    {
        for (i = 0; i < nadds; i++)
            FreeGrab(adds[i]);
        for (i = 0; i < nups; i++)
            xfree(details[i]);
    }
    else
    {
        for (i = 0; i < ndels; i++)
            remove_grab(deletes[i]);
        for (i = 0; i < nadds; i++)
        {
	    XNCANVAS cv;

            grab = adds[i];
	    grab->win_next = xcs_passivegrabs(grab->window);
	    xcs_setpassivegrabs(grab->window, grab);

	    /*
	     * chain the grab onto the passive list
	     */
	    grab->all_next = passive_grab_chain;
	    passive_grab_chain = grab;

	    /*
	     * mark the grab record as being a passive
	     */
	    grab->passive = TRUE;

	    /*
	     * mark the canvas as having a grab on it
	     */
	    cv = (XNCANVAS) entity_addr(grab->window);
	    if (grab->devid == PTR_ID) {
		cv->button_grab = TRUE;
	    } else {
		cv->key_grab = TRUE;
	    }
        }
        for (i = 0; i < nups; i++)
        {
            xfree(*updates[i]);
            *updates[i] = details[i];
        }
    }
    DEALLOCATE_LOCAL(details);
    DEALLOCATE_LOCAL(updates);
    DEALLOCATE_LOCAL(adds);
    DEALLOCATE_LOCAL(deletes);
    return ok;
 
#undef UPDATE
}



/*
 * removes the specified grab.
 */
void
remove_grab(grab)
    GrabPtr grab;
{
    unlink_grab(grab);
    grab->passive = FALSE;
    if (!grab->active)
	FreeGrab(grab);
}


void
cleanup_passivegrabs(cv)
    REF cv;
{
    GrabPtr grab_list, next;

    while (grab_list = xcs_passivegrabs(cv)) {
	remove_grab(grab_list);
    }
    return;
}


int	/* boolean */
is_a_child_of(child, parent)
    REF child, parent;
{
    while (!equal_ref(child, parent) && !equal_ref(child, NULLREF))
	child = cs_parent(child);

    return equal_ref(child, NULLREF) ? FALSE : TRUE;
}

/*
 * return a canvas or null indicating whether this event would normally be
 * delivered to this client on this canvas.  In other words, was this 
 * event destined for delivery to this client, regardless of the grab?
 * If so, return the canvas that it would have been delivered on.
 *
 * If the delivery canvas turns out to be a NeWS canvas, NULL is returned
 * REMIND: this may need to change at a later date but will be hard to do.
 *
 * This is a tricky piece of code that assumes certain things about code
 * elsewhere in the server... (like input.c)
 */
REF
would_normally_receive(ee, event, dev_id, event_mask)
    struct execution_environment *ee;
    struct corpus *event;
    int dev_id;
    Mask event_mask;
{
    REF cv, focus_win;
    REF start_win, terminate_win;
    register ClientPtr client;

    assert(pointer_grab.grabbed || keyboard_grab.grabbed);
    client = clients[ee->xcid];
    assert(client != NullClient);

    focus_win = get_currentinputfocus();

    if (event_mask & (EnterWindowMask | LeaveWindowMask)) {
	cv = getref(&event->corpus.event.canvas);
	if (xcs_x(cv) && (x_window_client_mask(cv, client) & event_mask))  {
	    return cv;
	} else {
	    return NULLREF;
	}
    } else {
	cv = cs_locatecanvasinglobalroot(event->corpus.event.loc_x,
			event->corpus.event.loc_y);
    }

    if (dev_id == PTR_ID || is_a_child_of(cv, focus_win))
	start_win = cv;
    else
	start_win = focus_win;

    if (dev_id == PTR_ID)
	terminate_win = global_root();
    else
	terminate_win = focus_win;

    /*
     * We want to walk up the tree, from canvas under the mouse 
     * to the grab window, root or focus window.  If we find a
     * canvas that is interested in the event, remember it.
     */
    cv = start_win;
    while (!is_ref_zero(cv)) {
	if (xcs_x(cv)) {
            if (xcs_allmask(cv) & event_mask)
	        break;
	    if (xcs_suppmask(cv) & event_mask) {
	        cv = NULLREF;
	        break;
	    }
	}
	if (equal_ref(cv, terminate_win))
	    break;
	cv = cs_parent(cv);
    }

    /*
     * now that we have the canvas the event is going to match, 
     * see if our client is interested.
     */
    if (!is_ref_zero(cv)
      && xcs_x(cv)
      && (x_window_client_mask(cv, client) & event_mask))
        return cv;
    else
	return NULLREF;
}


/*
 * Do NeWS=>X11 name/action mapping.  This code mimics what happens
 * in the distributeevent() tree (nucleus/input.c)
 */
static void
name_action_mapping(dev_id, event)
    int dev_id;
    struct corpus *event;
{
    register struct object *repl_obj;

    if (dev_id == KBD_ID) {
	assert(event->corpus.event.name.value.integer >= 0x6f00
	       && event->corpus.event.name.value.integer < 0x7f00);
	event->corpus.event.name.value.integer -= (0x6F00 - 7);
    }
    return;
}


/*
 * given that we want to send this event down the wire to a client,
 * do so here.
 */
static
writegrabbedXevent(ee, dev_id, event, grab, event_mask, setclientdata)
    struct execution_environment *ee;
    int dev_id;
    struct corpus *event;
    ActiveGrab *grab;
    Mask event_mask;
    int setclientdata;
{
    REF scv;

    /*
     * we now have to do name/action replacement and send it off to the client.
     *
     * ALL kbd events get sent to client.  Ptr events must be in event mask
     */

    if ((dev_id==KBD_ID)
      || (event_mask & grab->grab->eventMask)
      || grab->grab->ownerEvents) {
	/*
	 * Since the grab interests are NeWS interests,
	 * we haven't yet set the "source" window into
	 * the ClientData field of the event. Do the
	 * lookup now and set it. This is used by the
	 * X event handlers in Xwrite.c. ClientData is
	 * typically null before we set it.
	 */
	if (setclientdata) {
	    REF ocd;

	    scv = cs_locatecanvasinglobalroot((int)event->corpus.event.loc_x,
		(int)event->corpus.event.loc_y);
	    ocd = getref(&event->corpus.event.client_data);
	    set_object_from_ref(&event->corpus.event.client_data, scv);
	    incref(scv);
	    decref(ocd);
	}

	name_action_mapping(dev_id, event);
        writeXevent(ee, event);
	if (! equal_object(&event->corpus.event.name, &motion_keyword))
	    FlushClientOutput(clients[ee->xcid]);
    } else {	/* discarding event due to lack of interest */
	if (dev_id == PTR_ID)		/* we aren't calling button_fields */
	    unblockinputqueue();
    }
    return;
}


/*
 * create and express interest in an event for a client
 */
int
make_active_interest(dev_id, client, interest)
    unsigned char dev_id;
    ClientPtr client;
    struct object *interest;
{
    struct object evi, template_obj;
    struct corpus *template;

    assert(interest->type == null_type);
    createevent(&evi);
    if (dev_id == KBD_ID) {
	template_obj = keyboard_template;
    } else {
	assert(dev_id == PTR_ID);
	template_obj = pointer_template;
    }
    event_copy((REF *) &evi, (REF *) &template_obj);
    assert(refcount_of(evi) == 1);
    tangle_event((struct execution_environment *)
		entity_addr(client->input_agent), corpus_of(evi));
    assert(refcount_of(evi) == 2);

    *interest = evi;
    return Success;
}

/*
 * shoot the given interest.  It is guarenteed to have had interest expressed
 * upon it.
 */
int
remove_active_interest(interest)
    struct object *interest;
{
    if (!is_ref_zero(*interest)) {
	assert(refcount_of(*interest) >= 2);
	untangle_event(corpus_of(*interest));
	object_decref(interest);
	clear_object(interest);
    }
    return Success;
}


/*
 * refreeze a grab.
 */
void
refreeze(grab, dev_id)
    ActiveGrab *grab;
    unsigned char dev_id;
{
    assert(grab->grabbed);
    switch (dev_id) {
        case PTR_ID:
            grab->ptr_frozen = TRUE;
            grab->grab->pointerMode = GrabModeSync;
            break;
        case KBD_ID:
            grab->kbd_frozen = TRUE;
            grab->grab->keyboardMode = GrabModeSync;
            break;
        default:
            assert(0);
    }
    grab->sync_client = (ClientPtr) 0;
    return;
}


/*
 * If a grab is frozen because of an event, then that event gets saved
 * in case the client wants to replay it.  This will happen during
 * activation of a passive grab, or during processing of an AllowEvent
 * with arguements SyncPointer or SyncKeyboard.
 *
 * NOTE::: we have to make a *full* copy of the event, as we may want
 * to redistribute it, and the grab code translates it into X-speak.
 */
static void
save_replay_event(grab, event)
    ActiveGrab *grab;
    struct corpus *event;
{
    int serial;
    REF newev;

    assert(event->type != null_type);
    if (grab->replay_event.type != null_type) {
	assert(grab->replay_event.type == event_type);
	decref(grab->replay_event);
    }
    grab->replay_event = pnew(NO_POOL, event_type, 0);
    assign_ref(newev, event);
    event_copy(&grab->replay_event, &newev);

    serial = event->corpus.event.serial;
    if (grab->grab->serial < serial)
	grab->grab->serial = serial;
    return;
}


/*
 * Replay the freeze event.  From the X protocol: "... [the] grab is
 * released and that event is completely reprocessed, but this time
 * ignoring any passive grabs at or above (towards the root) the 
 * grab-window of the grab just released."
 *
 * In english: just redistribute the event.
 */
int
replay_freeze_event(event)
    REF event;
{
    struct corpus *evc;
    int serial;

    assert(event.type == event_type);

    /*
     * preserve the serial number.
     */
    evc = corpus_of(event);
    blockinputqueue(time_10secs);
    serial = evc->corpus.event.serial;
    enqueueX11Event(event, FALSE);
    evc->corpus.event.serial = serial;
    unblockinputqueue();

    return TRUE;
}


/*
 * reprocess an event.  This entails deciding what the event is, and
 * calling the correct handler for it.  This routine will eat a refcnt
 * to the object (actually writeXevent will).
 *
 * NOTE:::  because this code will eventually call writeXevent to get
 * this event delivered to the client, we have to fake the execution
 * stack.  Basically just push the event onto the stack.  writeXevent
 * will remove it (and do error detection).   
 */
void
reprocess_event(ee, event)
    struct execution_environment *ee;
    REF event;
{
    register struct object *obj;
    register struct corpus *evb = corpus_of(event);

    /*
     * figure out what the event is, and send it on its merry way
     */
    if (evb->corpus.event.name.type == integer_type) {		/* keystroke */
	assert(evb->corpus.event.name.value.integer >= 0x6f00);
        obj = &evb->corpus.event.action;
	if (equal_object(obj, &up_keyword))
	    grabkbdup_dist(ee, evb);
	else {
	    assert(equal_object(obj, &down_keyword));
	    grabkbddown_dist(ee, evb);
	}
    } else {							/* pointer */
        obj = &evb->corpus.event.name;
	if (equal_object(obj, &motion_keyword))		/* pointer motion */
	    grabptrmouse_dist(ee, evb);
	else if (equal_object(obj, &enter_keyword)	/* pointer misc */
		|| equal_object(obj, &exit_keyword)
		|| equal_object(obj, &keymapnotify_object))
	    grabptrmisc_dist(ee, evb);
	else {						/* pointer button */
	    assert(equal_object(obj, &but1_keyword)
		|| equal_object(obj, &but2_keyword)
		|| equal_object(obj, &but3_keyword)
		|| equal_object(obj, &but4_keyword)
		|| equal_object(obj, &but5_keyword));
            obj = &evb->corpus.event.action;
	    blockinputqueue(time_10secs);	/* button_fields will unblock */
	    if (equal_object(obj, &up_keyword))
		grabptrup_dist(ee, evb);
	    else {
		assert(equal_object(obj, &down_keyword));
		grabptrdown_dist(ee, evb);
	    }
	}
    }
    decref(event);
}


/*
 * thaw the specified grab in the case where its status has changed to 
 * FreezeNextEvent.  This entails unfreezing the device and releasing
 * events.  Note that we must carefully check the device status 
 * after we release each event, as we may want to refreeze it.
 * We refreeze it if we send an event to the client who requested
 * the Sync.
 */
void
thaw_FreezeNextEvent(grab, dev_id)
    ActiveGrab *grab;
    unsigned char dev_id;
{
    register REF *event;
    REF next, evref;
    register struct corpus *evc;
    struct execution_environment *ee;
    register enum type type;


    assert(dev_id == PTR_ID || dev_id == KBD_ID);
    assert(grab != (ActiveGrab *) 0);

    /*
     * if there are events frozen in the queue, release them until
     * we come across one that causes us to refreeze the queue.  Note that
     * if an event cannot cause a refreeze, it also cannot cause the grab
     * to be lifted.
     */  
    ee = current_process;

    if (grab == &keyboard_grab)
	type = integer_type;		/* keyboard grab */
    else {
	type = name_type;		/* pointer grab */
	assert(grab == &pointer_grab);
    }

    event = &queued_events;
    while (event->type != null_type) {
	assert(event->type == event_type);
        assert(grab->grabbed);
	evc = corpus_of(*event);
	if (evc->corpus.event.name.type == type) {
	    if (equal_object(&evc->corpus.event.action, &up_keyword) ||
			equal_object(&evc->corpus.event.action, &down_keyword))
	        break;
	    /*
	     * if the event wasn't a press or release from the device that got
	     * synced, we can continue distributing events.
	     */
	    next = evc->corpus.event.next;
	    evref = *event;
	    *event = next;
	    reprocess_event(ee, evref);
	    /*
	     * sigh; we have to start at the beginning again, as the
	     * queue probably has been manipulated out from under us.
	     */
	    event = &queued_events;
	} else {
	    event = &evc->corpus.event.next;
	}
    }

    /*
     * now process the event that is causing the refreeze.
     * If there is no such event, leave in FreezeNextMode
     */
    if (event->type != null_type) {
	/* update grab queue */
	next = evc->corpus.event.next;
	evref = *event;
	*event = next;
        assert(grab->grabbed);

	/* process the event */
	save_replay_event(grab, corpus_of(evref));
        reprocess_event(ee, evref);

        /*
         * Now, if the delivery of this event did not release the grab,
         * refreeze the queue.
         */
        if (grab->grabbed)
            refreeze(grab, dev_id);
    } else {
	/*
	 * update queue_tail only if we hit the end of queued_events
	 */
	queue_tail = event;
    }

    return;
}

/*
 * thaw both grabs event queues in time order (merge sort them) in the
 * case where the status of both grabs has changed to FreezeBothNextEvent.
 * Use the same considerations about Freezing as thaw_FreezeNextEvent()
 */
void
thaw_FreezeBothNextEvent(client)
    ClientPtr client;
{
    REF *event, next, evref;
    register struct corpus *evc;
    register struct execution_environment *ee;
    register ActiveGrab *grab;

    /*
     * if there are events frozen in the queue, release them in
     * order or their timestamps, until we get to one that causes
     * us to refreeze both queues.
     */
    ee = current_process;

    /*
     * Calling reprocess_event() is only useful on devices
     * that are grabbed (see comment in release_queued_events())
     * so if one of the devices is not grabbed then first call
     * release_queued_events() on that device. At this point we know that
     * at least one of the devices is grabbed.
     *
     */
    if (!keyboard_grab.grabbed)
        if (!pointer_grab.kbd_frozen && !keyboard_grab.kbd_frozen)
	    release_queued_events(&keyboard_grab);
    if (!pointer_grab.grabbed)
        if (!pointer_grab.ptr_frozen && !keyboard_grab.ptr_frozen)
	    release_queued_events(&pointer_grab);

    event = &queued_events;
    while (event->type != null_type) {
	assert(event->type == event_type);
	evc = corpus_of(*event);
	if (evc->corpus.event.name.type == integer_type) {
	    grab = &keyboard_grab;		/* keyboard grab */

	    /*
	     * Someone else has the keyboard grabbed and it's still
	     * frozen on their behalf.
	     */
	    if (grab->grabbed && grab->kbd_frozen) {
		event = &evc->corpus.event.next;
		continue;
	    }
	} else {
	    grab = &pointer_grab;		/* pointer grab */
	    assert(evc->corpus.event.name.type == name_type);

	    /*
	     * Someone else has the pointer grabbed and it's still
	     * frozen on their behalf.
	     */
	    if (grab->grabbed && grab->ptr_frozen) {
		event = &evc->corpus.event.next;
		continue;
	    }
	}
	if ((equal_object(&evc->corpus.event.action, &up_keyword) ||
			equal_object(&evc->corpus.event.action, &down_keyword)
			&& grab->grabbed &&
			grab->grab->client == grab->sync_client))
	    break;
	/*
	 * if the action isn't an UpTransition or a DownTransition,
	 * then this isn't a Press or Release event, so we can process
	 * it
	 */
	next = evc->corpus.event.next;
	evref = *event;
	*event = next;
	reprocess_event(ee, evref);
	/*
	 * sigh; we have to start at the beginning again, as the
	 * queue probably has been manipulated out from under us.
	 */
	event = &queued_events;
    }

    /*
     * now process the event that is causing the refreeze.
     * If there is no such event, leave in FreezeNextMode
     */
    if (event->type != null_type) {
	/* update grab queue */
	next = evc->corpus.event.next;
	evref = *event;
	*event = next;

	/* process the event */
	save_replay_event(grab, corpus_of(evref));
        reprocess_event(ee, evref);

	/*
	 * Ok, here's the scene. We were thawing the frozen
	 * events from the "freeze queue" when we noticed an up or down
	 * event from a device that was grabbed by the sync'ing client.
	 * So, we reprocessed the event (just above). Now that reprocessed
	 * event was either (conceptually) delivered to the client and we
	 * refreeze both devices OR the event was an up event and delivering
	 * it caused the grab (which was passive) to be released and we
	 * don't refreeze the devices.
	 */
	if (grab->grabbed) {
	    /*
	     * The device is still grabbed, so go ahead and refreeze
	     * both devices.
	     */
	    if (pointer_grab.grabbed && pointer_grab.grab->client == client)
	        refreeze(&pointer_grab, PTR_ID);
	    else if (keyboard_grab.grabbed) {
	        keyboard_grab.ptr_frozen = TRUE;
	        make_active_interest(PTR_ID,
		    keyboard_grab.grab->client,
		    &keyboard_grab.grab->freeze_interest);
	    }

	    if (keyboard_grab.grabbed && keyboard_grab.grab->client == client)
	        refreeze(&keyboard_grab, PTR_ID);
	    else {
	        pointer_grab.kbd_frozen = TRUE;
	        make_active_interest(KBD_ID,
		    pointer_grab.grab->client,
		    &pointer_grab.grab->freeze_interest);
	    }
	}
    } else {
	/*
	 * update queue_tail only if we hit the end of queued_events
	 */
	queue_tail = event;
    }

    return;
}

/*
 * completely thaw the freeze queue for the given active grab.   This device
 * may not actually be grabbed, but may just be frozen.   The device grab may
 * get deactivated at any moment during this thaw, so we have to keep the
 * grab structure clean (and up to date).
 *
 * If the device is not grabbed (i.e. it is only frozen), we just re-enqueue
 * the events.  If it is grabbed, we need to reprocess the events and send
 * them down the pipe to the grabbing client.
 */
void
completely_thaw(grab)
    ActiveGrab *grab;
{
    if (grab->grabbed) {
        register REF *event;
	register struct corpus *evc;
	REF next, evref;
        struct execution_environment *ee;
	register enum type type;

        ee = current_process;
	if (grab == &keyboard_grab)
	    type = integer_type;	/* keyboard grab */
	else {
	    type = name_type;	/* pointer grab */
	    assert(grab == &pointer_grab);
	}

        event = &queued_events;
        while (event->type != null_type) {
            assert(event->type == event_type);
	    evc = corpus_of(*event);
            assert(!evc->corpus.event.is_queued);
	    if (evc->corpus.event.name.type == type) {
                next = evc->corpus.event.next;
		evref = *event;
                *event = next;
		/* queue has to be in good shape */
                reprocess_event(ee, evref);
		/*
		 * sigh; we have to start at the beginning again, as the
		 * queue probably has been manipulated out from under us.
		 */
		event = &queued_events;
	    } else {
		event = &evc->corpus.event.next;
	    }
	    queue_tail = event;
        }
    } else {
        release_queued_events(grab);
    }
    return;
}

/*
 * Release all queued event without respect to a grab.  Used when
 * grabs relating to this device have completely disappeared
 *
 * We are enqueueing the events rather than just redistributing them
 * so that we will get the full effects of any other grabs that may
 * be active at the time of the thaw.  If we redistributed them, we
 * might miss a freeze that came about as a result of one of the
 * redistributed events..
 */
void
release_queued_events(grab)
    ActiveGrab *grab;
{
    REF *event;
    register struct corpus *evc;
    REF next;
    register int serial;
    register enum type type;

    if (grab == &keyboard_grab)
	type = integer_type;	/* keyboard grab */
    else {
	type = name_type;	/* pointer grab */
	assert(grab == &pointer_grab);
    }

    event = &queued_events;
    blockinputqueue(time_10secs);
    while (event->type != null_type) {
	assert(event->type == event_type);
	evc = corpus_of(*event);
	next = evc->corpus.event.next;
	assert(!evc->corpus.event.is_queued);
	if (type == evc->corpus.event.name.type) {
            /*
             * this is a gross hack to preserve the serial number on the
             * events.  Don't try this at home kids...
             */
            serial = evc->corpus.event.serial;
            enqueueX11Event(getref(event), FALSE);
            evc->corpus.event.serial = serial;
	    *event = next;
	} else {
	    event = &evc->corpus.event.next;
	}
    }
    queue_tail = event;
    unblockinputqueue();

    return;
}


/*
 * this routine copies some *very* specific info from the old to the new
 * grab.  It is specific to the case where we are activating a grab
 * that is already active.
 *
 * DO NOT USE THIS FUNC FOR ANYTHING BUT THIS PURPOSE!!!!
 * It is not a general purpose grab copy (you've been warned! :-)
 */
void
copy_grab_interests(new, old)
    register GrabPtr new, old;
{
    new->grab_interest = old->grab_interest;
    object_incref(&new->grab_interest);
    new->freeze_interest = old->freeze_interest;
    object_incref(&new->freeze_interest);
    return;
}

/*
 * clear everything except the queued events
 */
void
clear_active_grab(grab)
    ActiveGrab *grab;
{
    grab->grabbed = 0;
    grab->time = time_0;
    grab->modstate = 0;
    grab->is_implicit = 0;
    grab->is_passive = 0;
    grab->activatingKey = 0;
    grab->buttons_down = 0;
    grab->grab = 0;
    grab->ptr_frozen = 0;
    grab->kbd_frozen = 0;
    if (grab->replay_event.type != null_type) {
	assert(grab->replay_event.type == event_type);
	decref(grab->replay_event);
	zero_ref(grab->replay_event);
    }
    grab->sync_client = 0;
    return;
}


#ifdef DEBUG

/*
 * This routine attempts to validate the state of grabs.
 *
 * Specifically, it asserts:
 *	- If a device is grabbed, there is a grab interest.
 *	- If a grab has either device in Sync mode, the dev_frozen
 *		bit is set in the appropriate structure.
 *	- If a grab does not have the other device in Sync mode, and the
 *		other device is grabbed, there should not be a freeze
 *		interest.  Nothing else can be guarenteed.
 */
void
validate_grab_state()
{
    if (pointer_grab.grabbed) {
	assert(pointer_grab.grab->grab_interest.type == event_type);

	if (pointer_grab.grab->pointerMode == GrabModeSync)
	    assert(pointer_grab.ptr_frozen);
	if (pointer_grab.grab->keyboardMode == GrabModeSync)
	    assert(pointer_grab.kbd_frozen);

	if (keyboard_grab.grabbed && !pointer_grab.kbd_frozen)
	    assert(pointer_grab.grab->freeze_interest.type == null_type);
    }

    if (keyboard_grab.grabbed) {
	assert(keyboard_grab.grab->grab_interest.type == event_type);

	if (keyboard_grab.grab->keyboardMode == GrabModeSync)
	    assert(keyboard_grab.kbd_frozen);
	if (keyboard_grab.grab->pointerMode == GrabModeSync)
	    assert(keyboard_grab.ptr_frozen);

	if (pointer_grab.grabbed && !keyboard_grab.kbd_frozen)
	    assert(keyboard_grab.grab->freeze_interest.type == null_type);
    }
    return;
}

#endif



/*
 * Activate a grab.  This handles freezing devices, confining the pointer,
 * changing the cursor, notification events, etc.
 */
int
activate_grab(dev_id, grab, time, is_implicit, is_passive)
	unsigned char dev_id;
	GrabPtr grab;
	TimeStamp time;
	int is_implicit;
	int is_passive;
{
    register ActiveGrab *active_grab, *other_grab;
    struct object in_name, out_name;
    register int already_grabbed = 0, other_frozen = 0, dev_is_sync = 0;
    struct object cvin, cvout;
    REF oldcanvas;
    int detailpointer;

    if (grab->devid == PTR_ID) {
	active_grab = &pointer_grab;
	other_grab = &keyboard_grab;
	out_name = get_cache(grabexitnotify_keyword);
	in_name = get_cache(grabenternotify_keyword);
    	last_ptrgrab_time = time;
	if (active_grab->grabbed)
	    oldcanvas = active_grab->grab->window;
	else
	    oldcanvas = CanvasUnderMouse;
	detailpointer = FALSE;
	motionHintCanvas = (XNCANVAS) 0;
    } else {
	assert(grab->devid == KBD_ID);
	active_grab = &keyboard_grab;
	other_grab = &pointer_grab;
	out_name = get_cache(grabfocusoutnotify_keyword);
	in_name = get_cache(grabfocusinnotify_keyword);
	if (active_grab->grabbed)
	    oldcanvas = active_grab->grab->window;
	else {
	    /* special case handling for PointerRoot */
	    oldcanvas = get_currentinputfocus();	
	    if (equal_ref(global_root(), oldcanvas))
		oldcanvas = getref(&redistribute_keyword);
	}
	detailpointer = TRUE;
    }
    if (already_grabbed = active_grab->grabbed) {
	dev_is_sync = Device_frozen(dev_id, active_grab);
        other_frozen = OtherDevice_frozen(dev_id, active_grab);
    }

    /*
     * Confine cursor if necessary
     */
    if (!is_ref_zero(grab->confineTo)) {
	assert(grab->confineTo.type == xn_canvas_type);
	assert(cs_viewable(grab->confineTo));
	ConfineCursorToWindow(grab->confineTo, floorfr(lastEventX),
			floorfr(lastEventY));
    } else if (active_grab == &pointer_grab) {
	ConfineCursorToWindow(NULLREF, floorfr(lastEventX),
			floorfr(lastEventY));
    }

    /*
     * Post Crossing or Focus events 
     */
    /*
     * Enter/Leave event from old window into Grab window, without
     * moving the cursor
     */
    assert(grab->window.type == xn_canvas_type);

    set_object_from_ref(&cvout, oldcanvas);
    set_object_from_ref(&cvin, grab->window);
    post_crossings(&cvout, &cvin, &out_name, &in_name,
	   detailpointer, lastEventX, lastEventY, time, TRUE);

    /*
     * Change device status
     */
    active_grab->grabbed = TRUE;
    active_grab->time = time;
    active_grab->modstate = get_mod_mask((struct corpus *) 0);
    /*
     * The device will be frozen if the grab wants to put it into Synchronous
     * mode OR if it is the secondary device and already in Synchronous mode.
     */
    if (dev_id == PTR_ID) {
	active_grab->ptr_frozen = (grab->pointerMode == GrabModeSync);
	active_grab->kbd_frozen |= (grab->keyboardMode == GrabModeSync);
    } else {
	active_grab->kbd_frozen = (grab->keyboardMode == GrabModeSync);
	active_grab->ptr_frozen |= (grab->pointerMode == GrabModeSync);
    }

    /*
     * Change cursor
     */
    if (already_grabbed && dev_id == PTR_ID)
	cs_releasecursor();
    if (!is_ref_zero(grab->cursor))
        cs_grabcursor(grab->cursor, grab->window);


    /*
     * express interest in kbd & ptr events
     */

    /*
     * First, do we already have an active grab on this device?  If so
     * we just want to bring its state up to snuff (ie, maybe thaw it)
     */
    if (already_grabbed) {
	assert(!is_implicit && !is_passive);
	copy_grab_interests(grab, active_grab->grab);
	active_grab->grab->active = FALSE;
	if (!active_grab->grab->passive)
	    FreeGrab(active_grab->grab);
	else
	    clear_passive_grab(active_grab->grab);
        active_grab->grab = grab;

	/*
	 * if we just went from Sync to Async on the other dev, nuke
	 * the freeze interest.
	 */
	if (!OtherDevice_frozen(dev_id, active_grab)) {
	    remove_active_interest(&active_grab->grab->freeze_interest);
	}

	active_grab->is_implicit = 0;
	active_grab->is_passive = 0;
    } else {
        /* we do not already have an active grab on this device, so...
         *
         * First check and see if the another active grab has frozen this device
         * If so, unexpress that interest.  WE want the events.
         */
        active_grab->is_implicit = is_implicit;
        active_grab->is_passive = is_passive;
        active_grab->grab = grab;
        if (other_grab->grabbed && Device_frozen(dev_id,other_grab)) {
	    assert(active_grab->grab->client == other_grab->grab->client);
	    remove_active_interest(&other_grab->grab->freeze_interest);
        }

        /*
         * Now express interest in events from the device that we are grabbing
         */
        make_active_interest(dev_id, active_grab->grab->client,
				&active_grab->grab->grab_interest);
    }

    /*
     * release queued events if Async is requested AND one of the 
     * following conditions is met:
     *    1. we were in sync mode to start w/
     *    2. the other grab has this dev frozen and the client of
     *       the two grabs are the same
     */
    if (!Device_frozen(dev_id, active_grab)) {
	if (dev_is_sync) {
	    release_queued_events(active_grab);
	} else if (other_grab->grabbed && Device_frozen(dev_id, other_grab)
    		&& other_grab->grab->client == active_grab->grab->client) {
	    release_queued_events(active_grab);
	    xgrab_should_buffer = 0;
	}
    }
    /* Now we see what we need to do w/ regard to the other device
     * We don't care about the case where Async is specified for
     * the other device because the protocol says that the event
     * should be unchanged in that case.  So we only look at the
     * case where the request asks to freeze the other device.
     */
    if (OtherDevice_frozen(dev_id, active_grab)) {
	/*
	 * we want to freeze the other device.  We only need to 
	 * express an interest in it if the other device is not
	 * frozen already.
	 */
	if (!other_frozen && !other_grab->grabbed) {
            make_active_interest(OtherDev(dev_id), active_grab->grab->client,
                &active_grab->grab->freeze_interest);
	    xgrab_should_buffer = 1;
	}
    }

    assert(OtherDevice_frozen(dev_id, active_grab)
	? (   (other_grab->grabbed
	        && other_grab->grab->grab_interest.type == event_type)
	   || (!other_grab->grabbed
	        && active_grab->grab->freeze_interest.type == event_type))
	: (   (active_grab->grab->freeze_interest.type == null_type)));

    /*
     * mark grab as being used by an active grab
     */
    active_grab->grab->active = TRUE;

#ifdef DEBUG
    validate_grab_state();
#endif

    return Success;
}

/*
 * Opposite of activate_grab().
 */
int
deactivate_grab(dev_id, time)
    unsigned char dev_id;
    TimeStamp time;
{
    register ActiveGrab *active_grab, *other_grab;
    struct object in_name, out_name, cvin, cvout;
    REF oldcanvas;
    int detailpointer;

    if (dev_id == PTR_ID) {
        active_grab = &pointer_grab;
        other_grab = &keyboard_grab;
	out_name = get_cache(grabexitnotify_keyword);
	in_name = get_cache(grabenternotify_keyword);
	oldcanvas = CanvasUnderMouse;
	detailpointer = FALSE;
	motionHintCanvas = (XNCANVAS) 0;
    } else {
        assert(dev_id == KBD_ID);
        active_grab = &keyboard_grab;
        other_grab = &pointer_grab;
	out_name = get_cache(grabfocusoutnotify_keyword);
	in_name = get_cache(grabfocusinnotify_keyword);
	/* special case handling for PointerRoot */
	oldcanvas = get_currentinputfocus();	
        if (equal_ref(global_root(), oldcanvas))
	    oldcanvas = getref(&redistribute_keyword);
	detailpointer = TRUE;
    }

    if (!active_grab->grabbed)
	return Success;

    /* Unconfine the cursor */
    if (!is_ref_zero(oldcanvas) && !is_ref_zero(active_grab->grab->confineTo)) {
        assert(active_grab->grab->confineTo.type == xn_canvas_type);
    	/* REMIND - what does it mean if oldcanvas is null? */
        ConfineCursorToWindow(NULLREF, floorfr(lastEventX),
				floorfr(lastEventY));
    }

    /*
     * Change cursor back
     */
    if (dev_id == PTR_ID)
        cs_releasecursor();

    /*
     * send crossing events - from grab window to the canvas under mouse.
     * Don't actually warp the pointer.
     */

    assert(active_grab->grab->window.type == xn_canvas_type);
    set_object_from_ref(&cvout, active_grab->grab->window);
    set_object_from_ref(&cvin, oldcanvas);
    post_crossings(&cvout, &cvin, &out_name, &in_name,
	detailpointer, lastEventX, lastEventY, time, FALSE);

    /*
     * unexpress interest and thaw the grabs
     */

    /*
     * Do we want to transfer the interest to the other grab?
     *
     * If the other grab has this device frozen, we need to reinstate
     * the freeze interest on behalf of the other grab.  If the other grab
     * doesn't have this device frozen, just release any queued events.
     * In any case, we need to remove our grab interest.
     */
    remove_active_interest(&active_grab->grab->grab_interest);
    if (other_grab->grabbed && Device_frozen(dev_id, other_grab)) {
	/* it could already have a freeze interest */
	if (other_grab->grab->freeze_interest.type == null_type) {
	    make_active_interest(dev_id, other_grab->grab->client,
				&other_grab->grab->freeze_interest);
	}
    } else {
	release_queued_events(active_grab);
    }

    /*
     * remove the freeze interest if there is one.
     */
    if (active_grab->grab->freeze_interest.type != null_type)
	remove_active_interest(&active_grab->grab->freeze_interest);

    /*
     * We may want to thaw the queue if it isn't frozen by the other client.
     */
    if (!(other_grab->grabbed && OtherDevice_frozen(dev_id, other_grab))){
	release_queued_events(other_grab);
	xgrab_should_buffer = 0;
    }

    assert(active_grab->grab->grab_interest.type == null_type);
    assert(active_grab->grab->freeze_interest.type == null_type);

    /*
     * mark grab as not being used by an active grab
     */
    active_grab->grab->active = FALSE;

    /*
     * nuke grab records
     */
    if (!active_grab->grab->passive)
	FreeGrab(active_grab->grab);
    else
	clear_passive_grab(active_grab->grab);
    clear_active_grab(active_grab);

#ifdef DEBUG
    validate_grab_state();
#endif

    return Success;
}


/*
 * activate_passive_grab -
 *	Triggers a passive grab.  This routine assumes that the grab is
 *	really supposed to happen on this canvas.
 */
int
activate_passive_grab(cv, event, key, dev_id)
    XNCANVAS cv;
    struct corpus *event;
    int key;
    unsigned char dev_id;
{
    register GrabPtr win_grab;
    GrabRec tempGrab;
    struct execution_environment *ia;
    REF evt, oldevt;
    int shiftstate;
    ActiveGrab *grab;
    REF cvref;
    Mask oldmask;

    shiftstate = get_mod_mask(event) & 0xFF;
    if (dev_id == PTR_ID) {
	grab = &pointer_grab;
    } else {
	assert(dev_id = KBD_ID);
	grab = &keyboard_grab;
    }
    assign_ref(cvref, cv);

    assert(key < 256 && key > 0);
    assert(!grab->grabbed);

    assert(dev_id == PTR_ID ||
	(dev_id == KBD_ID
	    && event->corpus.event.name.value.integer > 0x6f00));

    win_grab = xcs_passivegrabs(cvref);
    tempGrab.window = cvref;
    tempGrab.devid = dev_id;
    tempGrab.detail.exact = key;
    tempGrab.detail.pMask = NULL;
    tempGrab.modifiersDetail.exact = shiftstate;
    tempGrab.modifiersDetail.pMask = NULL;
    for (; win_grab; win_grab = win_grab->win_next) {
        if (GrabMatchesSecond(&tempGrab, win_grab) &&
	    (win_grab->serial < event->corpus.event.serial))
	    break;
    }
    if (!win_grab)
	return 0;

    assert(equal_ref(win_grab->window, cvref));

    blockinputqueue(time_10secs);
    activate_grab(dev_id, win_grab, event->corpus.event.time, FALSE, TRUE);
    unblockinputqueue();

    /*
     * this code does some fairly evil things with the process stack and
     * the event that we want to get to the client.  Basically, it has
     * to hand the event to the distribution machinery
     * with respect to the client's Input Agent.  This means finding the
     * input agent for the client, and shoving the event onto that processes
     * stack.
     *
     * The event refcount is transferred to the input agents stack, and then
     * writeXevent does a decref on it.
     */
    assign_ref(oldevt, event);
    evt = pnew(NO_POOL, event_type, 0);
    event_copy(&evt, &oldevt);
    event = corpus_of(evt);

    if (dev_id == KBD_ID) {
        save_replay_event(&keyboard_grab, event);
        ia = (struct execution_environment *)
		entity_addr(keyboard_grab.grab->client->input_agent);
	oldmask = win_grab->eventMask;
	win_grab->eventMask |= KeyPressMask;
	keyboard_grab.modstate = shiftstate;
	keyboard_grab.activatingKey = key;
	grabkbddown_dist(ia, event);
	win_grab->eventMask = oldmask;
    } else {
        save_replay_event(&pointer_grab, event);
        ia = (struct execution_environment *)
		entity_addr(pointer_grab.grab->client->input_agent);
	oldmask = win_grab->eventMask;
	win_grab->eventMask |= ButtonPressMask;
	pointer_grab.modstate = shiftstate;
	blockinputqueue(time_10secs);
	grabptrdown_dist(ia, event);
	win_grab->eventMask = oldmask;
    }

    decref(evt);
    return 1;
}


static void
addEvToQueue(event)
    struct corpus *event;
{
    assign_ref(*queue_tail, event);
    object_incref(queue_tail);

    queue_tail = &event->corpus.event.next;
    clear_object(queue_tail);
    return;
}


/*
 * Do the correct thing with this event depending on the current
 * state of grabs.  Return true if we should attempt to send the
 * event to the client, false if the event should not be send
 * (eg. it has been buffered).  sync_end will be true if this is
 * an event that should end a SyncMode (ie. Button or Key Press but
 * not Movement).
 */
int
routegrabbedevent(event, dev_id, active_grab, other_grab, sync_end)
    register struct corpus *event;
    unsigned char dev_id;
    ActiveGrab *active_grab, *other_grab;
    int sync_end;
{
    /*
     * verify that the windows are still viewable
     *
     * This should already have been taken care of by DeleteWindowFromAnyEvent().
     */
    if (active_grab->grabbed
      && (is_ref_zero(active_grab->grab->window)
		|| !cs_viewable(active_grab->grab->window)))
	assert(0);

    if (other_grab->grabbed 
      && (is_ref_zero(other_grab->grab->window)
		|| !cs_viewable(other_grab->grab->window)))
	assert(0);

    /*
     * verify that the event is OK
     */
    assert(event->corpus.event.name.type == integer_type
      ||(event->corpus.event.name.type == name_type
	&&(equal_object(&event->corpus.event.name,&motion_keyword)
	 ||equal_object(&event->corpus.event.name,&enter_keyword)
	 ||equal_object(&event->corpus.event.name,&exit_keyword)
	 ||equal_object(&event->corpus.event.name,&keymapnotify_object)
	 ||equal_object(&event->corpus.event.name,&but1_keyword)
	 ||equal_object(&event->corpus.event.name,&but2_keyword)
	 ||equal_object(&event->corpus.event.name,&but3_keyword)
	 ||equal_object(&event->corpus.event.name,&but4_keyword)
	 ||equal_object(&event->corpus.event.name,&but5_keyword))));
    assert(event->corpus.event.action.type == null_type
     ||event->corpus.event.action.type == integer_type
     ||(event->corpus.event.action.type == name_type
      &&(equal_object(&event->corpus.event.action,&up_keyword)
       ||equal_object(&event->corpus.event.action,&down_keyword))));

    /*
     * now route event - possibly redistribute if we just deactivated the grab
     */
    if ((active_grab->grabbed && Device_frozen(dev_id, active_grab))
      || (other_grab->grabbed && Device_frozen(dev_id, other_grab)
          && xgrab_should_buffer)) {

	/*
	 * We are in Sync mode.  We always buffer in sync mode,
	 * so we will return false
	 */
	assert((active_grab->grabbed
		  && refcount_of(active_grab->grab->grab_interest) >= 2)
		|| (other_grab->grabbed
		  && refcount_of(other_grab->grab->freeze_interest) >= 2));

	addEvToQueue(event);
	return FALSE;

    } else if (active_grab->grabbed) {

	/*
	 * we are in Async or FreezeNextEvent mode
	 */
	assert(refcount_of(active_grab->grab->grab_interest) >= 2);
	if (Device_mode(dev_id, active_grab->grab) == FreezeNextEvent) {
	    /*
	     * Somebody did a SyncPointer or SyncKeyboard on us.  We want
	     * to deliver this event, and depending on what the event is,
	     * we *may* want to freeze and change the mode back to Sync.
	     */
	    assert(active_grab->grab->client == active_grab->sync_client);
	    if (sync_end) {
		save_replay_event(active_grab, event);
		refreeze(active_grab, dev_id);
	    }
	} else if (Device_mode(dev_id,active_grab->grab)==FreezeBothNextEvent) {
	    if (sync_end
	      && active_grab->grab->client == active_grab->sync_client) {
		save_replay_event(active_grab, event);
		refreeze(active_grab, dev_id);

		/*
		 * If the other device is also grabbed then just
		 * update the other grab's state
		 * so that routegrabbedevent will freeze the event.
		 *
		 * If the other device is not grabbed then we've got to do
		 * the freezing so make a freeze interest and update
		 * our XXX_frozen structure member.
		 */
		if (other_grab->grabbed)
		    refreeze(other_grab, OtherDev(dev_id));
		else {
		    if (dev_id == KBD_ID)
			active_grab->ptr_frozen = TRUE;
		    else
			active_grab->kbd_frozen = TRUE;
                    make_active_interest(OtherDev(dev_id),
			active_grab->grab->client,
                        &active_grab->grab->freeze_interest);
		}
	    }
	}
#ifdef DEBUG
	else {
	    assert(Device_mode(dev_id, active_grab->grab) == GrabModeAsync);
	}
#endif
	return TRUE;

    } else {
	REF evt;

	/* 
	 * We are not grabbed and not frozen another grab
	 */
	assert(!active_grab->grabbed && 
		(!other_grab->grabbed || !Device_frozen(dev_id, other_grab)));
	assert(active_grab->grab == 0);

	assign_ref(evt, event);
	distributeevent(&evt);
	distribution_count = 1;
    	return FALSE;
    }
}



void
grabkbddown_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    struct object name;

    name = event->corpus.event.name;
    writegrabbedXevent(ee, KBD_ID, event, &keyboard_grab, KeyPressMask, TRUE);
    keyboard_grab.modstate |= get_keybut_bit(&name, 0, 0);
    return;
}



void
grabkbdup_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    struct object name;

    name = event->corpus.event.name;
    writegrabbedXevent(ee, KBD_ID, event, &keyboard_grab, KeyReleaseMask, TRUE);
    keyboard_grab.modstate &= ~get_keybut_bit(&name,0,0);

    /*
     * if this is a passive grab, and the logical state of the grabbed key
     * is now up, release the grab
     */  
    if (keyboard_grab.is_passive && keyboard_grab.activatingKey ==
		(name.value.integer - DEVIDKBD + 7))
        deactivate_grab(KBD_ID, lastEventTime);
    return;
}


void
grabptrdown_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    struct object name;

    name = event->corpus.event.name;
    writegrabbedXevent(ee, PTR_ID, event, &pointer_grab, ButtonPressMask, TRUE);
    pointer_grab.modstate |= get_keybut_bit(&name, 0, 0);
    pointer_grab.buttons_down |= 1 << (get_physical_button_num(name) - 1);
    return;
}



void
grabptrup_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    struct object name;

    name = event->corpus.event.name;
    writegrabbedXevent(ee,PTR_ID,event,&pointer_grab,ButtonReleaseMask,TRUE);
    pointer_grab.modstate &= ~get_keybut_bit(&name, 0, 0);
    pointer_grab.buttons_down &= ~(1 << (get_physical_button_num(name) - 1));

    /*
     * if this is a passive grab, and the logical state of ALL buttons is
     * up, release the grab
     */  
    if (pointer_grab.is_passive && !pointer_grab.buttons_down)
        deactivate_grab(PTR_ID, lastEventTime);
    return;
}

void
grabptrmouse_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    register int buttons_down = 0;
    register struct object *limit, *objects;
    Mask eventmask;

    eventmask = pointer_grab.grab->eventMask;

    /*
     * now we need to decide what kind of event to send.  Given a MouseDragged
     * NeWS event, we can create a MotionNotify given the following masks:
     *		PointerMotionMask
     *		PointerMotionHintMask
     *		ButtonMotionMask
     *		Button[12345]MotionMask
     *
     * Search from the most general to the most specific (above order)
     */

    if (pointer_grab.grab->ownerEvents
      || (eventmask & (PointerMotionMask | PointerMotionHintMask))) {
	writegrabbedXevent(ee, PTR_ID, event, &pointer_grab, BUTTONMASK, TRUE);
    } else {			/* ButtonMotion* */
	/* find all buttons down */
        if (refcount_of(event->corpus.event.kstate) > 0) {
	    int button;
            objects=corpus_of(event->corpus.event.kstate)->corpus.array.objects;
            limit = objects +
                corpus_of(event->corpus.event.kstate)->corpus.array.size;
            while (objects < limit) {
		button = get_logical_button_num(*objects++);
		if (button >= 0)
                    buttons_down |= 1 << button;
            }
        }    
        if ((buttons_down && (eventmask & ButtonMotionMask))
          ||((buttons_down & (1<<Button1)) && (eventmask & Button1MotionMask))
          ||((buttons_down & (1<<Button2)) && (eventmask & Button2MotionMask))
          ||((buttons_down & (1<<Button3)) && (eventmask & Button3MotionMask))
          ||((buttons_down & (1<<Button4)) && (eventmask & Button4MotionMask))
          ||((buttons_down & (1<<Button5)) && (eventmask & Button5MotionMask))){
            writegrabbedXevent(ee,PTR_ID,event,&pointer_grab,BUTTONMASK,TRUE);
	}
    }

    return;
}

void
grabptrmisc_dist(ee, event)
    register struct execution_environment *ee;
    register struct corpus *event;
{
    Mask mask;

    if (equal_object(&event->corpus.event.name, &enter_keyword))
	mask = EnterWindowMask;
    else if (equal_object(&event->corpus.event.name, &exit_keyword))
	mask = LeaveWindowMask;
    else if (equal_object(&event->corpus.event.name, &keymapnotify_object))
	mask = KeymapStateMask;

    writegrabbedXevent(ee, PTR_ID, event, &pointer_grab, mask, FALSE);
    return;
}


/*******************************************/
/*          grabs initialization           */
/*******************************************/

initialize_grabs()
{
    anykey_object =		new_name_from_str("AnyKey");
    anybutton_object =		new_name_from_str("AnyButton");
    anymodifier_object =	new_name_from_str("AnyModifier");
    keymapnotify_object =	new_name_from_str("KeymapNotify");

    queue_tail =  &queued_events;
}


init_x_grabs()
{
    struct object *op;
    struct corpus *ev;
    DICT *dict;
    int i;

/*

%
% keyboard events
%
/XActiveGrabKeyboard createevent dup begin
    /Name /XNoTransDict ClassXInputMgr send def        % keyboard keycodes
    /Action 2 dict begin
	/DownTransition { grabkbddown } def
	/UpTransition   { grabkbdup } def
    currentdict end def
    /Canvas null def
    /Exclusivity true def
    /Synchronous true def
    /Priority 200 def			% greate than global input handler & X
					% clients but less than repeat handler 
end def

*/

    createevent(&keyboard_template);
    ev = corpus_of(keyboard_template);
    ev->corpus.event.is_exclusive = TRUE;
    ev->corpus.event.sync = TRUE;
    ev->corpus.event.priority = fracti(200);
    ev->corpus.event.systeminterest = TRUE;
    /* Name */
    set_typed_entity_object(&ev->corpus.event.name,
	dictionary_type, XKeyNamesDict);
    /* Action */
    dict = (DICT *) new_composite(X_client_pool, &ev->corpus.event.action,
	dictionary_type, 3, 0);
    op = FindObjectInDict(new_name_from_str("grabkbdup"), X11Package);
    define_object_in_dictionary(up_keyword, *op, dict, (ENTITY *) 0);
    op = FindObjectInDict(new_name_from_str("grabkbddown"), X11Package);
    define_object_in_dictionary(down_keyword, *op, dict, (ENTITY *) 0);

    /*
     * This sets the match masks in the event.  Don't try this at home
     */
    ev->corpus.event.is_interest = TRUE;
    ev->corpus.event.name_match = match_type(&ev->corpus.event.name);
    ev->corpus.event.action_match = match_type(&ev->corpus.event.action);
    setEventMatchMask(ev, TRUE, TRUE);
    ev->corpus.event.validMatchMask = TRUE;
    ev->corpus.event.is_interest = FALSE;


/*

/XRouteButton {		% event -> -
    dup /Action get {
	/DownTransition	{ grabptrdown }	def
	/UpTransition	{ grabptrup }	def
    } case
} def

/XGrabButtonsDict dictbegin
    /XButtonsDict ClassXInputMgr send {			% event key val
	pop { grabptrupdown } def			% event
    } forall
    /MouseDragged	{ grabptrmouse } def		% pointer motion
    /EnterEvent		{ grabptrmisc } def
    /ExitEvent		//EnterEvent def
    /KeymapNotify	//EnterEvent def
dictend def

%
% match pointer events instead
%
/XActiveGrabPointer createevent dup begin
    /Name XGrabButtonsDict def
    /Canvas null def
    /Exclusivity true def
    /Synchronous true def
    /Priority 200 def			% greate than global input handler & X
					% clients but less than repeat handler 
end def

*/

    createevent(&pointer_template);
    ev = corpus_of(pointer_template);
    ev->corpus.event.is_exclusive = TRUE;
    ev->corpus.event.sync = TRUE;
    ev->corpus.event.priority = fracti(200);
    ev->corpus.event.systeminterest = TRUE;
    /* Name */
    dict = (DICT *) new_composite(X_client_pool, &ev->corpus.event.name,
	dictionary_type, 10, 0);
    op = FindObjectInDict(new_name_from_str("grabptrupdown"), X11Package);
    define_object_in_dictionary(but1_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(but2_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(but3_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(but4_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(but5_keyword, *op, dict, (ENTITY *) 0);

    op = FindObjectInDict(new_name_from_str("grabptrmouse"), X11Package);
    define_object_in_dictionary(motion_keyword, *op, dict, (ENTITY *) 0);

    op = FindObjectInDict(new_name_from_str("grabptrmisc"), X11Package);
    define_object_in_dictionary(enter_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(exit_keyword, *op, dict, (ENTITY *) 0);
    define_object_in_dictionary(new_name_from_str("KeymapNotify"),
	*op, dict, (ENTITY *) 0);

    /*
     * This sets the match masks in the event.  Don't try this at home
     */
    ev->corpus.event.is_interest = TRUE;
    ev->corpus.event.name_match = match_type(&ev->corpus.event.name);
    ev->corpus.event.action_match = match_type(&ev->corpus.event.action);
    setEventMatchMask(ev, TRUE, TRUE);
    ev->corpus.event.validMatchMask = TRUE;
    ev->corpus.event.is_interest = FALSE;
}


