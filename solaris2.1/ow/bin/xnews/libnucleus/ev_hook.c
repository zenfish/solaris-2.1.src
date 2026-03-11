#ident "@(#)ev_hook.c	24.6 91/07/07 LIBNUCLEUS SMI"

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

#include	<NeWS/PostScript.h>
#include	<NeWS/input.h>
#include	<cscript/cs_cmap.h>
#include	<nucleus/canvas.h>
#include	<X11/X.h>
#include	<X11/Xproto.h>

/*
 * event call back procs.  called from cscript routines for event
 * generation.
 */

extern struct object	colormap_keyword;

void
enqueueColormapEvent(cvent, mid, new, state)
	XNCANVAS	cvent;
	Colormap	mid;
	int		new, state;
{
	REF		evt;
	register struct corpus	*ev;
	REF cv;
	int m;

	assert(cvent->type == xn_canvas_type);
	assign_ref(cv, cvent);
	evt = pnew(NO_POOL, event_type, 0);
	if ((ev = corpus_of(evt)) == 0)
		return;
        ev->corpus.event.name = colormap_keyword;
	set_object_from_ref(&ev->corpus.event.canvas, cv);
	incref(cv);

	/* Action: colormap id */
	set_integer_object(&ev->corpus.event.action, mid);
	/* ClientData: bitmask */
	m = 0x0;
	if (state == ColormapInstalled) {
	    m |= 0x1;
	}
	if (new) {
	    m |= 0x2;
	}
	set_integer_object(&ev->corpus.event.client_data, m);

	ev->corpus.event.time = lastEventTime;
	enqueueX11Event(evt, FALSE);
}
