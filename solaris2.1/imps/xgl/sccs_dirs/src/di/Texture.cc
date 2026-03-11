/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Texture.h"

XglTexture::XglTexture(XglSysState* sys_state):XglObject(sys_state)
{
    TRACE("XglTexture::XglTexture");
}


XglTexture::~XglTexture()
{
    TRACE("XglTexture::~XglTexture");
}
