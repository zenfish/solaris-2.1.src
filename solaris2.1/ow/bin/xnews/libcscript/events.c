#ident "@(#)events.c	24.4 91/07/06 LIBCSCRIPT SMI"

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

#include <cscript/cs_canvas.h>
#include "cv_common.h"

void oldEnqueueColormapEvent() { return; }
/* ARGSUSED */
void oldEnqueueDamageEvent(/*cv*/) { return; }
/* ARGSUSED */
void oldEnqueueUnmapEvent(/*cv, fromConfigure, indirect*/) { return; }
/* ARGSUSED */
void oldEnqueueGravityEvent(/*cv*/) { return; }
/* ARGSUSED */
void oldEnqueueVisibilityEvent(/*cv, visibility*/) { return; }
/* ARGSUSED */
void oldDeleteWindowFromAnyEvents(/*cvref, freeResources*/) { return; }


void (*cv_enqueueDamageEvent) () = oldEnqueueDamageEvent;

void (*cv_enqueueUnmapEvent) () = oldEnqueueUnmapEvent;

void (*cv_enqueueGravityEvent) () = oldEnqueueGravityEvent;

void (*cv_enqueueVisibilityEvent) () = oldEnqueueVisibilityEvent;

void (*cv_enqueueColormapEvent) () = oldEnqueueColormapEvent;

void (*cv_DeleteWindowFromAnyEvents) () = oldDeleteWindowFromAnyEvents;

void
cs_initEvents(nqDamEvent, nqUnmapEvent, nqGravEvent, nqVisEvent, nqCmapEvent,
    nqDelWinAnyEvent)
    void (*nqDamEvent)();
    void (*nqUnmapEvent)();
    void (*nqGravEvent)();
    void (*nqVisEvent)();
    void (*nqCmapEvent)();
    void (*nqDelWinAnyEvent)();
{
    cv_enqueueDamageEvent = nqDamEvent;
    cv_enqueueUnmapEvent = nqUnmapEvent;
    cv_enqueueGravityEvent = nqGravEvent;
    cv_enqueueVisibilityEvent = nqVisEvent;
    cv_enqueueColormapEvent = nqCmapEvent;
    cv_DeleteWindowFromAnyEvents = nqDelWinAnyEvent;
}

