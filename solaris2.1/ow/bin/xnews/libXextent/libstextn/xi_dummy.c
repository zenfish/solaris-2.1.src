#ident "@(#)xi_dummy.c	24.8 91/07/06 LIBXEXTENT SMI"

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

#ifdef  XINPUT
#define DUMMY
#define	 NEED_REPLIES
#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <X11/Xproto.h>
#include <X11server/inputstr.h>
#include <X11server/windowstr.h>
#include <X11server/scrnintstr.h>
#include <Xinput/XI.h>
extern int IReqCode;

/* typedef struct {
	CARD8 reqType;
	CARD8 data;            
	CARD16 length ;         
} xReq;
*/

static
DummyFcn(st)
char *st;
{
#ifdef DEBUG
	Printf("Dummy Function %s called\n",st);
#endif  /* DEBUG */
}

static
DummyProc (client,explanation)
    register ClientPtr client;
    char *explanation;
{
	REQUEST(xReq);
	/*
	REQUEST_SIZE_MATCH(xReq);
	*/

	SendErrorToClient(client, IReqCode, stuff->data, 0, BadImplementation);
}

ProcXChangePointerDevice(client)
ClientPtr client;
{DummyProc(client,"ProcXChangePointerDevice");}
ProcXGetDeviceKeyMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXGetDeviceKeyMapping");}
SRepXGetDeviceDontPropagateList(client)
ClientPtr client;
{DummyProc(client,"SRepXGetDeviceDontPropagateList");}
ProcXUngrabDevice(client)
ClientPtr client;
{DummyProc(client,"ProcXUngrabDevice");}
SRepXChangePointerDevice(client)
ClientPtr client;
{DummyProc(client,"SRepXChangePointerDevice");}
SRepXGetDeviceKeyMapping(client)
ClientPtr client;
{DummyProc(client,"SRepXGetDeviceKeyMapping");}
SProcXGetFeedbackControl(client)
ClientPtr client;
{DummyProc(client,"SProcXGetFeedbackControl");}
SProcXUngrabDeviceButton(client)
ClientPtr client;
{DummyProc(client,"SProcXUngrabDeviceButton");}
/*
SProcXSendExtensionEvent(client)
ClientPtr client;
{DummyProc(client,"SProcXSendExtensionEvent");}
*/
SProcXChangeDeviceDontPropagateList(client)
ClientPtr client;
{DummyProc(client,"SProcXChangeDeviceDontPropagateList");}
ProcXQueryDeviceState(client)
ClientPtr client;
{DummyProc(client,"ProcXQueryDeviceState");}
ProcXGrabDeviceButton(client)
ClientPtr client;
{DummyProc(client,"ProcXGrabDeviceButton");}
SProcXSetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXSetDeviceButtonMapping");}
SProcXGetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXGetDeviceButtonMapping");}
SProcXChangeDeviceKeyMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXChangeDeviceKeyMapping");}
SRepXQueryDeviceState(client)
ClientPtr client;
{DummyProc(client,"SRepXQueryDeviceState");}
SProcXUngrabDeviceKey(client)
ClientPtr client;
{DummyProc(client,"SProcXUngrabDeviceKey");}
ProcXChangeKeyboardDevice(client)
ClientPtr client;
{DummyProc(client,"ProcXChangeKeyboardDevice");}
SProcXGetDeviceDontPropagateList(client)
ClientPtr client;
{DummyProc(client,"SProcXGetDeviceDontPropagateList");}
ProcXSetDeviceMode(client)
ClientPtr client;
{DummyProc(client,"ProcXSetDeviceMode");}
ProcXGrabDeviceKey(client)
ClientPtr client;
{DummyProc(client,"ProcXGrabDeviceKey");}
SRepXChangeKeyboardDevice(client)
ClientPtr client;
{DummyProc(client,"SRepXChangeKeyboardDevice");}
SProcXChangePointerDevice(client)
ClientPtr client;
{DummyProc(client,"SProcXChangePointerDevice");}
SProcXGetDeviceKeyMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXGetDeviceKeyMapping");}
ProcXSetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXSetDeviceModifierMapping");}
ProcXGetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXGetDeviceModifierMapping");}
SRepXSetDeviceMode(client)
ClientPtr client;
{DummyProc(client,"SRepXSetDeviceMode");}
SProcXUngrabDevice(client)
ClientPtr client;
{DummyProc(client,"SProcXUngrabDevice");}
ProcXAllowDeviceEvents(client)
ClientPtr client;
{DummyProc(client,"ProcXAllowDeviceEvents");}
SRepXSetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"SRepXSetDeviceModifierMapping");}
SRepXGetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"SRepXGetDeviceModifierMapping");}
SProcXQueryDeviceState(client)
ClientPtr client;
{DummyProc(client,"SProcXQueryDeviceState");}
SProcXGrabDeviceButton(client)
ClientPtr client;
{DummyProc(client,"SProcXGrabDeviceButton");}
ProcXGetDeviceMotionEvents(client)
ClientPtr client;
{DummyProc(client,"ProcXGetDeviceMotionEvents");}
SProcXChangeKeyboardDevice(client)
ClientPtr client;
{DummyProc(client,"SProcXChangeKeyboardDevice");}
SRepXGetDeviceMotionEvents(client)
ClientPtr client;
{DummyProc(client,"SRepXGetDeviceMotionEvents");}
SProcXSetDeviceMode(client)
ClientPtr client;
{DummyProc(client,"SProcXSetDeviceMode");}
SProcXGrabDeviceKey(client)
ClientPtr client;
{DummyProc(client,"SProcXGrabDeviceKey");}
ProcXGetFeedbackControl(client)
ClientPtr client;
{DummyProc(client,"ProcXGetFeedbackControl");}
ProcXUngrabDeviceButton(client)
ClientPtr client;
{DummyProc(client,"ProcXUngrabDeviceButton");}
/*
ProcXSendExtensionEvent(client)
ClientPtr client;
{DummyProc(client,"ProcXSendExtensionEvent");}
*/
SProcXSetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXSetDeviceModifierMapping");}
SProcXGetDeviceModifierMapping(client)
ClientPtr client;
{DummyProc(client,"SProcXGetDeviceModifierMapping");}
ProcXChangeDeviceDontPropagateList(client)
ClientPtr client;
{DummyProc(client,"ProcXChangeDeviceDontPropagateList");}
SRepXGetFeedbackControl(client)
ClientPtr client;
{DummyProc(client,"SRepXGetFeedbackControl");}
SProcXAllowDeviceEvents(client)
ClientPtr client;
{DummyProc(client,"SProcXAllowDeviceEvents");}
ProcXSetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXSetDeviceButtonMapping");}
ProcXGetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXGetDeviceButtonMapping");}
ProcXChangeDeviceKeyMapping(client)
ClientPtr client;
{DummyProc(client,"ProcXChangeDeviceKeyMapping");}
ProcXUngrabDeviceKey(client)
ClientPtr client;
{DummyProc(client,"ProcXUngrabDeviceKey");}
SRepXSetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"SRepXSetDeviceButtonMapping");}
SRepXGetDeviceButtonMapping(client)
ClientPtr client;
{DummyProc(client,"SRepXGetDeviceButtonMapping");}
SProcXGetDeviceMotionEvents(client)
ClientPtr client;
{DummyProc(client,"SProcXGetDeviceMotionEvents");}
ProcXGetDeviceDontPropagateList(client)
ClientPtr client;
{DummyProc(client,"ProcXGetDeviceDontPropagateList");}

SetKeySymsMap()		{DummyFcn("SetKeySymsMap");}
GetSpriteWindow()	{DummyFcn("GetSpriteWindow");}
DeliverFocusedEvent()	{DummyFcn("DeliverFocusedEvent");}
DeliverGrabbedEvent()	{DummyFcn("DeliverGrabbedEvent");}
BadDeviceMap()		{DummyFcn("BadDeviceMap");}
IsParent()		{DummyFcn("IsParent");}
CheckDeviceGrabs()	{DummyFcn("CheckDeviceGrabs");}
NoticeEventTime()	{DummyFcn("NoticeEventTime");}
AllModifierKeysAreUp()	{DummyFcn("AllModifierKeysAreUp");}
#ifdef notdef
AddPassiveGrabToList()	{DummyFcn("AddPassiveGrabToList");}
#endif
DoFocusEvents()		{DummyFcn("DoFocusEvents");}
GetCurrentRootWindow()	{DummyFcn("GetCurrentRootWindow");}
CreateGrab()		{DummyFcn("CreateGrab");}
LegalModifier()		{DummyFcn("LegalModifier");}
DeliverEventsToWindow()	{DummyFcn("DeliverEventsToWindow");}
ComputeFreezes()	{DummyFcn("ComputeFreezes");}
BitIsOn()		{DummyFcn("BitIsOn");}
Render_Shape()		{DummyFcn("Render_Shape");}

#endif /* XINPUT */

