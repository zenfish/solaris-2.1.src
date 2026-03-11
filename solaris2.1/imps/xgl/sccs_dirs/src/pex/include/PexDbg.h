/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PEXDBG_H
#define _XGLI_PEXDBG_H

#pragma ident  "@(#)PexDbg.h 1.5     92/10/23 SMI"

#include <xgl/xgl.h>


#ifdef XGL_DBG

#include <stdlib.h>

//
// DEBUG CODE
//
#include <stdio.h>
extern FILE* xgli_err;
// static char pex_trace_buffer[200]; 

inline void 
Xgli_pex_trace(const char* string) { 
    if (!getenv("XGL_PEX_TRACE_OFF"))
        fprintf (xgli_err, "%s\n", string); 
}

#define PEX_TRACE(string)   Xgli_pex_trace(string)

#define PEX_FLUSH(dpy)	    XFlush(dpy)

#else

#define PEX_TRACE(string)
#define PEX_FLUSH(dpy)

#endif

#endif  /* _XGLI_PEXDBG_H */
