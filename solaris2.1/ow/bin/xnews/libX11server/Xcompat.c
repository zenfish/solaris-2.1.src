#ident "@(#)Xcompat.c	24.2 91/07/06 LIBX11SERVER SMI"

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
 * X11 stubs.
 * Access routines to X11 structures that are not hidden in the Sample server
 * implementation, but which cannot be declared in modules that dereference 
 * NeWS structures due to name conflicts in the include files.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <fcntl.h>
#include <stdio.h>

#define NEED_EVENTS
#define NEED_REPLIES

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/windowstr.h>

#include <X11server/X11.h>
#include <X11server/dixstruct.h>


extern char whichByteIsFirst;

void
SetClientSwapped(client, xccp)
    ClientPtr client;
    xConnClientPrefix *xccp;
{
    if (xccp->byteOrder != whichByteIsFirst)
    {        
	SwapConnClientPrefix(xccp);
	client->swapped = TRUE;
    }
    else
        client->swapped = FALSE;
}

Mask
x_window_client_mask(pWin, client)
    REF pWin;			/* becomes WindowStuff */
    ClientPtr client;
{
    xev_handle_stuff *xevh;

    xevh = xcs_xevh(pWin);
    while (xevh && xevh->client != client)
	xevh = xevh->next;

    if (xevh)
	return xevh->eventMask;
    else
	return 0;
}

REF
get_nearest_X11_parent(cv)
    REF cv;
{
    extern RCANVAS GlobalRoot;
    REF tmp_cv;
    
    tmp_cv = cs_parent(cv);

    if (!cs_isglobalroot(tmp_cv))
	cv = tmp_cv;
	
    while (xcs_wid(cv) == 0) {
	tmp_cv = cs_parent(cv);
	if (!cs_isglobalroot(tmp_cv))
	   cv = tmp_cv;
	/* assert(!is_ref_zero(cv)); */
    }
    return cv;
}

REF
get_nearest_X11_window(cv)
    REF cv;
{
    while (xcs_wid(cv) == 0) {
	cv = cs_parent(cv);
	assert(!is_ref_zero(cv));
    }
    return cv;
}
