#ident "@(#)Xgrabint.c	24.14 91/07/11 LIBX11SERVER SMI"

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

#define NEED_EVENTS
#define NEED_REPLIES

#include <NeWS/PostScript.h>
#include <NeWS/input.h>

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/cache.h>
#include <X11server/input.h>

#include <X11server/grabs.h>

#include <sys/time.h>

#define POINTEREVENTS (ButtonPressMask|ButtonReleaseMask|EnterWindowMask \
		      |LeaveWindowMask|PointerMotionMask|PointerMotionHintMask \
		      |Button1MotionMask|Button2MotionMask|Button3MotionMask \
		      |Button4MotionMask|Button5MotionMask|ButtonMotionMask \
		      |KeymapStateMask)

#define AllModifiersMask ( \
        ShiftMask | LockMask | ControlMask | Mod1Mask | Mod2Mask | \
        Mod3Mask | Mod4Mask | Mod5Mask )

/* TEMP fix for braindamage */
extern void (* ReplySwapVector[256]) ();

/* various local and external proc decls */
extern GrabPtr	create_grab();
extern void	remove_grab();
extern void	FreeGrab();
extern int	routegrabbedevent();
extern void	thaw_FreezeNextEvent();
extern void	completely_thaw();
extern void	thaw_FreezeBothNextEvent();
extern int	replay_freeze_event();
extern void	grabkbdup_dist(), grabkbddown_dist();
extern void	grabptrup_dist(), grabptrdown_dist();
extern void	grabptrmisc_dist(), grabptrmouse_dist();
extern REF	would_normally_receive();
extern Mask	x_window_client_mask();
extern int	activate_passive_grab();
extern struct object keymapnotify_object;

/* external data structures */
extern KeySymsRec	curKeySyms;
extern CARD16		maxKeysPerModifier;
extern KeyCode		*modifierKeyMap;
extern ActiveGrab	keyboard_grab, pointer_grab;
extern TimeStamp	last_ptrgrab_time;
extern GrabPtr		passive_grab_chain;

/*********************************************************************/
/* X11 Request Handlers.  Called from DispatchRequest() (dispatch.c) */
/*********************************************************************/


/*
 *	Following procs are replacements for their equivalents in dispatch.c
 */

int
ProcGrabKey(client)
    ClientPtr       client;
{
    REQUEST(xGrabKeyReq);
    REF	  window;
    register GrabPtr	  grab;
    register int	  result;

    REQUEST_SIZE_MATCH(xGrabKeyReq);
    if ((stuff->pointerMode != GrabModeSync) &&
        (stuff->pointerMode != GrabModeAsync))
    {  
        client->errorValue = stuff->pointerMode;
        return BadValue;
    }
    if ((stuff->keyboardMode != GrabModeSync) &&
        (stuff->keyboardMode != GrabModeAsync))
    {
        client->errorValue = stuff->keyboardMode;
        return BadValue;
    }
    if (stuff->key != AnyKey
     && ((stuff->key > curKeySyms.maxKeyCode)
         || (stuff->key < curKeySyms.minKeyCode))) {
        client->errorValue = stuff->key;
        return BadValue;
    }
    if ((stuff->modifiers != AnyModifier) &&
        (stuff->modifiers & ~AllModifiersMask))
    {
        client->errorValue = stuff->modifiers;
        return BadValue;
    }
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;
    grab = create_grab(client, window, KBD_ID, stuff->key, stuff->modifiers,
	stuff->ownerEvents, stuff->keyboardMode, stuff->pointerMode,
	0L, NULLREF, NULLREF);
    if (!grab)
	return BadAlloc;

    return AddPassiveGrabToList(grab);
}

int
ProcUngrabKey(client)
    ClientPtr client;
{
    REQUEST(xUngrabKeyReq);
    REF	window;
    GrabRec	  	grab;

    REQUEST_SIZE_MATCH(xUngrabKeyReq);
#ifdef this_is_non_protocol
    REMIND
    if (stuff->key != AnyKey
     && ((stuff->key > curKeySyms.maxKeyCode)
         || (stuff->key < curKeySyms.minKeyCode)))
        return BadValue;			/*  REMIND: non-protocol */
#endif
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;
    if ((stuff->modifiers != AnyModifier) &&
        (stuff->modifiers & ~AllModifiersMask))
    {
        client->errorValue = stuff->modifiers;
        return BadValue;
    }
    grab.client = client;
    grab.devid = KBD_ID;
    grab.window = window;
    grab.modifiersDetail.exact = stuff->modifiers;
    grab.modifiersDetail.pMask = NULL;
    grab.detail.exact = stuff->key;
    grab.detail.pMask = NULL;
    clear_object(&grab.grab_interest);
    clear_object(&grab.freeze_interest);
    if (!DeletePassiveGrabFromList(&grab))
        return(BadAlloc);
    return Success;
}


int
ProcGrabButton(client)
    ClientPtr client;
{
    REQUEST(xGrabButtonReq);
    REF	  window, confine;
    register GrabPtr	  grab;
    register int	  result;
    REF			  cursor;

    REQUEST_SIZE_MATCH(xGrabButtonReq);
    if ((stuff->pointerMode != GrabModeSync) &&
        (stuff->pointerMode != GrabModeAsync))
    {
        client->errorValue = stuff->pointerMode;
        return BadValue;
    }
    if ((stuff->keyboardMode != GrabModeSync) &&
        (stuff->keyboardMode != GrabModeAsync))
    {
        client->errorValue = stuff->keyboardMode;
        return BadValue;
    }
    if ((stuff->modifiers != AnyModifier) &&
        (stuff->modifiers & ~AllModifiersMask))
    {
        client->errorValue = stuff->modifiers;
        return BadValue;
    }
    if ((stuff->ownerEvents != xFalse) && (stuff->ownerEvents != xTrue))
    {
        client->errorValue = stuff->ownerEvents;
        return BadValue;
    }
#ifdef this_is_non_protocol
    if (stuff->button > MAX_BUTTONS) {
        client->errorValue = stuff->button;
        return BadValue;
    }
#endif
    if (stuff->eventMask & ~POINTEREVENTS) {
        client->errorValue = stuff->eventMask;
        return BadValue;
    }
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;
    if (stuff->cursor == None) {
	cursor = NULLREF;
    } else {
	cursor = REFLookupIDByType(stuff->cursor, RT_CURSOR);
	if (is_ref_zero(cursor) || cursor.type != cursor_type) {
	    client->errorValue = stuff->cursor;
	    return BadCursor;
	}
    }
    if (!stuff->confineTo)
	confine = NULLREF;
    else {
	confine = LookupWindow(stuff->confineTo, client);
	if (is_ref_zero(confine))
	    return BadWindow;
    }
    grab = create_grab(client, window, PTR_ID, stuff->button, stuff->modifiers,
	stuff->ownerEvents, stuff->keyboardMode, stuff->pointerMode,
	(Mask)stuff->eventMask, confine, cursor);
    if (!grab)
	return BadAlloc;
    return AddPassiveGrabToList(grab);
}

int
ProcUngrabButton(client)
    ClientPtr client;
{
    REQUEST(xUngrabButtonReq);
    REF	window;
    GrabRec	  	grab;

    REQUEST_SIZE_MATCH(xUngrabKeyReq);
#ifdef this_is_non_protocol
    REMIND: check this
    if (stuff->button > MAX_BUTTONS)
        return BadValue;			/*  non-protocol  */
#endif
    if ((stuff->modifiers != AnyModifier) &&
        (stuff->modifiers & ~AllModifiersMask))
    {
        client->errorValue = stuff->modifiers;
        return BadValue;
    }
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;
    grab.client = client;
    grab.devid = PTR_ID;
    grab.window = window;
    grab.modifiersDetail.exact = stuff->modifiers;
    grab.modifiersDetail.pMask = NULL;
    grab.detail.exact = stuff->button;
    grab.detail.pMask = NULL;
    clear_object(&grab.grab_interest);
    clear_object(&grab.freeze_interest);

    if (!DeletePassiveGrabFromList(&grab))
        return(BadAlloc);
    return Success;
}

int
ProcGrabKeyboard(client)
    ClientPtr       client;
{
    REQUEST(xGrabKeyboardReq);
    xGrabKeyboardReply	rep;
    REF	window;
    register GrabPtr	grab;
    TimeStamp	time;

    REQUEST_SIZE_MATCH(xGrabKeyboardReq);
    if ((stuff->keyboardMode != GrabModeSync) &&
	(stuff->keyboardMode != GrabModeAsync)) {
	client->errorValue = stuff->keyboardMode;
	return BadValue;
    }
    if ((stuff->pointerMode != GrabModeSync) &&
	(stuff->pointerMode != GrabModeAsync)) {
	client->errorValue = stuff->pointerMode;
	return BadValue;
    }
    if ((stuff->ownerEvents != xFalse) && (stuff->ownerEvents != xTrue)) {   
        client->errorValue = stuff->ownerEvents;
        return BadValue;
    }
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;

    time = (stuff->time == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->time);

    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = 0;

    /*
     * REMINDJDN
     * Is the EARLIER test below correct in checking for
     * keyboard_grab.grabbed first? I think not. This is broken in MIT
     * code as well and has been acknowledged by rws to be wrong.
     */
    if (keyboard_grab.grabbed && keyboard_grab.grab->client != client)
	rep.status = AlreadyGrabbed;
    else if (!cs_viewable(window))
	rep.status = GrabNotViewable;
    else if (CompareTimeStamps(&time, &currentTime) == LATER
	     || (keyboard_grab.grabbed
		 && CompareTimeStamps(&time, &keyboard_grab.time) == EARLIER))
	rep.status = GrabInvalidTime;
    else if (pointer_grab.grabbed
	     && pointer_grab.kbd_frozen
	     && pointer_grab.grab->client != client)
	rep.status = GrabFrozen;
    else {
	grab = create_grab(client, window, KBD_ID, 0, 0, stuff->ownerEvents,
			stuff->keyboardMode, stuff->pointerMode, 0L,
			NULLREF, NULLREF);
	if (!grab)
	    return BadAlloc;
	activate_grab(KBD_ID, grab, time, FALSE, FALSE);
	rep.status = GrabSuccess;
    }
    WriteReplyToClientViaEvent(client, sizeof(xGrabKeyboardReply), 
          (unsigned char *) &rep);
    return Success;
}

int
ProcUngrabKeyboard(client)
    ClientPtr client;
{
    REQUEST(xResourceReq);
    TimeStamp	  time;

    REQUEST_SIZE_MATCH(xResourceReq);

    if (!keyboard_grab.grabbed
     || keyboard_grab.grab->client != client)
	return Success;

    time = (stuff->id == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->id);

    if (CompareTimeStamps(&time, &currentTime) == LATER
		|| CompareTimeStamps(&time, &keyboard_grab.time) == EARLIER)
	return Success;

    deactivate_grab(KBD_ID, lastEventTime);
    return Success;
}

int
ProcGrabPointer(client)
    ClientPtr         client;
{
    REQUEST(xGrabPointerReq);
    xGrabPointerReply rep;
    REF	window, confine;
    REF			cursor;
    register GrabPtr	grab;
    TimeStamp	time;

    REQUEST_SIZE_MATCH(xGrabPointerReq);
    if ((stuff->keyboardMode != GrabModeSync) &&
	(stuff->keyboardMode != GrabModeAsync)) {
	client->errorValue = stuff->keyboardMode;
	return BadValue;
    }
    if ((stuff->pointerMode != GrabModeSync) &&
	(stuff->pointerMode != GrabModeAsync)) {
	client->errorValue = stuff->pointerMode;
	return BadValue;
    }
    if ((stuff->ownerEvents != xFalse) && (stuff->ownerEvents != xTrue)) {   
        client->errorValue = stuff->ownerEvents;
        return BadValue;
    }
    if (stuff->eventMask & ~POINTEREVENTS) {
	client->errorValue = stuff->eventMask;
        return BadValue;
    }
    window = LookupWindow(stuff->grabWindow, client);
    if (is_ref_zero(window))
	return BadWindow;
    if (stuff->confineTo == None)
	confine = NULLREF;
    else {
	confine = LookupWindow(stuff->confineTo, client);
	if (is_ref_zero(confine))
	    return BadWindow;
    }
    if (stuff->cursor == None) {
	cursor = NULLREF;
    } else {
	cursor = REFLookupIDByType(stuff->cursor, RT_CURSOR);
	if (is_ref_zero(cursor) || cursor.type != cursor_type) {
	    client->errorValue = stuff->cursor;
	    return BadCursor;
	}
    }

    time = (stuff->time == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->time);

    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = 0;

    /*
     * REMINDJDN
     * Need to make sure ConfineTo window is not entirely off-screen.
     * Also, is the EARLIER test below correct in checking for
     * pointer_grab.grabbed first? I think not. This is broken in MIT
     * code as well and has been acknowledged by rws to be wrong.
     */
    if (pointer_grab.grabbed && pointer_grab.grab->client != client)
	rep.status = AlreadyGrabbed;
    else if (!cs_viewable(window) ||
      (!is_ref_zero(confine) && !cs_viewable(window)))
	rep.status = GrabNotViewable;
    else if (CompareTimeStamps(&time, &currentTime) == LATER
	     || (pointer_grab.grabbed
		 && CompareTimeStamps(&time, &pointer_grab.time) == EARLIER))
	rep.status = GrabInvalidTime;
    else if (keyboard_grab.grabbed
	     && keyboard_grab.ptr_frozen
	     && keyboard_grab.grab->client != client)
	rep.status = GrabFrozen;
    else {
	grab = create_grab(client, window, PTR_ID, 0, 0, stuff->ownerEvents,
			   stuff->keyboardMode, stuff->pointerMode,
			   (Mask)stuff->eventMask, confine, cursor);
	if (!grab)
	    return BadAlloc;
	activate_grab(PTR_ID, grab, time, FALSE, FALSE);
	rep.status = GrabSuccess;
    }
    WriteReplyToClientViaEvent(client, sizeof(xGrabPointerReply), 
        (unsigned char *) &rep);
    return Success;
}


int
ProcUngrabPointer(client)
    ClientPtr client;
{
    REQUEST(xResourceReq);
    TimeStamp	  time;

    REQUEST_SIZE_MATCH(xResourceReq);
    if (!pointer_grab.grabbed
     || pointer_grab.grab->client != client)
	return Success;

    time = (stuff->id == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->id);

    if (CompareTimeStamps(&time, &currentTime) == LATER
     || CompareTimeStamps(&time, &pointer_grab.time) == EARLIER)
	return Success;
    deactivate_grab(PTR_ID, lastEventTime);
    return Success;  
}


int
ProcChangeActivePointerGrab(client)
    ClientPtr client;
{
    REQUEST(xChangeActivePointerGrabReq);
    REF newCursor;
    TimeStamp time;

    REQUEST_SIZE_MATCH(xChangeActivePointerGrabReq);
    if (stuff->eventMask & ~POINTEREVENTS) {
	client->errorValue = stuff->eventMask;
        return BadValue;
    }
    if (stuff->cursor == None)
        newCursor = NULLREF;
    else
    {   
        newCursor = REFLookupIDByType(stuff->cursor, RT_CURSOR);
	if (is_ref_zero(newCursor) || newCursor.type != cursor_type) {
	    client->errorValue = stuff->cursor;
	    return BadCursor;
        }
    }
    if (!pointer_grab.grabbed)
        return Success;
    if (pointer_grab.grab->client != client)
        return BadAccess;

    time = (stuff->time == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->time);

    if ((CompareTimeStamps(&time, &currentTime) == LATER) ||
             (CompareTimeStamps(&time, &pointer_grab.time) == EARLIER))
        return Success;
    decref(pointer_grab.grab->cursor);
    pointer_grab.grab->cursor = newCursor;
    incref(pointer_grab.grab->cursor);

    cs_releasecursor();
    cs_grabcursor(newCursor, pointer_grab.grab->window);

    pointer_grab.grab->eventMask = stuff->eventMask;
    return Success;
}


int
ProcAllowEvents(client)
    register ClientPtr client;
{
    REQUEST(xAllowEventsReq);
    TimeStamp	time;
    int ptr_frozen, kbd_frozen;

    REQUEST_SIZE_MATCH(xAllowEventsReq);

    time = (stuff->time == CurrentTime) ?
		GetCurrentTime() : ClientTimeToServerTime(stuff->time);

    if (CompareTimeStamps(&time, &currentTime) == LATER
      || (keyboard_grab.grabbed && keyboard_grab.grab->client == client
	    && CompareTimeStamps(&time, &keyboard_grab.time) == EARLIER)
      || (pointer_grab.grabbed && pointer_grab.grab->client == client
	    && CompareTimeStamps(&time, &pointer_grab.time) == EARLIER))
	return Success;

    /*
     * this code assumes that a grab structure that is not active
     * has been zero'ed (ie, the frozen felds have been set to
     * FALSE, etc).
     */

    /*
     * Figure out if the keyboard or the pointer is frozen
     * by this client. This is info is used in several of the
     * AllowEvents modes below.
     */
    ptr_frozen = kbd_frozen = 0;
    if (keyboard_grab.grabbed && keyboard_grab.grab->client == client) {
        ptr_frozen |= keyboard_grab.ptr_frozen;
	kbd_frozen |= keyboard_grab.kbd_frozen;
    }
    if (pointer_grab.grabbed && pointer_grab.grab->client == client) {
	ptr_frozen |= pointer_grab.ptr_frozen;
	kbd_frozen |= pointer_grab.kbd_frozen;
    }

    switch (stuff->mode)
    {
        case AsyncPointer:
	    if (!ptr_frozen)
		break;
            if (pointer_grab.grabbed && pointer_grab.grab->client == client) {
                pointer_grab.grab->pointerMode = GrabModeAsync;
                pointer_grab.ptr_frozen = FALSE;
            }
            if (keyboard_grab.grabbed && keyboard_grab.grab->client == client) {
                if (!pointer_grab.grabbed && keyboard_grab.ptr_frozen)
                   remove_active_interest(&keyboard_grab.grab->freeze_interest);
                keyboard_grab.grab->pointerMode = GrabModeAsync;
                keyboard_grab.ptr_frozen = FALSE;
            }
            if (!pointer_grab.ptr_frozen && !keyboard_grab.ptr_frozen )
                completely_thaw(&pointer_grab);
            break;
	case ReplayPointer:
	    if (pointer_grab.grabbed
	      && pointer_grab.grab->client == client
	      && pointer_grab.replay_event.type != null_type) {
		REF replay_event;

		replay_event = pointer_grab.replay_event;
		zero_ref(pointer_grab.replay_event);
		deactivate_grab(PTR_ID, corpus_of(replay_event)->corpus.event.time);
		replay_freeze_event(replay_event);
#ifdef notdef
		decref(replay_event);
#endif
	    }
	    break;
	case SyncPointer:
	    if (pointer_grab.grabbed
	      && pointer_grab.ptr_frozen
	      && pointer_grab.grab->client == client) {
		pointer_grab.grab->pointerMode = FreezeNextEvent;
		pointer_grab.ptr_frozen = FALSE;
		pointer_grab.sync_client = client;
	        thaw_FreezeNextEvent(&pointer_grab, PTR_ID);
	    }
	    break;
        case AsyncKeyboard:
	    if (!kbd_frozen)
		break;
            if (keyboard_grab.grabbed && keyboard_grab.grab->client == client) {
                keyboard_grab.grab->keyboardMode = GrabModeAsync;
                keyboard_grab.kbd_frozen = FALSE;
            }
            if (pointer_grab.grabbed && pointer_grab.grab->client == client) {
                if (!keyboard_grab.grabbed && pointer_grab.kbd_frozen)
                    remove_active_interest(&pointer_grab.grab->freeze_interest);
                pointer_grab.grab->keyboardMode = GrabModeAsync;
                pointer_grab.kbd_frozen = FALSE;
            }
            if (!pointer_grab.kbd_frozen && !keyboard_grab.kbd_frozen)
                completely_thaw(&keyboard_grab);
            break;
	case ReplayKeyboard:
	    if (keyboard_grab.grabbed
	      && keyboard_grab.grab->client == client
	      && keyboard_grab.replay_event.type != null_type) {
		REF replay_event;

		replay_event = keyboard_grab.replay_event;
		zero_ref(keyboard_grab.replay_event);
		deactivate_grab(KBD_ID, corpus_of(replay_event)->corpus.event.time);
		replay_freeze_event(replay_event);
#ifdef notdef
		decref(replay_event);
#endif
	    }
	    break;
	case SyncKeyboard:
	    if (keyboard_grab.grabbed
	      && keyboard_grab.kbd_frozen
	      && keyboard_grab.grab->client == client) {
		keyboard_grab.grab->keyboardMode = FreezeNextEvent;
		keyboard_grab.kbd_frozen = FALSE;
		keyboard_grab.sync_client = client;
	        thaw_FreezeNextEvent(&keyboard_grab, KBD_ID);
	    }
	    break;
        case AsyncBoth:
            if (ptr_frozen && kbd_frozen) {
                if (keyboard_grab.grabbed
                  && keyboard_grab.grab->client == client) {
                    if (!pointer_grab.grabbed && keyboard_grab.ptr_frozen)
                        remove_active_interest(&keyboard_grab.grab->freeze_interest);
                    keyboard_grab.grab->keyboardMode = GrabModeAsync;
                    keyboard_grab.kbd_frozen = FALSE;
                    keyboard_grab.grab->pointerMode = GrabModeAsync;
                    keyboard_grab.ptr_frozen = FALSE;
                }
                if (pointer_grab.grabbed
                  && pointer_grab.grab->client == client) {
                    if (!keyboard_grab.grabbed && pointer_grab.kbd_frozen)
                        remove_active_interest(&pointer_grab.grab->freeze_interest);
                    pointer_grab.grab->keyboardMode = GrabModeAsync;
                    pointer_grab.kbd_frozen = FALSE;
                    pointer_grab.grab->pointerMode = GrabModeAsync;
                    pointer_grab.ptr_frozen = FALSE;
                }
                if (!pointer_grab.kbd_frozen && !keyboard_grab.kbd_frozen)
                    completely_thaw(&keyboard_grab);
                if (!pointer_grab.ptr_frozen && !keyboard_grab.ptr_frozen)
                    completely_thaw(&pointer_grab);
            }
            break;
	case SyncBoth:
            if (ptr_frozen && kbd_frozen) {
                if (keyboard_grab.grabbed
                  && keyboard_grab.grab->client == client) {
                    if (!pointer_grab.grabbed && keyboard_grab.ptr_frozen)
                        remove_active_interest(&keyboard_grab.grab->freeze_interest);
                    keyboard_grab.grab->keyboardMode = FreezeBothNextEvent;
                    keyboard_grab.kbd_frozen = FALSE;
                    keyboard_grab.grab->pointerMode = FreezeBothNextEvent;
                    keyboard_grab.ptr_frozen = FALSE;
                    keyboard_grab.sync_client = client;
		}
                if (pointer_grab.grabbed
                  && pointer_grab.grab->client == client) {
                    if (!keyboard_grab.grabbed && pointer_grab.kbd_frozen)
                        remove_active_interest(&pointer_grab.grab->freeze_interest);
                    pointer_grab.grab->pointerMode = FreezeBothNextEvent;
                    pointer_grab.ptr_frozen = FALSE;
                    pointer_grab.grab->keyboardMode = FreezeBothNextEvent;
                    pointer_grab.kbd_frozen = FALSE;
                    pointer_grab.sync_client = client;
		}
                thaw_FreezeBothNextEvent(client);
            }
            break;
        default:
            client->errorValue = stuff->mode;
            return BadValue;
    }
    return Success;
}

/* 
 * This routine will be called for every ButtonPress that is going to
 * be delivered to an X11 client (see button_fields() [Xinterp.c] for
 * more details on call).
 *
 * Note that writeXevent (Xinterp.c) knows about grabs, and will query
 * for the grab canvas if a grab is active.
 *
 * From the X11R2 spec:
 * "When a button is processed, with the pointer in some window W, and no
 * active pointer grab in progress, then the ancestors of W are searched
 * from the root down, looking for a passive grab to activate.  If no 
 * matching passive grab on the button exists, then an active grab is
 * started automatically for the client receiving the event, and the
 * last-pointer-grab time is set to the current server time.  [...]  The 
 * grab is terminated when the logical state of the pointer has all buttons
 * released."
 *
 * Passives will have activated before this routine is called.  So we
 * are guarenteed that all we need to look at is the activation of an
 * implicit grab.
 */
void
implicit_pointer_grab(ee, e)
    register struct execution_environment *ee;
    struct corpus *e;
{
    register GrabPtr grab;
    register ClientPtr client;
    register unsigned char ownerEvents = 0;
    register Mask eventMask = 0;
    REF canvas;

    if (pointer_grab.grabbed)	/* already grabbed? */
	return;

    /* the canvas that the evnet was going to be delivered to */
    canvas = getref(&e->corpus.event.canvas);

    /*
     * no implicit grabs on NeWS canvases!!!
     */
    if (!xcs_x(canvas))
	return;

    if ((client = clients[ee->xcid]) == NullClient)
	return;		/* error? */

    if ((eventMask = x_window_client_mask(canvas,client)) & OwnerGrabButtonMask)
	ownerEvents = TRUE;

    /*
     * Build a grab and activate it.
     */
    grab = create_grab(client, canvas, PTR_ID, 0,
		0, ownerEvents, GrabModeAsync, GrabModeAsync,
		(Mask)eventMask, NULLREF, NULLREF);
    if (!grab)
	return;
    activate_grab(PTR_ID, grab, e->corpus.event.time, TRUE, FALSE);
    pointer_grab.buttons_down |=
	1 << (get_physical_button_num(e->corpus.event.name) - 1);

    assert(refcount_of(grab->grab_interest) >= 2);

    return;
}


/*
 * return a boolean indicating whether or not the grab has been released
 */
int
implicit_pointer_release(e)
    register struct corpus *e;
{
    if (pointer_grab.grabbed && pointer_grab.is_implicit) {
	assert(e->type == event_type);
	pointer_grab.buttons_down &=
	    ~(1 << (get_physical_button_num(e->corpus.event.name) - 1));
	if (!pointer_grab.buttons_down) {
    	    deactivate_grab(PTR_ID, lastEventTime);
	    return 1;
	}
    }
    return 0;
}



/*
 * return TRUE/FALSE depending on whether device is grabbed.  It is important
 * that we have a "default" in this case, because we will be getting some
 * nonsense args that must default to "false"
 */
int
is_grabbed(dev_id)
    int dev_id;
{
    switch(dev_id) {
	case KBD_ID:
	    return(keyboard_grab.grabbed);
	case PTR_ID:
	    return(pointer_grab.grabbed);
	default:
	    return 0;
    }
}


/*
 * return the window that owns the grab - if any.
 */
REF
grab_window(dev_id)
    int dev_id;
{
    switch(dev_id) {
	case KBD_ID:
	    return(keyboard_grab.grabbed 
		? keyboard_grab.grab->window : NULLREF);
	case PTR_ID:
	    return(pointer_grab.grabbed 
		? pointer_grab.grab->window : NULLREF);
	default:
	    return NULLREF;
    }
}

/*
 * return the window that will get the event assuming that a grab is
 * on and ownerEvents is true.  This is used when reporting grabbed
 * events to a client who has set OwnerGrab or OwnerGrabMask.  Return
 * NULLREF if the event should not be delivered.
 */
REF
owner_event_grab_window(ee, event, dev_id)
    struct execution_environment *ee;
    struct corpus *event;
    register int dev_id;
{
    REF cv;
    register struct object *action = &event->corpus.event.action;
    register struct object *name = &event->corpus.event.name;
    Mask event_mask;

    assert(dev_id == PTR_ID || dev_id == KBD_ID);
    switch(dev_id) {
	case KBD_ID: {
	    if (keyboard_grab.grabbed) {
		/* build event mask describing event type */
		if (equal_object(action, &down_keyword))
		   event_mask = KeyPressMask;
		else {
		   event_mask = KeyReleaseMask;
		   assert(equal_object(action, &up_keyword));
		}
                cv = would_normally_receive(ee,event,dev_id,event_mask);
		if (keyboard_grab.grab->ownerEvents
                  && !is_ref_zero(cv))
		    return(cv);
		else
	            return(keyboard_grab.grab->window);
	    }
	    return NULLREF;
	}
	case PTR_ID: {
	    if (pointer_grab.grabbed) {
		/* build event mask describing event type */
		if (equal_object(action, &down_keyword))
		    event_mask = ButtonPressMask;
		else if (equal_object(action, &up_keyword))
		    event_mask = ButtonReleaseMask;
		else if (equal_object(name, &enter_keyword))
		    event_mask = EnterWindowMask;
		else if (equal_object(name, &exit_keyword))
		    event_mask = LeaveWindowMask;
		else if (equal_object(name, &keymapnotify_object))
		    event_mask = KeymapStateMask;
		else
		    event_mask = PointerMotionMask | PointerMotionHintMask
			| Button1MotionMask | Button2MotionMask
			| Button3MotionMask | Button4MotionMask
			| Button5MotionMask | ButtonMotionMask;

                cv = would_normally_receive(ee,event,dev_id,event_mask);

		if (pointer_grab.grab->ownerEvents && !is_ref_zero(cv)) {
		        return(cv);
		} else {
		    /*
		     * Only report enter/leave events during a pointer grab
		     * if the enter or leave event is for the grab window
		     * (unless, of course, ownerEvents was set and the client
		     * would have received the event normally).
		     */
		    if ((event_mask & (EnterWindowMask|LeaveWindowMask)) &&
			!equal_ref(pointer_grab.grab->window,
			    event->corpus.event.canvas))
			return NULLREF;
		     if (pointer_grab.grab->eventMask & event_mask)
	                return(pointer_grab.grab->window);
		}
	    }
	    return NULLREF;
	}
	default:
	    return NULLREF;
    }
}
 
 

 

/*
 * Return the appropriate index for a button depending on what its name is
 */
int
get_physical_button_num(obj)
    struct object obj;
{
    register int index = -1;

    if (equal_object(&obj, &but1_keyword))
        index = Button1; 
    else if (equal_object(&obj, &but2_keyword))
        index = Button2;
    else if (equal_object(&obj, &but3_keyword))
        index = Button3;
    else if (equal_object(&obj, &but4_keyword))
        index = Button4;
    else if (equal_object(&obj, &but5_keyword))
        index = Button5;

    return index;
}


/*
 * Return the appropriate translated button number
 */
int
get_logical_button_num(obj)
    struct object obj;
{
    register int index = 0;
    extern BYTE PointerMap[];

    index = get_physical_button_num(obj);
    return ((int)PointerMap[index]);
}


/*
 * Return the appropriate bit mask for the given name field from an event.
 * If the specific device that the event originated from is frozen, 
 * return 0;
 */
int
get_keybut_bit(obj, ptr_freeze, kbd_freeze)
    struct object *obj;
    int ptr_freeze, kbd_freeze;
{
    int index = 0;
    extern unsigned short keyModifiersList[];
    extern int ButtonMask[];
 
    if (obj->type == integer_type && !kbd_freeze) {
        index = obj->value.integer;
        if (index > DEVIDKBD && index < DEVIDKBD + 256) {
            index = index - DEVIDKBD + 7;
        }
        return((int)keyModifiersList[index]);
    } else if (obj->type == name_type && !ptr_freeze) {
	index = get_logical_button_num(*obj);
	if (index > 0)
	    return((int)ButtonMask[index]);
    }
    return 0;
}

/*
 * Build a Modifier AND Button mask out of the current_keystate respecting
 * grabs.  If you give an event as an arg, use its keystate rather than
 * the global one.
 */
int
get_mod_mask(event)
    struct corpus *event;
{
    int mask = 0, ptr_freeze = 0, kbd_freeze = 0;
    struct object *objects, *limit;
    register REF *keystate;

    if (pointer_grab.ptr_frozen || keyboard_grab.ptr_frozen) {
	assert(pointer_grab.grabbed || keyboard_grab.grabbed);
	mask |= pointer_grab.modstate;
	ptr_freeze = TRUE;
    }
    if (pointer_grab.kbd_frozen || keyboard_grab.kbd_frozen) {
	assert(pointer_grab.grabbed || keyboard_grab.grabbed);
	mask |= keyboard_grab.modstate;
	kbd_freeze = TRUE;
    }

    if (event == (struct corpus *) 0)
	keystate = &current_keystate;
    else
	keystate = &event->corpus.event.kstate;

    if (raw_keyboard) {         /* if keyboard is translated, X is hosed */
        /*
         * go find the current keystate (see determine_keystate in input.c)
         * REMIND - should we be looking at the refcnt here?
         */
        if (refcount_of(*keystate) > 0) {
            objects = corpus_of(*keystate)->corpus.array.objects;
            limit = objects + corpus_of(*keystate)->corpus.array.size;
            while (objects < limit) {
                mask |= get_keybut_bit(objects++, ptr_freeze, kbd_freeze);
            }
        }
    }    
    if (event && equal_object(&event->corpus.event.action, &up_keyword)) {
        mask |= get_keybut_bit(&event->corpus.event.name,ptr_freeze,kbd_freeze);
    } else if (!event && last_action == down) {
	mask |= get_keybut_bit(&last_name, ptr_freeze, kbd_freeze);
    }
    return mask;
}


/***************************************************************************/
/*     PostScript interface plus some miscelaneous                         */
/***************************************************************************/


/*
 *  Following routines either get invoked from an interest when an active grab
 *  starts or there is passive grab activation
 */


static int
grabkbddown_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;

    /* event => - */

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
	declare_error(typecheck);
    }

    event = corpus_of(*evt);

    assert(event->corpus.event.name.type == integer_type);
    assert(((keyboard_grab.grabbed || pointer_grab.kbd_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, KBD_ID, &keyboard_grab, &pointer_grab, TRUE)) {
	grabkbddown_dist(ee, event);
    }
    object_decref(evt);
    adj_ostack(-1);
    unblockinputqueue();

    JUMP_OLD;
}


static int
grabkbdup_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;

    /* event => - */

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
	declare_error(typecheck);
    }

    event = corpus_of(*evt);

    assert(event->corpus.event.name.type == integer_type);
    assert(((keyboard_grab.grabbed || pointer_grab.kbd_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, KBD_ID, &keyboard_grab, &pointer_grab, TRUE)) {
	grabkbdup_dist(ee, event);
    }
    object_decref(evt);
    adj_ostack(-1);
    unblockinputqueue();

    JUMP_OLD;
}


static void
grabptrdown(ee, evt, event)
    register struct execution_environment *ee;
    register struct object *evt;
    register struct corpus *event;
{
    assert(((pointer_grab.grabbed || keyboard_grab.ptr_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, PTR_ID, &pointer_grab, &keyboard_grab, TRUE)) {
	grabptrdown_dist(ee, event);
    } else {
	unblockinputqueue();
    }
    object_decref(evt);
    adj_ostack(-1);

}


static void
grabptrup(ee, evt, event)
    register struct execution_environment *ee;
    register struct object *evt;
    register struct corpus *event;
{
    assert(((pointer_grab.grabbed || keyboard_grab.ptr_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, PTR_ID, &pointer_grab, &keyboard_grab, TRUE)) {
	/*
	 * Write event out to client, then check to see if we should
	 * release an implicit grab.
	 */
	grabptrup_dist(ee, event);
	if (pointer_grab.grabbed && pointer_grab.is_implicit)
	    implicit_pointer_release(event);
    } else {
	unblockinputqueue();
    }
    object_decref(evt);
    adj_ostack(-1);
}


static int
grabptrupdown_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;

    /* event => - */

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
	declare_error(typecheck);
    }

    event = corpus_of(*evt);

    if (equal_object(&event->corpus.event.action, &up_keyword)) {
	grabptrup(ee, evt, event);
    } else {
	assert(equal_object(&event->corpus.event.action, &down_keyword));
	grabptrdown(ee, evt, event);
    }

    JUMP_OLD;
}


static int
grabptrmouse_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;

    /* event => - */

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
	declare_error(typecheck);
    }

    event = corpus_of(*evt);

    assert(((pointer_grab.grabbed || keyboard_grab.ptr_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, PTR_ID, &pointer_grab, &keyboard_grab, FALSE)){
	grabptrmouse_dist(ee, event);
    }
    object_decref(evt);
    adj_ostack(-1);
    unblockinputqueue();

    JUMP_OLD;
}


static int
grabptrmisc_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *evt;
    register struct corpus *event;

    /* event => - */

    check_ostackunderflow(1);

    evt = &ee->ostack_ptr[-1];

    if (evt->type != event_type) {
	declare_error(typecheck);
    }

    event = corpus_of(*evt);

    assert(((pointer_grab.grabbed || keyboard_grab.ptr_frozen)
	    && refcount_of(event->corpus.event.inter) >= 2)
      || (refcount_of(event->corpus.event.inter) >= 1));

    if (routegrabbedevent(event, PTR_ID, &pointer_grab, &keyboard_grab, FALSE)){
	grabptrmisc_dist(ee, event);
    }
    object_decref(evt);
    adj_ostack(-1);
    unblockinputqueue();

    JUMP_OLD;
}


/***************************************/
/*         Passive grab handlers       */
/***************************************/


int
possible_key_grab(ev, cv)
    struct corpus *ev;
    XNCANVAS cv;
{
    int key;
    int res;

    assert(ev->corpus.event.keyboard_event);

    if (keyboard_grab.grabbed)
	return 0;

    if (ev->corpus.event.name.type != integer_type)
	return 0;

    if (!equal_object(&ev->corpus.event.action, &down_keyword))
	return 0;

    key = ev->corpus.event.name.value.integer - DEVIDKBD + 7;

    if (key > 255 || key < 1)
	return 0;

    blockinputqueue(time_10secs);
    res = activate_passive_grab(cv, ev, key, KBD_ID);
    unblockinputqueue();
    return res;
}

int
possible_button_grab(ev, cv)
    struct corpus *ev;
    XNCANVAS cv;
{
    int button;
    int res;
    extern BYTE PointerMap[];

    assert(ev->corpus.event.mouse_event);

    if (pointer_grab.grabbed)
	return 0;

    if (!equal_object(&ev->corpus.event.action, &down_keyword))
	return 0;

    if (equal_object(&ev->corpus.event.name, &but1_keyword))
	button = Button1;
    else if (equal_object(&ev->corpus.event.name, &but2_keyword))
	button = Button2;
    else if (equal_object(&ev->corpus.event.name, &but3_keyword))
	button = Button3;
    else if (equal_object(&ev->corpus.event.name, &but4_keyword))
	button = Button4;
    else if (equal_object(&ev->corpus.event.name, &but5_keyword))
	button = Button5;
    else
	return 0;

    button = PointerMap[button];

    res = activate_passive_grab(cv, ev, button, PTR_ID);
    return res;
}

/********************************/
/*       Clean-up code          */
/********************************/

/*
 * XFlushGrabs_prim() gets called when the Xinterp dies or when a canvas dies.
 * We want to release any grabs that this client or window may have associated
 * with it.
 */
static int
XFlushGrabs_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    ClientPtr client;
    GrabPtr grab, next_grab;
    REF window;

    /* canvas => - */
    /* null => - */

    assert(ee->error_code == no_error_code);

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];

    if (canvas->type == null_type) {
        /*
         * Delete all active grabs owned by this client
         */
        if ((client = clients[ee->xcid]) == NullClient) {
	    declare_error(rangecheck);
        }

        if (keyboard_grab.grabbed && keyboard_grab.grab->client == client)
	    deactivate_grab(KBD_ID, lastEventTime);
        if (pointer_grab.grabbed && pointer_grab.grab->client == client)
	    deactivate_grab(PTR_ID, lastEventTime);

        /*
         * Delete all passive grabs owned by this client
         */
        grab = passive_grab_chain;
        while (grab != (GrabPtr) 0) {
	    next_grab = grab->all_next;
	    if (grab->client == client) {
	        remove_grab(grab);
	    }
	    grab = next_grab;
        }
    } else if (canvas->type == xn_canvas_type) {
	/*
	 * delete all grabs on this window
	 */
	window = getref(canvas);
	object_decref(canvas);

        if (keyboard_grab.grabbed &&
	  equal_ref(keyboard_grab.grab->window, window))
	    deactivate_grab(KBD_ID, lastEventTime);
        if (pointer_grab.grabbed &&
	  equal_ref(pointer_grab.grab->window, window))
	    deactivate_grab(PTR_ID, lastEventTime);

        /*
         * Delete all passive grabs on this window
         */
        grab = passive_grab_chain;
        while (grab != (GrabPtr) 0) {
	    next_grab = grab->all_next;
	    if (equal_ref(grab->window, window)) {
	        remove_grab(grab);
	    }
	    grab = next_grab;
        }
    } else {
	declare_error(typecheck);
    }

    assert(ee->error_code == no_error_code);

    adj_ostack(-1);
    JUMP_OLD;
}


/*******************************************/
/*          grabs initialization           */
/*******************************************/

void
init_grabint()
{
    /*
     * Active grab handlers
     */
    define_X_operator("grabkbddown",   grabkbddown_prim);   /* done */
    define_X_operator("grabkbdup",     grabkbdup_prim);     /* done */
    define_X_operator("grabptrmouse",  grabptrmouse_prim);  /* done */
    define_X_operator("grabptrupdown", grabptrupdown_prim); /* done */
    define_X_operator("grabptrmisc",   grabptrmisc_prim);   /* done */

    /*
     * Cleanup routines
     */

    define_X_operator("XFlushGrabs",   XFlushGrabs_prim);   /* done */
}

