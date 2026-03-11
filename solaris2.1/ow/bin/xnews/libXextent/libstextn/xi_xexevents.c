#ident "@(#)xi_xexevents.c	24.12 92/01/27 LIBXEXTENT HP/MIT"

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

#ifdef XINPUT
/* $XConsortium: xexevents.c,v 1.1 89/10/13 17:08:28 jim Exp $ */
/************************************************************
Copyright (c) 1989 by Hewlett-Packard Company, Palo Alto, California, and the
Massachusetts Institute of Technology, Cambridge, Massachusetts.

			All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Hewlett-Packard or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

HEWLETT-PACKARD DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
HEWLETT-PACKARD BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

********************************************************/

/********************************************************************
 *
 *  Routines to register and initialize extension input devices.
 *  This also contains ProcessOtherEvent, the routine called from DDX
 *  to route extension events.
 *
 */

#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/XI.h>
#include <Xinput/Xr4.h>
#include <Xinput/XIproto.h>
#include <X11server/inputstr.h>
#include <X11server/windowstr.h>
#include <X11server/miscstruct.h>
#include <X11server/region.h>

#define AllModifiersMask ( \
	ShiftMask | LockMask | ControlMask | Mod1Mask | Mod2Mask | \
	Mod3Mask | Mod4Mask | Mod5Mask )
#define AllButtonsMask ( \
	Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask )

void        ActivateDialGrab();
void        DeactivateDialGrab();
void        ProcessOtherEvent();
void        RecalculateDeviceDeliverableEvents();
extern int  DeviceKeyPress;
extern int  DeviceButtonPress;
extern int  DevicePointerMotionMask;

/* extern WindowPtr 	GetSpriteWindow(); */
extern REF  GetSpriteWindow();
extern InputInfo inputInfo;
extern struct object redistribute_keyword;
extern REF  CanvasUnderMouse;

typedef struct dialsPrivate {	/* Data private to the Dials */
    Bool        have_dials;	/* True if we actually have dials */
    Bool        have_buttons;	/* True if we have buttons */
    int         mode;		/* Relative | Absolute */
    int         fd;		/* We keep fd here */
    DeviceIntPtr dev;		/* Keep a pointer here */
}           DialsPrivRec, *DialsPrivPtr;

extern DialsPrivRec sysDialsPriv;
extern int  device_revert,
            device_grab;

#define DMotion_Filter(state,id) (DevicePointerMotionMask)

/**************************************************************************
 *
 * Procedures for extension device event routing.
 *
 */
extern int BadDevice;

void
RegisterOtherDevice(device)
    DevicePtr   device;
{
    /* device->processInputProc = ProcessOtherEvent; */
    /*
     * field does not exist in xnews server struct device->realInputProc =
     * ProcessOtherEvent;
     */
    ((DeviceIntPtr) device)->ActivateGrab = ActivateDialGrab;
    ((DeviceIntPtr) device)->DeactivateGrab = DeactivateDialGrab;
}


InitValuatorAxisStruct(dev, axnum, minval, maxval, resolution)
    DeviceIntPtr dev;
    int         axnum;
    int         minval;
    int         maxval;
    int         resolution;
{
    XAxisInfoPtr ax = dev->valuator->axes + axnum;

    ax->min_value = minval;
    ax->max_value = maxval;
    ax->resolution = resolution;
}

DeviceFocusEvent(dev, type, mode, detail, ref_pWin)
    DeviceIntPtr dev;
    int         type,
                mode,
                detail;

 /* WindowPtr pWin; */
    REF         ref_pWin;
{
    extern int  DeviceFocusIn;
    extern int  DeviceFocusOut;
    extern int  DeviceValuator;
    extern int  DeviceStateNotify;
    extern int  DeviceKeyStateNotify;
    extern int  DeviceButtonStateNotify;
    extern int  DeviceValuatorStateNotify;
    extern Mask DeviceStateNotifyMask;
    extern Mask DeviceFocusChangeMask;
    struct xn_canvas *pWin;
    deviceFocus event;

    if (ref_pWin.type != xn_canvas_type)
	return;
    if (xncv_ref(ref_pWin) == xncv_ref(GlobalRoot->topchild))
	return;
    pWin = xncv_ref(ref_pWin);
    if (!cv_xstuff(pWin))
	return;
    if (type == FocusIn)
	type = DeviceFocusIn;
    else
	type = DeviceFocusOut;

    event.deviceid = dev->id;
    event.mode     = mode;
    event.type     = type;
    event.detail   = detail;
    /*
     * event.window = ((drawable *)(ADDR_MASK && pWin))->drawable.id;
     */
    event.window   = pWin->wid;
    /* client may be already gone by the time we do this... */
    if (xcs_client(ref_pWin))
	event.sequenceNumber = (xcs_client(ref_pWin))->sequence;
    event.time     = TSTOMILLI(currentTime);

    (void)
	DeviceDeliverEventsToWindow(pWin, &event, 1, DeviceFocusChangeMask, NullGrab,
				    dev->id);
    /*
     * until we are ready to deal with all these key mapping resets and all
     * just return for now...
     */
    return;

#if 0
    if ((type == DeviceFocusIn) &&
	    (wOtherInputMasks(pWin)) &&
    (wOtherInputMasks(pWin)->inputEvents[dev->id] & DeviceStateNotifyMask)) {
	int         i,
	            j;
	int         evcount = 1;
	Mask        classmask = 0;
	deviceStateNotify *ev,
	           *sev;
	deviceKeyStateNotify *kev;
	deviceButtonStateNotify *bev;
	deviceValuator *vev;

	KeyClassPtr k;
	ButtonClassPtr b;
	ValuatorClassPtr v;

	if ((k = dev->key) != NULL) {
	    classmask |= (1 << KeyClass);
	    if (k->curKeySyms.maxKeyCode > 32)
		evcount++;
	}
	if ((b = dev->button) != NULL) {
	    classmask |= (1 << ButtonClass);
	    if (b->numButtons > 32)
		evcount++;
	}
	if ((v = dev->valuator) != NULL) {
	    classmask |= (1 << ValuatorClass);
	    if (v->numAxes > 4)
		evcount += (v->numAxes - 4) / 7;
	}
	ev = (deviceStateNotify *) xalloc(evcount * sizeof(xEvent));

	ev->type = DeviceStateNotify;
	ev->deviceid = dev->id;
	ev->time = TSTOMILLI(currentTime);
	ev->classes_reported = classmask;
	sev = ev;

	if (k != NULL) {
	    xnewscopy((char *) &sev->keys[0], (char *) k->down, 4);
	    if (k->curKeySyms.maxKeyCode > 32) {
		ev->deviceid |= MORE_EVENTS;
		kev = (deviceKeyStateNotify *)++ ev;
		kev->type = DeviceKeyStateNotify;
		kev->deviceid = dev->id;
		xnewscopy((char *) &kev->keys[0], (char *) &k->down[4], 28);
	    }
	}
	if (b != NULL) {
	    xnewscopy((char *) &sev->buttons[0], (char *) b->down, 4);
	    if (b->numButtons > 32) {
		ev->deviceid |= MORE_EVENTS;
		bev = (deviceButtonStateNotify *)++ ev;
		bev->type = DeviceButtonStateNotify;
		bev->deviceid = dev->id;
		xnewscopy((char *) &bev->buttons[0], (char *) &b->down[4], 28);
	    }
	}
	if (v != NULL) {
	    for (i = 0; i < 3 && i < v->numAxes; i++)
		sev->valuators[i] = v->axisVal[i];
	    if (v->numAxes > 3) {
		for (i = 4; i <= v->numAxes; i += 7) {
		    ev->deviceid |= MORE_EVENTS;
		    vev = (deviceValuator *)++ ev;
		    vev->type = DeviceValuator;
		    vev->deviceid = dev->id;
		    vev->num_valuators = v->numAxes;
		    vev->first_valuator = v->numAxes;
		    for (j = 0; j < 7; j++)
			vev->valuators[j] = v->axisVal[i * 7 + j + 3];
		}
	    }
	}
	(void) DeviceDeliverEventsToWindow(pWin, sev, evcount, DeviceStateNotifyMask,
					   NullGrab, dev->id);
    }
#endif	/* Not done yet */
}


int
SelectForWindow(dev, ref_pWin, client, mask, exclusivemasks, validmasks)
    DeviceIntPtr dev;

 /* WindowPtr pWin; */
    REF         ref_pWin;
    ClientPtr   client;
    Mask        mask;
    Mask        exclusivemasks;
    Mask        validmasks;
{
    XNCANVAS    pWin = xncv_ref(ref_pWin);
    int         mskidx = dev->id;
    int         i;
    Mask        check;
    InputClientsPtr others;
    extern Mask DevicePointerMotionHintMask;
    extern int  RT_INPUTCLIENT;
    Mask        oldmask;
    int         InputClientGone();

    oldmask = 0;

    if (mask & ~validmasks) {
	client->errorValue = mask;
	return BadValue;
    }
    check = (mask & exclusivemasks);
    if (wOtherInputMasks(pWin)) {
	if (check & xcs_inputmasks(ref_pWin)->inputEvents[mskidx]) {
			/* It is illegal for two different clients to
			** select on any of the events for maskcheck.
			** However, it is OK, for some client to
			** continue selecting on one of those events.
			*/
	    for (others = wOtherInputMasks(pWin)->inputClients; others;
		    others = others->next) {
		if (!SameClient(others, client) && (check &
						    others->mask[mskidx]))
		    return BadAccess;
	    }
	}
	for (others = wOtherInputMasks(pWin)->inputClients; others;
		others = others->next) {
	    if (SameClient(others, client)) {
		check = others->mask[mskidx];
		oldmask = check;
		if (mask == 0) {
		    for (i = 0; i < EMASKSIZE; i++)
			if (i != mskidx && others->mask[i] != 0)
			    break;
		    if (i == EMASKSIZE) {
			/*
			 * REMIND Check for the correct number that is RT_NONE
			 * syntax changed from X11 to xnews
			 * 
			 * FreeResource(others->resource, RT_NONE);
			 */
			return Success;
		    }
		} else
		    others->mask[mskidx] = mask;
		goto maskSet;
	    }
	}
    }
    check = 0;
    if (!cv_optional(pWin) && !MakeWindowOptional(ref_pWin))
	return BadAlloc;
    others = (InputClients *) xalloc(sizeof(InputClients));
    if (!others)
	return BadAlloc;
    if (!xcs_inputmasks(pWin) && !MakeInputMasks(pWin))
	return BadAlloc;
    memset((char *) &others->mask[0], 0, sizeof(Mask) * EMASKSIZE);
    others->mask[mskidx] = mask;
    others->resource = FakeClientID(client->index);
    others->next = xcs_inputmasks(pWin)->inputClients;
    memset((char *) &others->interest[0], 0, sizeof(InterestPtr) * EMASKSIZE);
    xcs_inputmasks(pWin)->inputClients = others;
    if (!AddREFResource(others->resource, RT_INPUTCLIENT, ref_pWin))
	return BadAlloc;
    incref(ref_pWin);
maskSet:
    if (dev->valuator &&
        ((xncv_ref(dev->valuator->motionHintWindow)) == pWin) &&
	(mask & DevicePointerMotionHintMask) &&
	!(check & DevicePointerMotionHintMask) &&
	!dev->grab) {
		dev->valuator->motionHintWindow = NullWindow;
    }
    RecalculateDeviceDeliverableEvents(pWin);
    AddExtInterestList(dev, ref_pWin, client, others, oldmask);
    return Success;
}

Bool
MakeInputMasks(pWin)
 /* WindowPtr	pWin; */
    XNCANVAS    pWin;
{
    struct _OtherInputMasks *imasks;

    if (xcs_inputmasks(pWin))
	return TRUE;
    imasks = (struct _OtherInputMasks *)
	xalloc(sizeof(struct _OtherInputMasks));
    if (!imasks)
	return FALSE;
    memset((char *) imasks, 0, sizeof(struct _OtherInputMasks));
    xcs_inputmasks(pWin) = imasks;
    return TRUE;
}

void
RecalculateDeviceDeliverableEvents(pWin)
 /* WindowPtr pWin; */
    XNCANVAS    pWin;
{
    InputClientsPtr others;

    /* WindowPtr pChild; */
    XNCANVAS pChild;
    int         i;
    extern Mask PropagateMask[];

    pChild = pWin;
    while (1) {
	if (wOtherInputMasks(pChild)) {
	    for (others = wOtherInputMasks(pChild)->inputClients; others;
		    others = others->next) {
		for (i = 0; i < EMASKSIZE; i++)
		    if (others->mask[i])
			wOtherInputMasks(pChild)->inputEvents[i] |=
			    others->mask[i];
	    }
	    for (i = 0; i < EMASKSIZE; i++)
		wOtherInputMasks(pChild)->deliverableEvents[i] =
		    wOtherInputMasks(pChild)->inputEvents[i];
	    if (xncv_ref(pChild->parent))
		for (i = 0; i < EMASKSIZE; i++)
		    if (cv_xstuff(xncv_ref(pChild->parent)))
			if (wOtherInputMasks(xncv_ref(pChild->parent)))
			    wOtherInputMasks(pChild)->deliverableEvents[i] |=
				(wOtherInputMasks(xncv_ref(pChild->parent))->deliverableEvents[i] &
			    ~wOtherInputMasks(pChild)->dontPropagateMask[i] &
				 PropagateMask[i]);
	}
	/* REMIND does this need to stop at bottomchild? */
	if (xncv_ref(pChild->topchild)) {
	    pChild = xncv_ref(pChild->topchild);
	    continue;
	}
	while (!(xncv_ref(pChild->next)) && (pChild != pWin))
	    pChild = xncv_ref(pChild->parent);
	if (pChild == pWin)
	    break;
	pChild = xncv_ref(pChild->next);
    }
}

int
InputClientGone(ref_pWin, id)
    REF         ref_pWin;
    XID         id;
{
    XNCANVAS pWin;
    InputClientsPtr other,
                prev;

    pWin = xncv_ref(ref_pWin);

    if (!wOtherInputMasks(pWin))
	return (Success);
    prev = 0;
    for (other = wOtherInputMasks(pWin)->inputClients; other;
	    other = other->next) {
	if (other->resource == id) {
	    if (prev)
		prev->next = other->next;
	    else {
		if (!(wOtherInputMasks(pWin)->inputClients = other->next)) {
		    xfree(wOtherInputMasks(pWin));
		    xcs_inputmasks(ref_pWin) = (OtherInputMasks *) NULL;
		    CheckWindowOptionalNeed(ref_pWin);
		}
	    }
	    xfree(other);
	    RecalculateDeviceDeliverableEvents(pWin);
	    return (Success);
	}
	prev = other;
    }
    osi_server_shutdown(SHUTDOWN_ABORT,"client not on device event list",
					"xi_xexevents.c:InputClientGone()");
    /* NOTREACHED */
}


void
ActivateDialGrab(keybd, grab, time, passive)
    GrabPtr     grab;
    DeviceIntPtr keybd;
    TimeStamp   time;
    Bool        passive;
{
    GrabPtr     temp,
                chain;

    /* huh? */
    device_grab++;
    if (grab == &keybd->activeGrab)
	return;
    keybd->fromPassiveGrab = passive;
    if (!passive) {
	keybd->activeGrab = *grab;
	temp = &keybd->activeGrab;
    } else {
	temp = (GrabPtr) Xalloc(sizeof(GrabRec));
	*temp = *grab;
    }
    if (keybd->grab) {
	for (chain = keybd->grab;
		chain->all_next != NULL;
		chain = chain->all_next);
	chain->all_next = temp;
    } else
	keybd->grab = temp;
    if (!passive) {
	REF         from,
	            to;
	int         out,
	            in;

	if (keybd->grab ? keybd->grab->window.type == xn_canvas_type : 0) {
	    to = keybd->grab->window;
	    in = FocusIn;
	} else {
	    to = NULLREF;
	    in = 0;
	}
	if (keybd->focus->win.type != xn_canvas_type) {
	    from = NULLREF;
	    out = 0;
	} else {
	    from = keybd->focus->win;
	    out = FocusOut;
	}

	device_post_crossings(keybd, from, to, out, in, 1);
    }
}
void
DeactivateDialGrab(keybd)
    DeviceIntPtr keybd;
{
    GrabPtr chain;
    DeviceIntPtr dev;
    int         destroy = TRUE;

    if (keybd->grab) {
	chain = keybd->grab;
	do {
	    if (!(chain->passive))
		decref(chain->window);
	    else
		destroy = FALSE;
	    chain = chain->all_next;
	} while (chain != NULL);
	if (destroy) {
	    keybd->grab = NullGrab;
	    keybd->sync.state = NOT_GRABBED;
	    keybd->fromPassiveGrab = FALSE;
	}
    } {
	REF         from,
	            to;
	int         out,
	            in;

	if (keybd->grab ? keybd->grab->window.type == xn_canvas_type : 0) {
	    from = keybd->grab->window;
	    out = FocusOut;
	} else {
	    from = NULLREF;
	    out = 0;
	}
	if (keybd->focus->win.type != xn_canvas_type) {
	    to = NULLREF;
	    in = 0;
	} else {
	    to = keybd->focus->win;
	    in = FocusOut;
	}

	device_post_crossings(keybd, from, to, out, in, 1);
    }
/*  for (dev = inputInfo.devices; dev; dev = dev->next)
    {
	if (dev->sync.other == grab)
	    dev->sync.other = NullGrab;
    }
    ComputeFreezes();
*/
}

/*-
 *-----------------------------------------------------------------------
 * AddExtInterestList  -- Adds the NeWS interests to the canvas.
 *		    It also revokes those interests that aren't used right now.
 *	 Date:	Jan 23 1990
 *
 *-----------------------------------------------------------------------
 */
static int
AddExtInterestList(dev, cv, client, others, oldmask)
    DeviceIntPtr dev;
    REF         cv;
    ClientPtr   client;
    InputClientsPtr others;
    Mask        oldmask;
{
    int         i,
                id;
    InterestPtr interest,
                prev;
    Mask        mask;
    struct execution_environment *ia;
    extern int  ExtEventIndex;
    extern XExtEventInfo EventInfo[];
    extern struct object EventKeyNames[];

    id = dev->id;
    mask = others->mask[id];
    ia = (struct execution_environment *) entity_addr(client->input_agent);
    /* Find  whether we have an interest for this client already */
    for (i = 0; i < ExtEventIndex; i++) {
	if (EventInfo[i].mask & mask) {
	    if (!(EventInfo[i].mask & oldmask)) {
		/* We want it and it hasn't been expressed yet */
		interest = xalloc(sizeof(InterestRec));
		if (!interest)
		    return BadAlloc;
		AddExtInterest(ia, cv, &EventKeyNames[EventInfo[i].type],
			       id, interest);
		interest->next = others->interest[id];
		others->interest[id] = interest;
	    }
	} else if (EventInfo[i].mask & oldmask) {
	    /*
	     * We don't want it but it has been expressed as an interest
	     * Revoke it.
	     */
	    for (prev = NULL, interest = others->interest[id]; interest != NULL;
		    prev = interest, interest = interest->next) {
		if (interest->mask & EventInfo[i].mask)
		    untangle_event(corpus_of(interest->event));
		if (prev != NULL)
		    prev->next = interest->next;
		xfree(interest);
	    }
	}
    }
    return Success;
}

static
AddExtInterest(ee, pWin, event_name, devid, interest)
    struct execution_environment *ee;
    REF         pWin;
    struct object *event_name;
    int         devid;
    InterestPtr interest;
{
    REF         event_ref;
    struct corpus *event;

    event_ref = pnew(NO_POOL, event_type, 0);
    event = corpus_of(event_ref);
    event->corpus.event.name = *event_name;
    event->corpus.event.is_interest = 0;
    event->corpus.event.is_queued = 0;
    /*
     * REMIND !!! event->corpus.event.action.integer = devid;
     */
    set_object_from_ref(&event->corpus.event.canvas, pWin);
    object_incref(&event->corpus.event.canvas);
    tangle_event(ee, event);
    interest->event = event_ref;
}

void
RemoveExtInterestList(pWin_ref)
    REF         pWin_ref;
{
    /* Removes ALL interests expressed by this window. */

    int         i;
    InterestPtr interest,
                newinterest;
    XNCANVAS    pWin = xncv_ref(pWin_ref);
    InputClientsPtr others;
    OtherInputMasks *inputMasks = wOtherInputMasks(pWin);

    if (inputMasks) {
	others = inputMasks->inputClients;

	if (others != NULL) {
	    for (i = 0; i < EMASKSIZE; i++) {
		for (interest = others->interest[i]; interest != NULL;) {
		    untangle_event(corpus_of(interest->event));
		    newinterest = interest->next;
		    decref(interest->event);
		    xfree(interest);
		    interest = newinterest;
		}
		others->interest[i] = NULL;
	    }
	    xfree(others);
	}
	xfree(inputMasks);
	xcs_inputmasks(pWin) = (OtherInputMasks *) NULL;
	DeviceRevertFocus(pWin_ref, 1);
    }
}

/*
	Use the input focus according to this code:
		None 	 	 window ref is integer type
		FollowKeyboard	 window ref is null
		PointerRoot 	 window is root window
		WID		 window is clients actual window

	The other places that use this encoding are DeviceSetInputFocus
	(where it is set) and device_set_focus_window passing it to
	dials.ps
*/
DeviceRevertFocus(pWin, core_focus_invalid)
    REF         pWin;
    int         core_focus_invalid;
{
    DeviceIntPtr dev;

#define LISTSIZE	256
    struct object ancestry[LISTSIZE],
               *ancestry_ptr;
    static REF  focusWin;
    REF         oldWin;
    extern REF  get_currentinputfocus();
    struct object *compute_ancestry();

    oldWin = NULLREF;
    /* don't revert on not set or None or PointerRoot */
    if (!device_revert)
	return;
    for (dev = inputInfo.devices; dev; dev = dev->next) {
	if (dev == inputInfo.pointer ||
		dev == inputInfo.keyboard ||
		!dev->focus )
	    continue;
	/*
	 * don't revert if followkeyboard and not an invalid keyboard focus
	 * (as determined by either unmap window or else as the focused window
	 * is being destroyed)
	 */
	if ((xncv_ref(dev->focus->win) == xncv_ref(NULLREF)) &&
		!core_focus_invalid)
	    continue;
	/* don't revert unless its our window being unmapped */
	if (dev->focus->win.type != xn_canvas_type)
	    continue;
	else if (xncv_ref(pWin) != xncv_ref(dev->focus->win))
	    continue;
	if (xncv_ref(dev->focus->win) == xncv_ref(GlobalRoot->topchild))
	    continue;
	if (xncv_ref(dev->focus->win)) {
	    oldWin = dev->focus->win;
	}
	device_revert--;
	focusWin = NULLREF;
	switch (dev->focus->revert) {
	case RevertToFollowKeyboard:
	    zero_ref(focusWin);
	    dev->focus->win = focusWin;
	    break;
	case RevertToNone:
	    zero_ref(focusWin);
	    focusWin.type = integer_type;
	    dev->focus->win = focusWin;
	    break;
	case RevertToPointerRoot:
	    dev->focus->win = GlobalRoot->topchild;
	    break;
	case RevertToParent:
	    ancestry_ptr = compute_ancestry(pWin, ancestry);
	    /* Try one up ancestry tree first */
	    ancestry_ptr = &ancestry[1];
	    while (ancestry_ptr->type != null_type &&
		    ancestry_ptr->type == xn_canvas_type) {
		if (is_ref_zero(*ancestry_ptr)) {
		    zero_ref(focusWin);
		    focusWin.type = integer_type;
		    dev->focus->win = focusWin;
		    continue;
		} else if (!cs_viewable(*ancestry_ptr))
		    ancestry_ptr++;
		else
		    break;
	    }
	    if (ancestry_ptr->type != xn_canvas_type) {
		zero_ref(focusWin);
		focusWin.type = integer_type;
		dev->focus->win = focusWin;
		continue;
	    }
	    dev->focus->revert = RevertToNone;
	    focusWin = getref(ancestry_ptr);
	    dev->focus->win = focusWin;
	    incref(focusWin);
	    device_revert++;
	    break;
	}
	if (xncv_ref(oldWin)) {
	    device_post_crossings(dev, oldWin, dev->focus->win,
				  FocusOut, FocusIn, 1);
	    decref(oldWin);
	} else
	    device_post_crossings(dev, oldWin, dev->focus->win,
				  0, FocusIn, 1);
    }
}

DeviceDestroyGrab(pWin)
    REF         pWin;
{
    DeviceIntPtr dev;
    GrabPtr     chain,
                prev,
                remove = NULL;

    if (!device_grab)
	return;
    for (dev = inputInfo.devices; dev; dev = dev->next) {
	if (!dev->grab)
	    continue;
	prev = chain = dev->grab;
	do {
	    if (xncv_ref(pWin) == xncv_ref(chain->window)) {
		remove = chain;
		if (!chain->passive)
		    decref(pWin);
		device_grab--;
		if (chain == dev->grab)
		    dev->grab = chain->all_next;
		else
		    prev->all_next = chain->all_next;
		/*
		 * this is the case where a focus window got a
		 * NotifyWhileGrabbed and now we give it a NotifyNormal
		 */
		if (dev->focus->win.type == xn_canvas_type) {
		    device_post_crossings(dev, NULLREF,
					  dev->focus->win, 0, FocusIn, 1);
		}
	    } else
		prev = chain;
	    if (chain)
		chain = chain->all_next;
	} while (chain != NULL);
	if (remove && remove->passive) {
	    Xfree(remove);
	}
    }
}

int
SendEvent(client, d, dest, propagate, ev, mask, count)
    ClientPtr   client;
    DeviceIntPtr d;
    Window      dest;
    Bool        propagate;
    xEvent     *ev;
    Mask        mask;
{
    REF         ref_pWin;
    XNCANVAS    pWin;
    REF         effectiveFocus;	/* only set if dest==InputFocus */

    /*
     * REF GetCurrentRootWindow(); REF spriteWin=GetSpriteWindow();
     */
    extern REF  get_currentinputfocus();

    effectiveFocus = NULLREF;
    if (dest == PointerWindow)
	ref_pWin = get_currentinputfocus();
    else if (dest == InputFocus) {
	REF         inputFocus;

	if (!d->focus) return BadDevice;
	inputFocus = d->focus->win;
	if (inputFocus.type == integer_type)
	    return Success;

	/*
	 * If the input focus is PointerRootWin, send the event to where the
	 * pointer is if possible, then perhaps propogate up to root.
	 */
	/*
	 * if (entity_addr(inputFocus) == entity_addr(globalRoot.topchild))
	 * inputFocus = GetCurrentRootWindow();
	 * 
	 * if (IsParent(inputFocus, spriteWin)) { effectiveFocus = inputFocus;
	 * ref_pWin = spriteWin; } else
	 */
	if (inputFocus.type == null_type)
	    effectiveFocus = ref_pWin = get_currentinputfocus();
	else
	    effectiveFocus = ref_pWin = inputFocus;
    } else
	ref_pWin = LookupWindow(dest, client);
    pWin = xncv_ref(ref_pWin);
    if (!pWin)
	return BadWindow;
    if ((propagate != xFalse) && (propagate != xTrue)) {
	client->errorValue = propagate;
	return BadValue;
    }
    ev->u.u.type |= 0x80;
    if (propagate && wOtherInputMasks(pWin)) {
	for (;
		xncv_ref(ref_pWin);
		ref_pWin =
		cs_parent(ref_pWin)) {
	    if (DeviceDeliverEventsToWindow(xncv_ref(ref_pWin),
					    ev, count, mask, NullGrab, d->id))
		return Success;
	    if (xncv_ref(pWin) == xncv_ref(effectiveFocus))
		return Success;
	    mask &= ~wOtherInputMasks(pWin)->dontPropagateMask[d->id];
	}
    } else
	(void) (DeviceDeliverEventsToWindow(pWin, ev, count, mask, NullGrab, d->id));
    return Success;
}

#endif				/* XINPUT */

