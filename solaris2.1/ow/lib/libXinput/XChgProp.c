#ifndef lint
static char sccsid[] = "@(#)XChgProp.c 1.1 90/07/31";
#endif
/* $XConsortium: XChgProp.c,v 1.3 89/09/25 16:20:01 gms Exp $ */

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
 * XChangeDeviceDontPropagateList - Get the dont_propagate_list for a
 * window.
 *
 */

#include <Xinput/XI.h>
#include <Xinput/XIproto.h>
#include <X11/Xlibint.h>
#include <Xinput/XInput.h>

extern int	IReqCode;

int
XChangeDeviceDontPropagateList (dpy, window, count, events, mode)
    register Display 	*dpy;
    Window 		window;
    int 		count;
    XEventClass		*events;
    int 		mode;
    {       
    int			rlen;
    xChangeDeviceDontPropagateListReq 	*req;

    LockDisplay (dpy);
    if (CheckExtInit(dpy, XInput_Initial_Release) == -1)
	return (NoSuchExtension);

    GetReq(ChangeDeviceDontPropagateList,req);		
    req->reqType = IReqCode;
    req->ReqType = X_ChangeDeviceDontPropagateList;
    req->window = window;
    req->count = count;
    req->mode = mode;
    req->length += count;

    /* note: Data is a macro that uses its arguments multiple
       times, so "nvalues" is changed in a separate assignment
       statement */

    count <<= 2;
    Data (dpy, (char *) events, count);

    UnlockDisplay(dpy);
    SyncHandle();
    return (Success);
    }

