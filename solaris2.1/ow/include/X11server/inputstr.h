/*
 * @(#)inputstr.h 24.1 90/08/06
 */
/************************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

********************************************************/
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * inputstr.h - input structure 
 */

#ifndef INPUTSTRUCT_H
#define INPUTSTRUCT_H

#include <X11server/input.h>
#include <X11server/window.h>
#include <X11server/dixstruct.h>

/*
 * REMIND: this should be merged with xev_handle_stuff and all of the
 * 	xcs_* event mask macros should be cleaned up.
 */
typedef struct _OtherClients {
    OtherClientsPtr   next;
    ClientPtr         client;   /* which client is slecting on this window */
    XID               resource; /* id for putting into resource manager */
    Mask              mask;
} OtherClients;

#endif /* INPUTSTRUCT_H */
