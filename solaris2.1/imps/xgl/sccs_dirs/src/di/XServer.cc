/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)XServer.cc	1.5	92/10/23 SMI"

#include "xgli/XServer.h"


// C API wrapper for XglXServer::init()

Xgl_boolean XglXServer::xServerMode = FALSE;
int (* XglXServer::fpGetWinDepth)(Window);

extern "C" void xgl_xserver_init(int (*fp)(Window))
{
    XglXServer::init(fp);
}
