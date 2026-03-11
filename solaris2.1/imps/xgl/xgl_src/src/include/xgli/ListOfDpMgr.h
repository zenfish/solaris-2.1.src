/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LISTOFDPMGR_H
#define _XGLI_LISTOFDPMGR_H

#pragma ident	"@(#)ListOfDpMgr.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>

class XglDpMgr;

class XglListOfDpMgr {
  private:
    class DpMgrInfo {
      public:
	dev_t		rdev;
	XglDpMgr*	dpMgr;
	DpMgrInfo*	next;

	DpMgrInfo(DpMgrInfo* n, dev_t rd, XglDpMgr* dm)
	    {next = n; rdev = rd; dpMgr = dm;}
    };

    DpMgrInfo*		mgrList;
	
  public:
    XglListOfDpMgr() {mgrList = NULL;}
    ~XglListOfDpMgr();

    XglDpMgr*	getDpMgr(int fildes);
    void	addDpMgr(int fildes, XglDpMgr* mgr);

};

#endif  /* _XGLI_LISTOFDPMGR_H */
