#ident "@(#)xi_xclosedev.c	24.6 91/07/06 LIBXEXTENT HP/MIT"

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
/* $XConsortium: xclosedev.c,v 1.6 89/10/12 12:16:51 gms Exp $ */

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
 * Extension function to close an extension input device.
 *
 */

#define	 NEED_EVENTS
#define	 NEED_REPLIES
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/input.h>
#include <X11server/inputstr.h>
#include <X11server/windowstr.h>
#include <X11server/scrnintstr.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>

#include <cscript/cs_screene.h>

#ifdef MULTI
extern DisplayInfo  displayInfo;
#else
extern ScreenInfo  screenInfo;
#endif
extern	REF WindowTable[];
extern	int 		IReqCode;
extern	int 		BadDevice;
extern	void		(* ReplySwapVector[256]) ();
DeviceIntPtr		LookupDeviceIntRec();

/***********************************************************************
 *
 * This procedure closes an input device.
 *
 */

int
SProcXCloseDevice(client)
    register ClientPtr client;
    {
    register char n;

    REQUEST(xCloseDeviceReq);
    swaps(&stuff->length, n);
    return(ProcXCloseDevice(client));
    }

/***********************************************************************
 *
 * This procedure closes an input device.
 *
 */

int
ProcXCloseDevice(client)
    register ClientPtr client;
    {
    extern		CloseInputDevice();
    int			i;
    REF			ref_p1;
    XNCANVAS		pWin;
    DeviceIntPtr 	d;

    REQUEST(xCloseDeviceReq);
    REQUEST_SIZE_MATCH(xCloseDeviceReq);

    d = LookupDeviceIntRec (stuff->deviceid);
    if (d == NULL)
	{
	SendErrorToClient(client, IReqCode, X_CloseDevice, 0, BadDevice);
        return Success;
	}

    /* if (d->grab && SameClient(d->grab->client, client)) */
    if (d->grab && (d->grab->client ==  client))
	(*d->DeactivateGrab)(d);		       /* release active grab */

    /* Remove event selections from all windows for events from this device 
       and selected by this client.
       Delete passive grabs from all windows for this device.	   */

    for (i=0; i<displayInfo.numScreens; i++)
	{
	pWin = xncv_ref(WindowTable[i]);
        DeleteDeviceEvents (d, pWin, client);
	ref_p1 = cs_topchild(pWin);
	DeleteEventsFromChildren (d, xncv_ref(ref_p1), client);
	}

    CloseInputDevice (d, client);
    return Success;
    }

/***********************************************************************
 *
 * Walk througth the window tree, deleting event selections for this client
 * from this device from all windows.
 *
 */

DeleteEventsFromChildren(dev, p1, client)
    DeviceIntPtr	dev;
    XNCANVAS		p1;
    ClientPtr		client;
    {
    XNCANVAS p2;

    while (p1)
        {
        p2 = xncv_ref(cs_topchild(p1));
	DeleteDeviceEvents (dev, p1, client);
	DeleteEventsFromChildren(dev, p2, client);
	p1 = xncv_ref(cs_next(p1));
        }
    }

/***********************************************************************
 *
 * Clear out event selections and passive grabs from a window for the
 * specified device.
 *
 */

DeleteDeviceEvents (dev, pWin, client)
    DeviceIntPtr	dev;
    XNCANVAS		pWin;
    ClientPtr		client;
    {
    InputClientsPtr	others;
    OtherInputMasks	*pOthers;
    GrabPtr		grab;


    if (!cv_xstuff(pWin))	
    if (pOthers=wOtherInputMasks(pWin))
	for (others=pOthers->inputClients; others; 
	    others = others->next)
	    if (others == (InputClientsPtr) client)
		others->mask[dev->id] = NoEventMask;

	/* wait until grab is further along to do this
    for (grab = wPassiveGrabs(pWin); grab; grab=grab->next)
	if ((grab->device == dev) &&
	    (client->clientAsMask == CLIENT_BITS(grab->resource)))
		FreeResource (grab->resource, RT_NONE);
		*/
    }

#endif /* XINPUT */
