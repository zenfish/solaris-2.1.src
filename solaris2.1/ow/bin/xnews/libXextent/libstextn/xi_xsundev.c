#ident "@(#)xi_xsundev.c	24.5 91/11/15 LIBXEXTENT HP/MIT"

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

/* $XConsortium: xstubs.c,v 1.0 89/10/12 12:22:10 gms Exp $ */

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

#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <Xinput/XI.h>
#include <Xinput/XIproto.h>




/***********************************************************************
 *
 * This procedure does the implementation-dependent portion of the work
 * needed to change the keyboard device.
 *
 */

ChangeKeyboardDevice (old_dev, new_dev)
    DeviceIntPtr	old_dev;
    DeviceIntPtr	new_dev;
    {
    }


/***********************************************************************
 *
 * This procedure does the implementation-dependent portion of the work
 * needed to change the pointer device.
 *
 */

ChangePointerDevice (old_dev, new_dev)
    DeviceIntPtr	old_dev;
    DeviceIntPtr	new_dev;
    {
    }

/***********************************************************************
 *
 * Take care of implementation-dependent details of closing a device.
 * Some implementations may actually close the device, others may just
 * remove this clients interest in that device.
 *
 */

CloseInputDevice (d, client)
    DeviceIntPtr d;
    ClientPtr client;
    {
    }

/***********************************************************************
 *
 * This procedure should be used by implementations that do not initialize
 * all input devices at server startup (All non-core devices).  
 * It should do device-dependent initialization for any devices not 
 * previously initialized, and call AddInputDevice for each of those devices so
 * that a DeviceIntRec will be  created for them.
 *
 */
static int		notFirstTime=0;
void
AddOtherInputDevices ()
{
  DeviceIntPtr 			dev, d;
  extern struct dialsPrivate 	sysDials;
  extern InputInfo		inputInfo;	/* List of all devics */
  int 				lpAtom, knobAtom;
  int 				lpAdded, knobAdded;

  knobAtom = MakeAtom("KNOB_BOX", strlen("KNOB_BOX"), 1);
  lpAtom = MakeAtom("LIGHTPEN", strlen("LIGHTPEN"), 1);
  for (knobAdded=0, lpAdded=0, d=inputInfo.devices; d; d=d->next) {
    if (d->type == knobAtom) {
      dev = d;
      knobAdded = 1;
    } else
    if (d->type == lpAtom) {
      dev = d;
      lpAdded = 1;
    }
  }
  for (d=inputInfo.off_devices; d; d=d->next) {
    if (d->type == knobAtom) {
      dev = d;
      knobAdded = 1;
    } else
    if (d->type == lpAtom) {
      dev = d;
      lpAdded = 1;
    }
  }
  if (!knobAdded) {
    dev = (DeviceIntPtr) AddInputDevice(NULL, TRUE);
    RegisterOtherDevice(dev);
    dev->name = "sundials";
    dev->type = knobAtom;
    dev->inited = (InitSunDials(dev) == Success);
  }
#ifndef SYSV
  if (!lpAdded) {
    dev = (DeviceIntPtr) AddInputDevice(NULL, TRUE);
    RegisterOtherDevice(dev);
    dev->name = "lightpen";
    dev->type = lpAtom;
    dev->inited = (InitLightpen(dev) == Success);
  }
#endif SYSV
}

/***********************************************************************
 *
 * Implementation-dependent routine to open an input device.
 * If the physical device is not already open, do it here.
 *
 */

void
OpenInputDevice (dev, client, status)
     DeviceIntPtr dev;
     ClientPtr client;
     int *status;
{
}
