/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DBGOBJECT_H
#define _XGLI_DBGOBJECT_H

#pragma ident	"@(#)DbgObject.h	1.13	92/10/23 SMI"

#include <xgl/xgl.h>


#ifdef XGL_DBG

#include <stdlib.h>

//
// DEBUG CODE
//
#include <stdio.h>
extern FILE* xgli_err;

inline void 
Xgli_trace(const char* string) { 
    if (!getenv("XGL_TRACE_OFF"))
        fprintf (xgli_err, "%s\n", string); 
}

#define TRACE(string)   Xgli_trace(string)

#else

#define TRACE(string)

#endif

class XglDbgObject {

protected:
    // Note: We don't see a need for this for now
/*
    XglDbgObject() { objId = objCount; objCount++; }

private:
    static int objCount;
    int        objId;
*/
};

#endif  /* _XGLI_DBGOBJECT_H */
