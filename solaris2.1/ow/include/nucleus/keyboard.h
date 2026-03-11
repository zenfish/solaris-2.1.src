#ifndef _NUCLEUS_KEYBOARD_H
#define _NUCLEUS_KEYBOARD_H

#ident "@(#)keyboard.h	1.1 91/06/26 NUCLEUS SMI"

/*
 * Copyright (c) 1988-1991 by Sun Microsystems, Inc.
 */

#define KEYBOARD_CLICKFLAG              0x01
#define KEYBOARD_LEDSFLAG               0x02
#define KEYBOARD_ALLFLAGS               (KEYBOARD_CLICKFLAG | KEYBOARD_LEDSFLAG)
#define POINTER_ALLFLAGS                0

#define LOCK_KEY_LOCKED_DOWN            2
#define KEYCODE_ADJUST                  7

#define ESCAPE_SEQUENCE_MAX		5
#define ESCAPE_FLAG         		ESCAPE_SEQUENCE_MAX

#endif /* _NUCLEUS_KEYBOARD_H */
