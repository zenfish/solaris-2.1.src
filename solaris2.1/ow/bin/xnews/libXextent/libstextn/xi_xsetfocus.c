#ident "@(#)xi_xsetfocus.c	24.12 91/07/06 LIBXEXTENT HP/MIT"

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
/* $XConsortium: xsetfocus.c,v 1.3 89/11/06 19:26:43 rws Exp $ */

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

/***********************************************************************
 *
 * Request to set the focus for an extension device.
 *
 */

#define	 NEED_EVENTS
#define	 NEED_REPLIES
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>
#include <Xinput/Xr4.h>
#include <X11server/windowstr.h>
#include <X11server/inputstr.h>
#include    <Core/obj_types.h>
#include <nucleus/time.h>

extern	int 		IReqCode;
extern	int		BadDevice;
extern	InputInfo	inputInfo;
extern	void		(* ReplySwapVector[256]) ();
DeviceIntPtr		LookupDeviceIntRec();
struct object * compute_ancestry();
extern struct object redistribute_keyword;

/***********************************************************************
 *
 * This procedure sets the focus for a device.
 *
 */

int
SProcXSetDeviceFocus(client)
    register ClientPtr client;
    {
    register char n;

    REQUEST(xSetDeviceFocusReq);
    swaps(&stuff->length, n);
    swapl(&stuff->focus, n);
    swapl(&stuff->time, n);
    return(ProcXSetDeviceFocus(client));
    }

/***********************************************************************
 *
 * This procedure sets the focus for a device.
 *
 */

int
ProcXSetDeviceFocus(client)
    register ClientPtr client;
    {
    int				ret;
    register DeviceIntPtr	dev;
    TimeStamp	time;

    REQUEST(xSetDeviceFocusReq);
    REQUEST_SIZE_MATCH(xSetDeviceFocusReq);

    dev = LookupDeviceIntRec (stuff->device);
    if (dev == NULL)
	{
	SendErrorToClient(client, IReqCode, X_SetDeviceFocus, 0, BadDevice);
	return Success;
	}

    ret = DeviceSetInputFocus (client, dev, stuff->focus, stuff->revertTo,
	stuff->time, TRUE);
    if (ret != Success)
	SendErrorToClient(client, IReqCode, X_SetDeviceFocus, 0, ret);

    return Success;
    }
int device_revert = 0;	/* a flag to determine whether to revert */
/*
	Set the input focus and remember it using this code:
		None 	set window ref to be integer type
		FollowKeyboard	set window ref to null
		PointerRoot 	set window to be root window
		WID		set window to be clients actual window

	The othe places that us this encoding are DeviceRevertFocus and
	device_set_focus_window passing it to dials.ps
*/

DeviceSetInputFocus(client, dev, focusID, revertTo, ctime, followOK)
	ClientPtr       client;
	DeviceIntPtr    dev;
	Window          focusID;
	CARD8           revertTo;
	Time       	ctime;
	Bool            followOK;
{
	REF    focusWin;
	register REF    keyWin;
        REF    oldWin;
	TimeStamp       time;
	extern REF	get_currentinputfocus();
	void device_post_crossings();
	struct object old, new;

        /* time = ClientTimeToServerTime(stuff->time); */

	focusWin = NULLREF;
	if ((revertTo != RevertToParent) &&
	    (revertTo != RevertToPointerRoot) &&
	    (revertTo != RevertToNone) &&
	    ((revertTo != RevertToFollowKeyboard) || !followOK)) {
		client->errorValue = revertTo;
		return BadValue;
	}

	/* device never init'ed */
	if ( !dev->focus) return BadAccess;

	/* if not zero ref */
	oldWin = dev->focus->win;
	if (device_revert &&
   	    xncv_ref(dev->focus->win) &&
   	    (dev->focus->win.type != integer_type) &&
	    (xncv_ref(dev->focus->win) != 
		xncv_ref(GlobalRoot->topchild))) {
		decref(dev->focus->win);
		device_revert--;
	}
	switch (focusID) {
	case None:
		zero_ref(focusWin);
		focusWin.type = integer_type;
		dev->focus->win = focusWin;
		break;
	case FollowKeyboard:
		keyWin = get_currentinputfocus();
		if (keyWin.type == null_type) {
			client->errorValue = BadMatch;
			return(BadMatch);
		}
		zero_ref(focusWin);
		dev->focus->revert = revertTo;
		dev->focus->win = focusWin;
		device_revert++;
		break;
	case PointerRoot:
		dev->focus->win = GlobalRoot->topchild;
		incref(dev->focus->win);
		break;
	default:
		focusWin = LookupWindow(focusID, client);
		if (is_ref_zero(focusWin)) {
			client->errorValue = focusID;
			return BadWindow;
		} else if
			(!cs_viewable(focusWin))
			return (BadMatch);
		/* do it here until there is a better place*/
		dev->focus->revert = revertTo;
		dev->focus->win = focusWin;
		incref(dev->focus->win);
		device_revert++;
		break;
	}

	set_object_from_ref(&old, oldWin);
	set_object_from_ref(&new, dev->focus->win);
	device_post_crossings(dev, old, new,
		FocusOut, FocusIn, 1 /*,x, y, time */);
	return Success;
}
/*
	The next two functions are taken from the core input:
	server/nucleus/input.c
	Any change in function in that file should be reflected in these two
	functions (they have device_ tacked in from of their original name).
	The difference is that they do not enqueue a NeWS event, but send
	an X event.
*/

#define LISTSIZE	256
typedef enum { Across, Down, Up } Direction;


/*
 * name is the event name.
 * direction is the direction of the crossing.
 * actioncv is the canvas that we are taking action on.
 * othercv is the other canvas involved in the crossing.
 */
void
device_send_detailpointer(type, direction, actioncv, othercv, detail, dev)
    int type;
    Direction direction;
    struct object *actioncv, *othercv;
    int detail;
    DeviceIntPtr dev;
{
    struct object pointers[LISTSIZE];
    register struct object *list_ptr, *pointers_ptr;
    struct object cv;
    REF cvref;
    int mode;

	if (dev->grab) mode = NotifyWhileGrabbed;
	else mode = NotifyNormal;

    if (type != 0 && actioncv->type == xn_canvas_type) {
	set_object_from_ref(&cv, CanvasUnderMouse);
	pointers_ptr = compute_ancestry(cv, pointers);
	pointers_ptr--;
	while (pointers_ptr > pointers
		&& !equal_object(actioncv, pointers_ptr)
		&& !equal_object(othercv, pointers_ptr)) {
		pointers_ptr--;
	}
	/* if true, then P is an inferior of actioncv */
	if (equal_object(pointers_ptr, actioncv) && pointers_ptr != pointers) {
	    /* find out it is a descendent of or equivalent to othercv */
	    list_ptr = pointers_ptr - 1;
	    while (list_ptr > pointers && !equal_object(list_ptr, othercv)) {
		list_ptr--;
	    }
	    if (!equal_object(list_ptr, othercv)) {
		/* not a descendent of othercv, check if P is an ancestor */
		cvref = getref(othercv);
		while (cvref.type == xn_canvas_type
			&& !equal_ref(cvref, getref(&cv)))
		    cvref = cs_parent(cvref);
		if (cvref.type != xn_canvas_type) {
		    /* P is not an ancestor or othercv - send events */
		    if (direction == Up) {
		        do {
				DeviceFocusEvent(dev, type, mode,
				detail, getref(&pointers_ptr[-1]));
			    /* senddetailevent(event, getref(&pointers_ptr[-1]));
			    */
			    pointers_ptr--;
		        } while (pointers_ptr > pointers);
		    } else {
			list_ptr = pointers;
			do {
				DeviceFocusEvent(dev, type, mode,
				detail, getref(&pointers_ptr[-1]));
			    /* senddetailevent(event, getref(&list_ptr[0]));
			    */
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
device_post_crossings(dev, from, to, out_name, in_name, detailpointer, x, y, time)
	DeviceIntPtr dev;
    struct object  *from, *to;
    int out_name, in_name;
    int		    detailpointer;
    fract           x, y;
    TimeStamp	    time;
{
    register struct object *entries_ptr, *exits_ptr;
    struct object entries[LISTSIZE], exits[LISTSIZE];
    int mode;
    GrabPtr chain;

    assert(from->type == null_type
	|| (from->type== integer_type )
	|| from->type == xn_canvas_type);
    assert(to->type == null_type
	|| (to->type== integer_type )
	|| to->type == xn_canvas_type);

	chain = dev->grab;
	while (chain != NULL) {
		if (!chain->passive) break;
		chain = chain->all_next;
	} 

	if (chain) mode = NotifyWhileGrabbed;
	else mode = NotifyNormal;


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
	/* register struct corpus *b, *newb;
	REF ev, newe; */
	register struct object *list_ptr;

	/* ev = pnew(NO_POOL, event_type, 0);
	b = corpus_of(ev);
	set_typed_object(&b->corpus.event.action, integer_type);
	b->corpus.event.name = *out_name;
	b->corpus.event.loc_x = floorfr(x);
	b->corpus.event.loc_y = floorfr(y);
	b->corpus.event.time = time;
	if (from->type != xn_canvas_type || refcount_of(*from) > 0) {
	    b->corpus.event.client_data = *from;
	    object_incref(from);
	}
	*/

	if (exits[0].type == integer_type) {	/* Null */
	    assert(exits == exits_ptr-1);
	    direction = Across;
	    detail = DETAILNONE;
	} else if (exits[0].type == null_type) {	/* Follow Keyboard */
	    assert(exits == exits_ptr-1);
	    direction = Across;
	    detail = POINTERROOT;
	} else if (exits_ptr != exits && entries_ptr != entries) {
	    direction = Across;
	    detail = NONLINEAR;
	    /*
	     * if P is an inferior of TO, generate out events on each
	     * window from P up to TO exclusive.
	     */
	    if (detailpointer)
	        device_send_detailpointer(FocusOut, Down, from, to, detail,
			dev);
	} else if (exits_ptr == exits) {
	    direction = Down;
	    detail = INFERIOR;
	    /*
	     * if P is an inferior of FROM, but P is not TO or
	     * an inferior of TO or an ancestor of TO, generate
	     * out events on each window from P up to FROM exclusive
	     */
	    if (detailpointer)
	        device_send_detailpointer(FocusOut, Down, from, to , detail,
		dev);
	} else {
	    assert(entries_ptr == entries);
	    direction = Up;
	    detail = ANCESTOR;
	}
	/*
	 * the sending of out events can be disabled by sending in a null
	 */
	if (out_name != 0) {
	    list_ptr = exits;
	    do {
	        if (list_ptr->type != xn_canvas_type
				|| refcount_of(*list_ptr) > 0) {
	            assert(list_ptr->type == xn_canvas_type
		        	|| list_ptr == exits_ptr-1);
		    ;/* X event
	            b->corpus.event.action.value.integer = detail;
		    */
		    if (list_ptr->type == xn_canvas_type)
		    ;/* X event
	                b->corpus.event.canvas = *list_ptr;
		    */
		    else {
			/*
			 * REMIND: X protocol says that this event
			 * get delivered to every framebuffer
			 */
			 /* X event ?
			set_object_from_ref(&b->corpus.event.canvas,
						global_root());
						*/
			assert(list_ptr == exits);
			assert(list_ptr == exits_ptr - 1);
		    }
		    /* 

		    replace with X event

		    incref(b->corpus.event.canvas);
		    newe = pnew(NO_POOL, event_type, 0);
	            newb = corpus_of(newe);
	            corpus_copy(event, newb, b);
	            object_incref(&b->corpus.event.client_data);
	            enqueueX11Event(newe, FALSE);
		    */
			DeviceFocusEvent(dev, FocusOut, mode,
			detail, *list_ptr);
	        }
	        detail = (direction == Across) ? NONLINEARVIRTUAL : VIRTUAL;
		list_ptr++;
	    } while (list_ptr < exits_ptr);
	    ;/* X event
	    zero_ref(b->corpus.event.canvas);
	    */
	} else {
	    detail = (direction == Across) ? NONLINEARVIRTUAL : VIRTUAL;
	}

	/*
	 * In events can be disabled by sending in a null
	 */
	if (in_name != 0) {
		int in_detail;
	    ;/* X event
	    b->corpus.event.name = *in_name;
	    if (to->type != xn_canvas_type || refcount_of(*to) > 0) {
	        if (b->corpus.event.client_data.type != null_type)
	            object_decref(&b->corpus.event.client_data);
		b->corpus.event.client_data = *to;
	        object_incref(to);
	    }
	    */
	    for (list_ptr = entries_ptr - 1; list_ptr > entries; list_ptr--) {
	        assert(list_ptr->type == xn_canvas_type);
	        if (refcount_of(*list_ptr) > 0) {
		    ;/* X event
	            b->corpus.event.action.value.integer = detail;
	            b->corpus.event.canvas = *list_ptr;
	            object_incref(list_ptr);
		    newe = pnew(NO_POOL, event_type, 0);
	            newb = corpus_of(newe);
	            corpus_copy(event, newb, b);
	            object_incref(&b->corpus.event.client_data);
	            enqueueX11Event(newe, FALSE);
		    */
		    DeviceFocusEvent(dev, FocusIn, mode, 
				detail, *list_ptr);
	        }
	    }
	    switch (entries[0].type) {
	      case xn_canvas_type:
	          switch (direction) {
	              case Across:
			  /*
			   * if P is an inferior of TO, generate in events
			   * on each window below B down to P inclusive.
			   */
			  /*
			   * we want these events to be enqueued after
			   * the last enter event
			   */
	    		  if (detailpointer) {
			      device_send_detailpointer(FocusIn, Up, to, from, 
				detail, dev);
		    		;/* X event
			      b->corpus.event.time += 1;
			      b->corpus.event.time -= 1;
		    		*/
			  }
			  in_detail = NONLINEAR;
		    	  ;/* X event
		          b->corpus.event.action.value.integer = NONLINEAR;
		    	*/
		          break;
	              case Down:
			  in_detail = ANCESTOR;
		    		;/* X event
		          b->corpus.event.action.value.integer = ANCESTOR;
		    		*/
		          break;
	              case Up:
	    		  /*
	     		   * if P is an inferior of TO, but P is not FROM or
	     		   * an inferior of FROM or an ancestor of FROM,
			   * generate in events on each window below TO
			   * down to P inclusive.
	     		   */
	    		  if (detailpointer) {
			      device_send_detailpointer(FocusIn, Up, to, from, 
				detail, dev);
		    		;/* X event
			      b->corpus.event.time += 1;
			      b->corpus.event.time -= 1;
		    		*/
			  }
			  in_detail = INFERIOR;
		    ;/* X event
		          b->corpus.event.action.value.integer = INFERIOR;
		    */
		          break;
	          }
		    ;/* X event
	          b->corpus.event.canvas = entries[0];
		    */
	          break;
	      case null_type:
			  in_detail = DETAILNONE;
		    ;/* X event
	          b->corpus.event.action.value.integer = DETAILNONE;
		  set_object_from_ref(&b->corpus.event.canvas, global_root());
		    */
	          break;
	      case integer_type:
			  in_detail = POINTERROOT;
		    ;/* X event
	          b->corpus.event.action.value.integer = POINTERROOT;
		  set_object_from_ref(&b->corpus.event.canvas, global_root());
		    */
	          break;
	      default:
	          assert(0);
	    }
		    ;/* X event
	    incref(b->corpus.event.canvas);
	    enqueueX11Event(ev, FALSE);
		    */
	DeviceFocusEvent(dev, FocusIn, mode,
			in_detail, entries[0]);
	} else {
	    /* decref(ev); */
	}
    }
}

#endif /* XINPUT */
