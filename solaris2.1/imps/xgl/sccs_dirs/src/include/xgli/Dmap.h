/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DMAP_H
#define _XGLI_DMAP_H

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Object.h"


class XglDataMap : public XglObject {
public:


    virtual void receive(XglObject*, const XglMsg&);

protected:
    XglDataMap(XglSysState*);
    virtual ~XglDataMap();

  //
  // Cached Data
  //
   
};

#endif  /* _XGLI_DMAP_H */
