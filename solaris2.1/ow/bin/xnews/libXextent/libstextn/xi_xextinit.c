#ident "@(#)xi_xextinit.c	24.8 91/07/06 HP/MIT"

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
/* $XConsortium: xextinit.c,v 1.2 89/10/12 12:20:01 gms Exp $ */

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
 *  Dispatch routines and initialization routines for the X input extension.
 *
 */

#define	 NUMTYPES 15

#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <X11server/extnsionst.h>
#include <X11server/extnsionst.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>
#include <Xinput/XIkeys.h>
#include <X11server/cache.h>

static Mask 	lastExtEventMask = 1;
int  		ExtEventIndex;
Mask		ExtValidMasks[EMASKSIZE];
Mask		ExtExclusiveMasks[EMASKSIZE];
struct  dev_type
    {
    Atom	type;
    char	*name;
    }dev_type [] = {
	    {0,"KEYBOARD"},
	    {0,"MOUSE"},
	    {0,"TABLET"},
	    {0,"LIGHTPEN"},
	    {0,"TOUCHSCREEN"},
	    {0,"TOUCHPAD"},
	    {0,"BARCODE"},
	    {0,"BUTTONBOX"},
	    {0,"KNOB_BOX"},
	    {0,"ONE_KNOB"},
	    {0,"NINE_KNOB"},
	    {0,"TRACKBALL"},
	    {0,"QUADRATURE"},
	    {0,"ID_MODULE"},
	    {0,"SPACEBALL"},
	    {0,"DATAGLOVE"},
	    {0,"EYETRACKER"},
	    {0,"CURSORKEYS"},
	    {0,"FOOTMOUSE"}};

CARD8  event_base [numInputClasses];
XExtEventInfo EventInfo[32];
struct object EventKeyNames[256];
/*****************************************************************
 *
 * Globals referenced elsewhere in the server.
 *
 */

int 	IReqCode = 0;
int	BadDevice = 0;
int	BadEvent = 1;
int	BadMode = 2;
int	DeviceBusy = 3;
int	BadClass = 4;

Mask	DevicePointerMotionMask;
Mask	DevicePointerMotionHintMask;
Mask	DeviceFocusChangeMask;
Mask	DeviceStateNotifyMask;

int	DeviceValuator;
int	DeviceKeyPress;
int	DeviceKeyRelease;
int	DeviceButtonPress;
int	DeviceButtonRelease;
int	DeviceMotionNotify;
int	DeviceFocusIn;
int	DeviceFocusOut;
int	ProximityIn;
int	ProximityOut;
int	DeviceStateNotify;
int	DeviceKeyStateNotify;
int	DeviceButtonStateNotify;
int	DeviceMappingNotify;
int	ChangeDeviceNotify;

int	RT_INPUTCLIENT;

/*****************************************************************
 *
 * Externs defined elsewhere in the X server.
 *
 */

extern	void			(* ReplySwapVector[256]) ();
extern	void			(* EventSwapVector[]) ();
extern	XExtensionVersion	AllExtensionVersions[];
extern	InputInfo		inputInfo;
Mask	PropagateMask[MAX_DEVICES];
extern	int InputClientGone();

/*****************************************************************
 *
 * Declarations of local routines.
 *
 */

int	ProcIDispatch();
int	SProcIDispatch();
void	SReplyIDispatch();
void	IResetProc();
void	SEventIDispatch();
void	NotImplemented();

/**********************************************************************
 *
 * IExtensionInit - initialize the input extension.
 *
 * Called from InitExtensions in main() or from QueryExtension() if the
 * extension is dynamically loaded.
 *
 * This extension has several events and errors.
 *
 */

	/* necessary for Postscript */
extern DICT  *keyword_handlers_dict;
extern struct object defaulterrordict;
extern PostScript();



void
XInputExtensionInit()
{
    ExtensionEntry *extEntry, *AddExtension();
    int XShutDownDevice();
    void device_focus_canvas(), device_id();
    enum error_type dial_motion_handler(), button_handler();
	void sunview_dials_sleep(), sunview_dials_wake();
    struct object obj;

    extEntry = AddExtension(INAME, IEVENTS, IERRORS, ProcIDispatch,
		   SProcIDispatch, IResetProc, StandardMinorOpcode);
    if (extEntry) {
	InitCoreInput();

	/*
	 * PostScript support for extension
	 */
    	define_X_operator("devicefocuscanvas", device_focus_canvas);
    	define_X_operator("deviceid", device_id);
	define_X_operator("sunviewdialssleep", sunview_dials_sleep);
	define_X_operator("sunviewdialswake", sunview_dials_wake);

	/*  Add handlers to the keyword handlers */

	obj.value.integer = (long) dial_motion_handler;
	define_object_in_dictionary(new_name_from_str(DEVICE_MOTION_NOTIFY),
				    obj, keyword_handlers_dict,(ENTITY *)0);
	obj.value.integer = (long) button_handler;
	define_object_in_dictionary(new_name_from_str(DEVICE_BUTTON_PRESS),
				    obj, keyword_handlers_dict,(ENTITY *)0);
	obj.value.integer = (long) button_handler;
	define_object_in_dictionary(new_name_from_str(DEVICE_BUTTON_RELEASE),
				    obj, keyword_handlers_dict,(ENTITY *)0);

	IReqCode = extEntry->base;
	AllExtensionVersions[IReqCode-128].major_version = 1;
	AllExtensionVersions[IReqCode-128].minor_version = 0;
	AllExtensionVersions[IReqCode-128].present = TRUE;
	(void)MakeAtom(INAME, 11, TRUE);
	MakeDeviceTypeAtoms ();
	RT_INPUTCLIENT = CreateNewResourceType(InputClientGone);
	RT_INPUTCLIENT |= RC_ENTITY;
	FixExtensionEvents (extEntry);
	ReplySwapVector[IReqCode]                = SReplyIDispatch;
	EventSwapVector[DeviceValuator]          = SEventIDispatch;
	EventSwapVector[DeviceKeyPress]          = SEventIDispatch;
	EventSwapVector[DeviceKeyRelease]        = SEventIDispatch;
	EventSwapVector[DeviceButtonPress]       = SEventIDispatch;
	EventSwapVector[DeviceButtonRelease]     = SEventIDispatch;
	EventSwapVector[DeviceMotionNotify]      = SEventIDispatch;
	EventSwapVector[DeviceFocusIn]           = SEventIDispatch;
	EventSwapVector[DeviceFocusOut]          = SEventIDispatch;
	EventSwapVector[ProximityIn]             = SEventIDispatch;
	EventSwapVector[ProximityOut]            = SEventIDispatch;
	EventSwapVector[DeviceStateNotify]       = SEventIDispatch;
	EventSwapVector[DeviceKeyStateNotify]    = SEventIDispatch;
	EventSwapVector[DeviceButtonStateNotify] = SEventIDispatch;
	EventSwapVector[DeviceMappingNotify]     = SEventIDispatch;
	EventSwapVector[ChangeDeviceNotify]      = SEventIDispatch;
    } else {
	osi_server_shutdown(SHUTDOWN_ABORT, "AddExtensions failed",
				"xi_xextinit.c:XInputExtensionInit()");
    }
}

/*************************************************************************
 *
 * ProcIDispatch - main dispatch routine for requests to this extension.
 * This routine is used if server and client have the same byte ordering.
 *
 */

int
ProcIDispatch (client)
ClientPtr client;
{
    REQUEST(xReq);
    if (stuff->data == X_GetExtensionVersion)
	return(ProcXGetExtensionVersion(client));
    if (stuff->data == X_ListInputDevices)
	return(ProcXListInputDevices(client));
    else if (stuff->data == X_OpenDevice)
        return(ProcXOpenDevice(client));
    else if (stuff->data == X_CloseDevice)
        return(ProcXCloseDevice(client));
    else if (stuff->data == X_SetDeviceMode)
	return(ProcXSetDeviceMode(client));
    else if (stuff->data == X_SelectExtensionEvent)
	return(ProcXSelectExtensionEvent(client));
    else if (stuff->data == X_GetSelectedExtensionEvents)
        return(ProcXGetSelectedExtensionEvents(client));
    else if (stuff->data == X_ChangeDeviceDontPropagateList)
        return(ProcXChangeDeviceDontPropagateList(client));
    else if (stuff->data == X_GetDeviceDontPropagateList)
        return(ProcXGetDeviceDontPropagateList(client));
    else if (stuff->data == X_GetDeviceMotionEvents)
	return(ProcXGetDeviceMotionEvents(client));
    else if (stuff->data == X_ChangeKeyboardDevice)
	return(ProcXChangeKeyboardDevice(client));
    else if (stuff->data == X_ChangePointerDevice)
	return(ProcXChangePointerDevice(client));
    else if (stuff->data == X_GrabDevice)
	return(ProcXGrabDevice(client));
    else if (stuff->data == X_UngrabDevice)
	return(ProcXUngrabDevice(client));
    else if (stuff->data == X_GrabDeviceKey)
	return(ProcXGrabDeviceKey(client));
    else if (stuff->data == X_UngrabDeviceKey)
	return(ProcXUngrabDeviceKey(client));
    else if (stuff->data == X_GrabDeviceButton)
	return(ProcXGrabDeviceButton(client));
    else if (stuff->data == X_UngrabDeviceButton)
	return(ProcXUngrabDeviceButton(client));
    else if (stuff->data == X_AllowDeviceEvents)
        return(ProcXAllowDeviceEvents(client));
    else if (stuff->data == X_GetDeviceFocus)
	return(ProcXGetDeviceFocus(client));
    else if (stuff->data == X_SetDeviceFocus)
	return(ProcXSetDeviceFocus(client));
    else if (stuff->data == X_GetFeedbackControl)
	return(ProcXGetFeedbackControl(client));
    else if (stuff->data == X_ChangeFeedbackControl)
	return(ProcXChangeFeedbackControl(client));
    else if (stuff->data == X_GetDeviceKeyMapping)
        return(ProcXGetDeviceKeyMapping(client));
    else if (stuff->data == X_ChangeDeviceKeyMapping)
        return(ProcXChangeDeviceKeyMapping(client));
    else if (stuff->data == X_GetDeviceModifierMapping)
        return(ProcXGetDeviceModifierMapping(client));
    else if (stuff->data == X_SetDeviceModifierMapping)
        return(ProcXSetDeviceModifierMapping(client));
    else if (stuff->data == X_GetDeviceButtonMapping)
        return(ProcXGetDeviceButtonMapping(client));
    else if (stuff->data == X_SetDeviceButtonMapping)
        return(ProcXSetDeviceButtonMapping(client));
    else if (stuff->data == X_QueryDeviceState)
        return(ProcXQueryDeviceState(client));
    else if (stuff->data == X_SendExtensionEvent)
        return(ProcXSendExtensionEvent(client));
    else {
	SendErrorToClient(client, IReqCode, stuff->data, 0, BadRequest);
    }
    return(BadRequest);
}

/*******************************************************************************
 *
 * SProcXDispatch 
 *
 * Main swapped dispatch routine for requests to this extension.
 * This routine is used if server and client do not have the same byte ordering.
 *
 */

int
SProcIDispatch(client)
ClientPtr client;
{
    REQUEST(xReq);
    if (stuff->data == X_GetExtensionVersion)
	return(SProcXGetExtensionVersion(client));
    if (stuff->data == X_ListInputDevices)
	return(SProcXListInputDevices(client));
    else if (stuff->data == X_OpenDevice)
        return(SProcXOpenDevice(client));
    else if (stuff->data == X_CloseDevice)
        return(SProcXCloseDevice(client));
    else if (stuff->data == X_SetDeviceMode)
	return(SProcXSetDeviceMode(client));
    else if (stuff->data == X_SelectExtensionEvent)
	return(SProcXSelectExtensionEvent(client));
    else if (stuff->data == X_GetSelectedExtensionEvents)
        return(SProcXGetSelectedExtensionEvents(client));
    else if (stuff->data == X_ChangeDeviceDontPropagateList)
        return(SProcXChangeDeviceDontPropagateList(client));
    else if (stuff->data == X_GetDeviceDontPropagateList)
        return(SProcXGetDeviceDontPropagateList(client));
    else if (stuff->data == X_GetDeviceMotionEvents)
	return(SProcXGetDeviceMotionEvents(client));
    else if (stuff->data == X_ChangeKeyboardDevice)
	return(SProcXChangeKeyboardDevice(client));
    else if (stuff->data == X_ChangePointerDevice)
	return(SProcXChangePointerDevice(client));
    else if (stuff->data == X_GrabDevice)
	return(SProcXGrabDevice(client));
    else if (stuff->data == X_UngrabDevice)
	return(SProcXUngrabDevice(client));
    else if (stuff->data == X_GrabDeviceKey)
	return(SProcXGrabDeviceKey(client));
    else if (stuff->data == X_UngrabDeviceKey)
	return(SProcXUngrabDeviceKey(client));
    else if (stuff->data == X_GrabDeviceButton)
	return(SProcXGrabDeviceButton(client));
    else if (stuff->data == X_UngrabDeviceButton)
	return(SProcXUngrabDeviceButton(client));
    else if (stuff->data == X_AllowDeviceEvents)
        return(SProcXAllowDeviceEvents(client));
    else if (stuff->data == X_GetDeviceFocus)
	return(SProcXGetDeviceFocus(client));
    else if (stuff->data == X_SetDeviceFocus)
	return(SProcXSetDeviceFocus(client));
    else if (stuff->data == X_GetFeedbackControl)
	return(SProcXGetFeedbackControl(client));
    else if (stuff->data == X_ChangeFeedbackControl)
	return(SProcXChangeFeedbackControl(client));
    else if (stuff->data == X_GetDeviceKeyMapping)
        return(SProcXGetDeviceKeyMapping(client));
    else if (stuff->data == X_ChangeDeviceKeyMapping)
        return(SProcXChangeDeviceKeyMapping(client));
    else if (stuff->data == X_GetDeviceModifierMapping)
        return(SProcXGetDeviceModifierMapping(client));
    else if (stuff->data == X_SetDeviceModifierMapping)
        return(SProcXSetDeviceModifierMapping(client));
    else if (stuff->data == X_GetDeviceButtonMapping)
        return(SProcXGetDeviceButtonMapping(client));
    else if (stuff->data == X_SetDeviceButtonMapping)
        return(SProcXSetDeviceButtonMapping(client));
    else if (stuff->data == X_QueryDeviceState)
        return(SProcXQueryDeviceState(client));
    else if (stuff->data == X_SendExtensionEvent)
        return(SProcXSendExtensionEvent(client));
    else {
	SendErrorToClient(client, IReqCode, stuff->data, 0, BadRequest);
    }
    return(BadRequest);
}

/**********************************************************************
 *
 * SReplyIDispatch
 * Swap any replies defined in this extension.
 *
 */

void
SReplyIDispatch (client, len, rep)
    ClientPtr		client;
    int			len;
    xGrabDeviceReply	*rep;		/* All we look at is the type field */
    {					/* This is common to all replies    */
    if (rep->RepType == X_GetExtensionVersion)
	SRepXGetExtensionVersion(client, len, rep);
    else if (rep->RepType == X_ListInputDevices)
	SRepXListInputDevices (client, len, rep);
    else if (rep->RepType == X_OpenDevice)
	SRepXOpenDevice (client, len, rep);
    else if (rep->RepType == X_SetDeviceMode)
	SRepXSetDeviceMode (client, len, rep);
    else if (rep->RepType == X_GetSelectedExtensionEvents)
	SRepXGetSelectedExtensionEvents (client, len, rep);
    else if (rep->RepType == X_GetDeviceDontPropagateList)
	SRepXGetDeviceDontPropagateList (client, len, rep);
    else if (rep->RepType == X_GetDeviceMotionEvents)
	SRepXGetDeviceMotionEvents (client, len, rep);
    else if (rep->RepType == X_ChangeKeyboardDevice)
	SRepXChangeKeyboardDevice (client, len, rep);
    else if (rep->RepType == X_ChangePointerDevice)
	SRepXChangePointerDevice (client, len, rep);
    else if (rep->RepType == X_GrabDevice)
	SRepXGrabDevice (client, len, rep);
    else if (rep->RepType == X_GetDeviceFocus)
	SRepXGetDeviceFocus (client, len, rep);
    else if (rep->RepType == X_GetFeedbackControl)
	SRepXGetFeedbackControl (client, len, rep);
    else if (rep->RepType == X_GetDeviceKeyMapping)
	SRepXGetDeviceKeyMapping (client, len, rep);
    else if (rep->RepType == X_GetDeviceModifierMapping)
	SRepXGetDeviceModifierMapping (client, len, rep);
    else if (rep->RepType == X_SetDeviceModifierMapping)
	SRepXSetDeviceModifierMapping (client, len, rep);
    else if (rep->RepType == X_GetDeviceButtonMapping)
	SRepXGetDeviceButtonMapping (client, len, rep);
    else if (rep->RepType == X_SetDeviceButtonMapping)
	SRepXSetDeviceButtonMapping (client, len, rep);
    else if (rep->RepType == X_QueryDeviceState)
	SRepXQueryDeviceState (client, len, rep);
    else
	{
	SendErrorToClient(client, IReqCode, rep, 0, BadRequest);
	}
    }

/*****************************************************************************
 *
 *	SEventIDispatch
 *
 *	Swap any events defined in this extension.
 */
void
SEventIDispatch (from, to)
    xEvent	*from;
    xEvent	*to;
    {

    if (from->u.u.type == DeviceValuator)
	SEventDeviceValuator (from, to);
    else if (from->u.u.type == DeviceKeyPress)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceKeyRelease)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceButtonPress)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceButtonRelease)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceMotionNotify)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceFocusIn)
        SEventFocus (from, to);
    else if (from->u.u.type == DeviceFocusOut)
        SEventFocus (from, to);
    else if (from->u.u.type == ProximityIn)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == ProximityOut)
        SKeyButtonPtrEvent (from, to);
    else if (from->u.u.type == DeviceStateNotify)
        SDeviceStateNotifyEvent (from, to);
    else if (from->u.u.type == DeviceKeyStateNotify)
        SDeviceKeyStateNotifyEvent (from, to);
    else if (from->u.u.type == DeviceButtonStateNotify)
        SDeviceButtonStateNotifyEvent (from, to);
    else if (from->u.u.type == DeviceMappingNotify)
        SDeviceMappingNotifyEvent (from, to);
    else if (from->u.u.type == ChangeDeviceNotify)
        SChangeDeviceNotifyEvent (from, to);
    else {
	osi_server_shutdown(SHUTDOWN_ABORT, "Impossible extension-local event",
			"xi_xextinit.c:SEventIDispatch()");
    }
}

/************************************************************************
 *
 * This function swaps the DeviceValuator event.
 *
 */

SEventDeviceValuator (from, to)
    deviceValuator	*from;
    deviceValuator	*to;
    {
    char	n;
    int	i;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    for (i=0; i<6; i++)
	{
        swapl(&to->valuators[i],n);	/* macro - braces are required	    */
	}
    }

SEventFocus (from, to)
    deviceFocus	*from;
    deviceFocus	*to;
    {
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    swapl(&to->time, n);
    swapl(&to->window, n);
    }

SDeviceStateNotifyEvent (from, to)
    deviceStateNotify	*from;
    deviceStateNotify	*to;
    {
    int	i;
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    swapl(&to->time, n);
    swapl(&to->classes_reported, n);
    for (i=0; i<3; i++)
	{
        swapl(&to->valuators[i],n);	/* macro - braces are required	    */
	}
    }

SDeviceKeyStateNotifyEvent (from, to)
    deviceKeyStateNotify	*from;
    deviceKeyStateNotify	*to;
    {
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    }

SDeviceButtonStateNotifyEvent (from, to)
    deviceButtonStateNotify	*from;
    deviceButtonStateNotify	*to;
    {
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    }

SChangeDeviceNotifyEvent (from, to)
    changeDeviceNotify	*from;
    changeDeviceNotify	*to;
    {
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    swapl(&to->time, n);
    }

SDeviceMappingNotifyEvent (from, to)
    deviceMappingNotify	*from;
    deviceMappingNotify	*to;
    {
    char	n;

    *to = *from;
    swaps(&to->sequenceNumber,n);
    swapl(&to->time, n);
    }

/************************************************************************
 *
 * This function sets up extension event types and masks.
 *
 */

FixExtensionEvents (extEntry)
    ExtensionEntry 	*extEntry;
    {
    Mask		mask, GetNextExtEventMask();
    void		SetMaskForExtEvent();
    void		AllowPropagateSuppress();

    DeviceValuator  	    = extEntry->eventBase;
    DeviceKeyPress   	    = DeviceValuator + 1;
    DeviceKeyRelease 	    = DeviceKeyPress + 1;
    DeviceButtonPress       = DeviceKeyRelease + 1;
    DeviceButtonRelease     = DeviceButtonPress + 1;
    DeviceMotionNotify      = DeviceButtonRelease + 1;
    DeviceFocusIn  	    = DeviceMotionNotify + 1;
    DeviceFocusOut	    = DeviceFocusIn + 1;
    ProximityIn  	    = DeviceFocusOut + 1;
    ProximityOut  	    = ProximityIn + 1;
    DeviceStateNotify  	    = ProximityOut + 1;
    DeviceMappingNotify     = DeviceStateNotify + 1;
    ChangeDeviceNotify      = DeviceMappingNotify + 1;
    DeviceKeyStateNotify    = ChangeDeviceNotify + 1;
    DeviceButtonStateNotify = DeviceKeyStateNotify + 1;

    event_base[KeyClass] = DeviceKeyPress;
    event_base[ButtonClass] = DeviceButtonPress;
    event_base[ValuatorClass] = DeviceMotionNotify;
    event_base[ProximityClass] = ProximityIn;
    event_base[FocusClass] = DeviceFocusIn;
    event_base[OtherClass] = DeviceStateNotify;

    BadDevice += extEntry->errorBase;
    BadEvent += extEntry->errorBase;
    BadMode += extEntry->errorBase;
    DeviceBusy += extEntry->errorBase;
    BadClass += extEntry->errorBase;

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, DeviceKeyPress, DEVICE_KEY_PRESS);
    AllowPropagateSuppress (mask);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, DeviceKeyRelease, DEVICE_KEY_RELEASE);
    AllowPropagateSuppress (mask);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, DeviceButtonPress, DEVICE_BUTTON_PRESS);
    AllowPropagateSuppress (mask);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, DeviceButtonRelease, DEVICE_BUTTON_RELEASE);
    AllowPropagateSuppress (mask);

    mask = GetNextExtEventMask ();
    DevicePointerMotionMask = mask;
    SetMaskForExtEvent (mask, DeviceMotionNotify, DEVICE_MOTION_NOTIFY);
    AllowPropagateSuppress (mask);

    DeviceFocusChangeMask = GetNextExtEventMask ();
    SetMaskForExtEvent (DeviceFocusChangeMask, DeviceFocusIn, DEVICE_FOCUS_IN);
    SetMaskForExtEvent (DeviceFocusChangeMask, DeviceFocusOut,
			DEVICE_FOCUS_OUT);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, ProximityIn, DEVICE_PROXIMITY_IN);
    SetMaskForExtEvent (mask, ProximityOut, DEVICE_PROXIMITY_OUT);
    AllowPropagateSuppress (mask);

    mask = GetNextExtEventMask ();
    DeviceStateNotifyMask = mask;
    SetMaskForExtEvent (mask, DeviceStateNotify, DEVICE_STATE_NOTIFY);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, DeviceMappingNotify, DEVICE_MAPPING_NOTIFY);

    mask = GetNextExtEventMask ();
    SetMaskForExtEvent (mask, ChangeDeviceNotify, DEVICE_CHANGE_NOTIFY);
    }

/************************************************************************
 *
 * This function restores extension event types and masks to their 
 * initial state.
 *
 */

RestoreExtensionEvents ()
    {
    int	i;

    IReqCode = 0;

    for (i=0; i<ExtEventIndex-1; i++)
	{
        SetMaskForEvent(0,EventInfo[i].type);
        EventInfo[i].mask = 0;
        EventInfo[i].type = 0;
	}
    ExtEventIndex = 0;
    lastExtEventMask = 1;
    DeviceValuator = 0;
    DeviceKeyPress = 1;
    DeviceKeyRelease = 2;
    DeviceButtonPress = 3;
    DeviceButtonRelease = 4;
    DeviceMotionNotify = 5;
    DeviceFocusIn = 6;
    DeviceFocusOut = 7;
    ProximityIn = 8;
    ProximityOut = 9;
    DeviceStateNotify = 10;
    DeviceMappingNotify = 11;
    ChangeDeviceNotify = 12;
    DeviceKeyStateNotify = 13;
    DeviceButtonStateNotify = 13;

    BadDevice = 0;
    BadEvent = 1;
    BadMode = 2;
    DeviceBusy = 3;
    BadClass = 4;

    }

/***********************************************************************
 *
 * IResetProc.
 * Remove reply-swapping routine.
 * Remove event-swapping routine.
 *
 */

void
IResetProc()
    {

    ReplySwapVector[IReqCode] = NotImplemented;
    EventSwapVector[DeviceValuator] = NotImplemented;
    EventSwapVector[DeviceKeyPress] = NotImplemented;
    EventSwapVector[DeviceKeyRelease] = NotImplemented;
    EventSwapVector[DeviceButtonPress] = NotImplemented;
    EventSwapVector[DeviceButtonRelease] = NotImplemented;
    EventSwapVector[DeviceMotionNotify] = NotImplemented;
    EventSwapVector[DeviceFocusIn] = NotImplemented;
    EventSwapVector[DeviceFocusOut] = NotImplemented;
    EventSwapVector[ProximityIn] = NotImplemented;
    EventSwapVector[ProximityOut] = NotImplemented;
    EventSwapVector[DeviceStateNotify] = NotImplemented;
    EventSwapVector[DeviceKeyStateNotify] = NotImplemented;
    EventSwapVector[DeviceButtonStateNotify] = NotImplemented;
    EventSwapVector[DeviceMappingNotify] = NotImplemented;
    EventSwapVector[ChangeDeviceNotify] = NotImplemented;
    RestoreExtensionEvents ();
    }

/***********************************************************************
 *
 * Assign an id and type to an input device.
 *
 */

int
AssignTypeAndName (dev, type, name)
    DeviceIntPtr dev;
    Atom type;
    char *name;
    {
    dev->type = type;
    dev->name = (char *) xalloc(strlen(name)+1);
    strcpy (dev->name, name);
    }

/***********************************************************************
 *
 * Make device type atoms.
 *
 */

int
MakeDeviceTypeAtoms ()
    {
    int i;

    for (i=0; i<NUMTYPES; i++)
	dev_type[i].type = 
		MakeAtom (dev_type[i].name, strlen(dev_type[i].name), 1);
    }

/**************************************************************************
 *
 * Return a DeviceIntPtr corresponding to a specified device id.
 * This will not return the pointer or keyboard, or devices that are not on.
 *
 */

DeviceIntPtr
LookupDeviceIntRec (id)
    CARD8 id;
    {
    DeviceIntPtr dev;

    for (dev=inputInfo.devices; dev; dev=dev->next)
	{
	if (dev->id == id)
	    {
	    if (id == inputInfo.pointer->id || id == inputInfo.keyboard->id)
		return (NULL);
	    return (dev);
	    }
	}
    return (NULL);
    }

/**************************************************************************
 *
 * Allow the specified event to be restricted to being selected by one
 * client at a time.
 * The default is to allow more than one client to select the event.
 *
 */

void
SetExclusiveAccess (mask)
    Mask mask;
    {
    int i;

    for (i=0; i<MAX_DEVICES; i++)
	ExtExclusiveMasks[i] |= mask;
    }

/**************************************************************************
 *
 * Allow the specified event to have its propagation suppressed.
 * The default is to not allow suppression of propagation.
 *
 */

void
AllowPropagateSuppress (mask)
    Mask mask;
    {
    int i;

    for (i=0; i<MAX_DEVICES; i++)
	PropagateMask[i] |= mask;
    }

/**************************************************************************
 *
 * Return the next available extension event mask.
 *
 */

Mask 
GetNextExtEventMask ()
    {
    int i;
    Mask mask = lastExtEventMask;

    if (lastExtEventMask == 0) {
	osi_server_shutdown(SHUTDOWN_FATAL,"no more event masks are available",
		"xi_xextinit.c:GetNextExtEventMask()");
    }
    lastExtEventMask <<= 1;

    for (i=0; i<MAX_DEVICES; i++)
	ExtValidMasks[i] |= mask;
    return mask;
    }

/**************************************************************************
 *
 * Assign the specified mask to the specified event.
 *
 */

void
SetMaskForExtEvent(mask, event, event_name)
    Mask mask;
    int event;
    char *event_name;
{
  struct object *key = &EventKeyNames[event];
  *key = new_name_from_str(event_name);

  EventInfo[ExtEventIndex].mask = mask;
  EventInfo[ExtEventIndex++].type = event;

  if ((event < LASTEvent) || (event >= 128)) {
	osi_server_shutdown(SHUTDOWN_FATAL,"bogus event number",
		"xi_xextinit.c:SetMaskForExtEvent()");
  }
  SetMaskForEvent(mask,event);
}
#endif /* XINPUT */
