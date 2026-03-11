/*
 * @(#)input.h 24.5 91/06/21 
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc. 
 */

/*
 * input.h:  REMIND this file should be able to be torched later...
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
#ifndef INPUT_H
#define INPUT_H

#include <X11server/misc.h>

#define DEVICE_INIT	0
#define DEVICE_ON	1
#define DEVICE_OFF	2
#define DEVICE_CLOSE	3


#define LED_PROP_NAME		   "_SUN_LED_MAP"

#define MAP_LENGTH	256

#define DOWN_LENGTH	32	/* 256/8 => number of bytes to hold 256 bits */
#define KEYCODEMAPSIZE	32	/* 256/8 => number of bytes to hold 256 bits */

#define MAXLEDS		32

#define MINKEYCODE	8
#define MAXKEYCODE	255
#define MAXKEYCODES	(256 - 8)	/* 8 reserved for mouse/locator */

#define MAXMODIFIERS	8
#define MAXMAPWIDTH	(1 << MAXMODIFIERS)
#define MAXMAPLENGTH	256

#define LOCK_KEY_DOWN   0
#define LOCK_KEY_UP     1
#define MAX_LOCK_KEYS   8
 
typedef struct lock_keys_struct {
    int      keycode;
    int      state;
    int      led_mask;
} LOCK_KEY;
 
typedef unsigned long Leds;

typedef int (*DeviceProc)();
typedef void (*ProcessInputProc)();

typedef struct _DeviceRec {
    pointer	devicePrivate;
    ProcessInputProc processInputProc;
    Bool	on;			/* used by DDX to keep state */
} DeviceRec, *DevicePtr;

typedef struct {
	int		count;
	DevicePtr	*devices;
} DevicesDescriptor;

typedef struct {
    int			click, bell, bell_pitch, bell_duration;
    Bool		autoRepeat;
    unsigned char	autoRepeats[32];
    Leds		leds;
} KeybdCtrl;

typedef struct {
    KeySym  *map;
    KeyCode minKeyCode,
	    maxKeyCode;
    int     mapWidth;
} KeySymsRec, *KeySymsPtr;

typedef struct {
    int		num, den, threshold;
} PtrCtrl;

extern KeybdCtrl	defaultKeyboardControl;
extern PtrCtrl		defaultPointerControl;

extern int DeliverEvents(/* CANVAS, xEvent*, int, CANVAS */);
extern int MaybeDeliverEventsToClient(/*
	CANVAS, xEvent *, int, Mask, ClientPtr */);


extern void WriteEventsToClient();
extern int EventSelectForWindow();
extern int EventSuppressForWindow();

/*
 * X Interest structure
 */
typedef struct _x_interest {
    ENTITY_FIELDS
    MatchMask nameMask;
    MatchMask actionMask;
    REF next;
    struct execution_environment *process;
    fract priority;
    unsigned is_exclusive:1;
    unsigned sync:1;
    unsigned suppress:1;
    unsigned pad:29;
} XInterest;

#endif /* INPUT_H */
