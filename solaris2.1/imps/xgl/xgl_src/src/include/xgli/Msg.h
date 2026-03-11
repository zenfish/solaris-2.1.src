/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_MSG_H
#define _XGLI_MSG_H

#pragma ident	"@(#)Msg.h	1.7	92/10/23 SMI"

#include <xgl/xgl.h>

//
// The XglMsg structure is intended to hold whatever
// information a message sending object wants a message
// receiving object to be aware of
//

// This is the standard message sent.
// As needed, we will add messages specific to objects changes.
#define XGLI_MSG_STANDARD      0

struct XglMsg {
    Xgl_usgn32  flag; // placeholder
};

#endif  /* _XGLI_MSG_H */
