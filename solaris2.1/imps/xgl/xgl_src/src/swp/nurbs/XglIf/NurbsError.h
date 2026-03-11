/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSERROR_H
#define _XGLI_NURBSERROR_H

#pragma ident	"@(#)NurbsError.h	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "NuError.h"

class XglSwpNurbsErr : public XglNuError {

 public:
    XglSwpNurbsErr();
    ~XglSwpNurbsErr();

    virtual void init_tessellation ();

    virtual void error (Xgl_nu_error_enum,
                          // Index into table of message strings
                       char*,        // Internal function name
                       char*,     // Internal messages
                       char*,
                       char*,
                       char*);

    virtual void recover (Xgl_nu_warning_enum);
    
    virtual void panic (Xgl_nu_panic_enum,
                       // Index into table of external messages
                       char*,        // Internal function name
                       char*,     // Internal messages
                       char*,
                       char*,
                       char*);

    inline void setErrorDetection(Xgl_boolean);

    XglSysState* sysState;
};

inline void XglSwpNurbsErr::setErrorDetection(Xgl_boolean error_detection) 
{
  set_do_check(error_detection) ;
}

#endif  /* _XGLI_NURBSERROR_H */
