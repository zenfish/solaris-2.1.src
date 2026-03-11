#ident "@(#)xi_xinputinfo.c	24.12 92/01/27 LIBXEXTENT SMI"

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

/*
 *-----------------------------------------------------------------------
 * xinputinfo.c
 *
 * This file contains missing data structures and functions to get X11/NeWS
 * to look like R4
 *
 *-----------------------------------------------------------------------
 */

#define	 NUMTYPES 15
#define	 NEED_EVENTS
#include <memory.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <X11server/windowstr.h>
#include <X11server/miscstruct.h>
#include <X11server/extnsionst.h>
#include <X11server/extnsionst.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>
#include <X11server/input.h>
#include <cscript/cscript.h>

#ifdef XINPUT
/* The external stuff is defined here */
InputInfo		inputInfo =  {
    0,			/* numDevices total number of devices */
    NULL,		/* devices all devices turned on */
    NULL,		/* off_devices all devices turned off */
    NULL,		/* keyboard the main one for the server */
    NULL		/* pointer device			*/
} ;
#endif

TimeStamp		currentTime;

#ifdef XINPUT

XExtensionVersion 	AllExtensionVersions[128];

/* For debugging just initialize here instead of in libXextent.a 

void
InitExtensions()
{
  XInputExtensionInit();
}
*/
#define MAX_DEVICES	7

DeviceIntPtr
AddInputDevice(deviceProc, autoStart)
    DeviceProc deviceProc;
    Bool autoStart;
{
    register DeviceIntPtr dev;

    if (inputInfo.numDevices >= MAX_DEVICES)
	return (DeviceIntPtr)NULL;
    dev			= (DeviceIntPtr) xalloc(sizeof(DeviceIntRec));
    memset(dev, 0, sizeof(DeviceIntRec));
    if (!dev)
	return (DeviceIntPtr)NULL;
    dev->name		= (char *)NULL;
    dev->type		= 0;
    dev->id		= inputInfo.numDevices;
    inputInfo.numDevices++;
    dev->deviceProc	= deviceProc;
    dev->startup	= autoStart;
    dev->sync.frozen	= FALSE;
    dev->sync.other	= NullGrab;
    dev->sync.state	= NOT_GRABBED;
    dev->sync.event	= (xEvent *) NULL;
    dev->grab		= NullGrab;
    dev->fromPassiveGrab= FALSE;
    dev->key		= (KeyClassPtr)NULL;
    dev->valuator	= (ValuatorClassPtr)NULL;
    dev->button		= (ButtonClassPtr)NULL;
    dev->focus		= (FocusClassPtr)NULL;
    dev->proximity	= (ProximityClassPtr)NULL;
    dev->kbdfeed	= (KbdFeedbackPtr)NULL;
    dev->ptrfeed	= (PtrFeedbackPtr)NULL;
    dev->intfeed	= (IntegerFeedbackPtr)NULL;
    dev->stringfeed	= (StringFeedbackPtr)NULL;
    dev->bell		= (BellFeedbackPtr)NULL;
    dev->leds		= (LedFeedbackPtr)NULL;
    dev->next		= inputInfo.off_devices;
    inputInfo.off_devices = dev;
    return dev;
}

/*-
 *-----------------------------------------------------------------------
 * InitCoreInput --
 *	Initialize core input devices...what else is there
 *	besides pointer and keyboard?
 *
 * Results:
 *	None.
 *
 * Side Effects:
 *	Two DeviceRec's are allocated and registered as the system pointer
 *	and keyboard devices.
 *
 *-----------------------------------------------------------------------
 */
InitCoreInput()
{
    DeviceIntPtr	p, k;
    BYTE    		map[4];
    
    p = AddInputDevice(NULL, TRUE);
    k = AddInputDevice(NULL, TRUE);
    if (!p || !k) {
	osi_server_message(MESSAGE_ERROR, "InitCoreInput(): failed to create input devices");
	abort();
    }
    p->name = "pointer";
    p->type = MakeAtom("MOUSE", strlen("MOUSE"), 1);
    map[1] = 1;
    map[2] = 2;
    map[3] = 3;
    InitPointerDeviceStruct(p, map, 3, NULL, NULL, NULL);
    p->valuator->axes->resolution = 1;
    p->valuator->axes->min_value = 0;
    p->valuator->axes->max_value = 1500;
    k->name = "keyboard";
    k->type =MakeAtom("KEYBOARD", strlen("KEYBOARD"), 1);
    InitKeyboardDeviceStruct(k,NULL,NULL,NULL,NULL);
    inputInfo.pointer = p;
    inputInfo.keyboard = k;
  }




Bool
InitButtonClassDeviceStruct(dev, numButtons, map)
    register DeviceIntPtr dev;
    int numButtons;
    CARD8 *map;
{
    register ButtonClassPtr butc;
    int i;

    butc = (ButtonClassPtr)xalloc(sizeof(ButtonClassRec));
    if (!butc)
	return FALSE;
    butc->numButtons = numButtons;
    for (i = 1; i <= numButtons; i++)
	butc->map[i] = map[i];
    butc->buttonsDown = 0;
    butc->state = 0;
    butc->motionMask = 0;
    memset((char *)butc->down, 0, DOWN_LENGTH);
    dev->button = butc;
    return TRUE;
}

Bool
InitValuatorClassDeviceStruct(dev, numAxes, motionProc, numMotionEvents, mode)
    DeviceIntPtr dev;
    int (*motionProc)();
    int numAxes;
    int numMotionEvents;
    int mode;
{
    register ValuatorClassPtr valc;

    valc = (ValuatorClassPtr)xalloc(sizeof(ValuatorClassRec) +
				    numAxes * sizeof(XAxisInfo) +
				    numAxes * sizeof(unsigned short));
    if (!valc)
	return FALSE;
    valc->GetMotionProc = motionProc;
    valc->numMotionEvents = numMotionEvents;
    valc->motionHintWindow = NullWindow;
    valc->numAxes = numAxes;
    valc->mode = mode;
    valc->axes = (XAxisInfoPtr)(valc + 1);
    valc->axisVal = (unsigned short *)(valc->axes + numAxes);
    dev->valuator = valc;
    return TRUE;
}

Bool
InitFocusClassDeviceStruct(dev)
    DeviceIntPtr dev;
{
    register FocusClassPtr focc;

    focc = (FocusClassPtr)xalloc(sizeof(FocusClassRec));
    if (!focc)
	return FALSE;
    focc->win = GlobalRoot->topchild; /* PointerRootWin; */
    focc->revert = RevertToNone /*None*/;
    focc->time = currentTime;
    focc->trace = NULL;
    focc->traceSize = 0;
    focc->traceGood = 0;
    dev->focus = focc;
    return TRUE;
}

Bool
InitKbdFeedbackClassDeviceStruct(dev, bellProc, controlProc)
    DeviceIntPtr dev;
    void (*bellProc)();
    void (*controlProc)();
{
    register KbdFeedbackPtr feedc;

    feedc = (KbdFeedbackPtr)xalloc(sizeof(KbdFeedbackClassRec));
    if (!feedc)
	return FALSE;
    feedc->BellProc = bellProc;
    feedc->CtrlProc = controlProc;
    feedc->ctrl = defaultKeyboardControl;
    dev->kbdfeed = feedc;
/* XXX don't want to call any control functions yet 
    (*controlProc)(dev, &feedc->ctrl);
*/
    return TRUE;
}

Bool
InitPtrFeedbackClassDeviceStruct(dev, controlProc)
    DeviceIntPtr dev;
    void (*controlProc)();
{
    register PtrFeedbackPtr feedc;

    feedc = (PtrFeedbackPtr)xalloc(sizeof(PtrFeedbackClassRec));
    if (!feedc)
	return FALSE;
    feedc->CtrlProc = controlProc;
    feedc->ctrl = defaultPointerControl;
    dev->ptrfeed = feedc;
/* XXX don't want to call any control functions yet 
    (*controlProc)(dev, &feedc->ctrl);
*/
    return TRUE;
}

InitPointerDeviceStruct(device, map, numButtons, motionProc, controlProc,
			numMotionEvents)
    DevicePtr device;
    CARD8 *map;
    int numButtons;
    void (*controlProc)();
    int (*motionProc)();
    int numMotionEvents;
{
    DeviceIntPtr dev = (DeviceIntPtr)device;

    return(InitButtonClassDeviceStruct(dev, numButtons, map) &&
	   InitValuatorClassDeviceStruct(dev, 2, motionProc,
					 numMotionEvents, 0) &&
	   InitPtrFeedbackClassDeviceStruct(dev, controlProc));
}

Bool
InitKeyboardDeviceStruct(device, pKeySyms, pModifiers, bellProc, controlProc)
    DevicePtr device;
    KeySymsPtr pKeySyms;
    CARD8 pModifiers[];
    void (*bellProc)();
    void (*controlProc)();
{
    DeviceIntPtr dev = (DeviceIntPtr)device;

    return(InitKeyClassDeviceStruct(dev, pKeySyms, pModifiers) &&
	   InitFocusClassDeviceStruct(dev) &&
	   InitKbdFeedbackClassDeviceStruct(dev, bellProc, controlProc));
}

Bool
InitKeyClassDeviceStruct(dev, pKeySyms, pModifiers)
    DeviceIntPtr dev;
    KeySymsPtr pKeySyms;
    CARD8 pModifiers[];
{
/* XXX Don't want to pull in SetKeySymMap and InitModMap until we use them
   or be forced to initialize pKeySyms ...

    int i;
    register KeyClassPtr keyc;

    keyc = (KeyClassPtr)xalloc(sizeof(KeyClassRec));
    if (!keyc)
	return FALSE;
    keyc->curKeySyms.map = (KeySym *)NULL;
    keyc->curKeySyms.mapWidth = 0;
    keyc->curKeySyms.minKeyCode = pKeySyms->minKeyCode;
    keyc->curKeySyms.maxKeyCode = pKeySyms->maxKeyCode;
    keyc->modifierKeyMap = (KeyCode *)NULL;
    keyc->state = 0;
    if (pModifiers)
	xnewscopy((char *)keyc->modifierMap, (char *)pModifiers, MAP_LENGTH);
    else
	memset((char *)keyc->modifierMap, 0, MAP_LENGTH);
    memset((char *)keyc->down, 0, DOWN_LENGTH);
    for (i = 0; i < 8; i++)
	keyc->modifierKeyCount[i] = 0;
    if (!SetKeySymsMap(&keyc->curKeySyms, pKeySyms) || !InitModMap(keyc))
    {
	xfree(keyc->curKeySyms.map);
	xfree(keyc->modifierKeyMap);
	xfree(keyc);
	return FALSE;
    }
    dev->key = keyc;

****/
    return TRUE;
}
/*-
 *-----------------------------------------------------------------------
 * EnableDevice  --
 *
 * Adds the device to the .devices
 * R4 also calls the deviceProc with DEVICE_ON
 *
 *-----------------------------------------------------------------------
 */
Bool
EnableDevice(dev)
    register DeviceIntPtr dev;
{
    register DeviceIntPtr *prev;

    for (prev = &inputInfo.off_devices;
	 *prev && (*prev != dev);
	 prev = &(*prev)->next)
	;
    *prev = dev->next;
    dev->next = inputInfo.devices;
    inputInfo.devices = dev;
    return TRUE;
}
/*-
 *-----------------------------------------------------------------------
 * events.c  -- stuff from r4 
 *
 *-----------------------------------------------------------------------
 */
static Mask filters[128];
void
SetMaskForEvent(mask, event)
    Mask mask;
    int event;
{
    if ((event < LASTEvent) || (event >= 128))
	osi_server_shutdown(SHUTDOWN_FATAL,"bogus event number",
			"xi_xinputinfo.c:SetMaskForEvent()");
    filters[event] = mask;
}

/* XXX Temporary original in xgrabdev.c */
/***********************************************************************
 *
 * This procedure creates an event mask from a list of XEventClasses.
 *
 */
extern	int		BadClass;
extern	int 		IReqCode;
extern	XExtEventInfo	EventInfo[];
DeviceIntPtr		LookupDeviceIntRec();
extern struct object redistribute_keyword;

int
CreateMaskFromList (client, list, count, mask, dev, req)
    ClientPtr		client;
    XEventClass		*list;
    int			count;
    struct tmask	mask[];
    DeviceIntPtr	dev;
    int			req;
{
  int			i,j;
  int			device;
  DeviceIntPtr	tdev;
  extern int		ExtEventIndex;

  for (i=0; i<EMASKSIZE; i++)
    {
      mask[i].mask = 0;
      mask[i].select = FALSE;
    }

  for (i=0; i<count; i++, list++)
    {
      device = *list >> 8;
      tdev = LookupDeviceIntRec (device);
      if (dev != NULL && tdev != dev)
	{
	  SendErrorToClient(client, IReqCode, req, 0, BadClass); 
	  return BadClass;
	}

      for (j=0; j<ExtEventIndex; j++)
	if (EventInfo[j].type == (*list & 0xff))
	  {
	    mask[device].mask |= EventInfo[j].mask;
	    mask[device].select = TRUE;
	    break;
	  }
    }
  return Success;
}
int
DeviceDeliverEventsToWindow(pWin, pEvents, count, filter, grab, mskidx)
    XNCANVAS pWin;
    GrabPtr grab;
    xEvent *pEvents;
    int count;
    Mask filter;
    int mskidx;
{
int i;

	if (!pWin) return;
	if (!cv_xstuff(pWin)) return;
	if (!cv_xstuff(pWin)->client) return;
	if (cv_xstuff(pWin)->client->input_agent.type == null_type) return;
	for (i = 0; i < count; i++) {
		pEvents[i].u.u.sequenceNumber = cv_xstuff(pWin)->client->sequence;
		cv_xstuff(pWin)->client->sequence++;
		}
	cv_xstuff(pWin)->client->sequence--;
  	WriteEventsToClient(cv_xstuff(pWin)->client, count, pEvents);
}
	/*
	 * Does the comparison filtering that was done in R4
	 * DeliverDeviceEvents
	 */
int
CompareMasks(pWin, type, id)
    XNCANVAS	pWin;
    int 	type;
    CARD8	id;
{
    Mask        filter = filters[type];

    if (type & EXTENSION_EVENT_BASE) {
	register OtherInputMasks *inputMasks;
	int         mskidx = id;

	inputMasks = wOtherInputMasks(pWin);
	if (!inputMasks || !(filter & inputMasks->deliverableEvents[mskidx]))
	    return 0;
	return 1;
    }
    return 0;
}

/***********************************************************************
	originally xgetprop.c
 *
 * This procedure gets a list of event classes from a mask word.
 * A single mask may translate to more than one event class.
 *
 */

XEventClass
*ClassFromMask (buf, mask, maskndx, count, mode)
    XEventClass *buf;
    Mask	mask;
    int		maskndx;
    CARD16	*count;
    int		mode;
    {
    int		i,j;
    int		id = maskndx;
    Mask	tmask = 0x80000000;
    extern int	ExtEventIndex;

    for (i=0; i<32; i++,tmask>>=1)
	if (tmask & mask)
	    {
	    for (j=0; j<ExtEventIndex; j++)
		if (EventInfo[j].mask == tmask)
		    {
		    if (mode == COUNT)
			(*count)++;
		    else
		        *buf++ = (id << 8) | EventInfo[j].type;
		    }
	    }
    return (buf);
    }

/*-
 *-----------------------------------------------------------------------
 * dbg_ea  -- a function that does entity_addr for dbx'ing
 *
 *	 REMIND remove
 *
 *-----------------------------------------------------------------------
 */
ENTITY     *
dbg_ea(obj)
    struct object *obj;
{
    REF         r;

    r = getref(obj);
    return entity_addr(r);
}

ENTITY     *
dbg_ear(r)
    REF         r;
{
    return entity_addr(r);
}

char       *
dbg_a(obj)
    struct object obj;
{
    return (char *) (obj.entity << 2);
}
#endif /* XINPUT */
