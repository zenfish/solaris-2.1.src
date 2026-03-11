/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ListOfDpMgr.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/ListOfDpMgr.h"

XglListOfDpMgr::~XglListOfDpMgr()
{
    register DpMgrInfo*	to_del;
    
    while (mgrList != NULL) {
	to_del = mgrList;
	mgrList = mgrList->next;
	delete(to_del);
    }
}

XglDpMgr*
XglListOfDpMgr::getDpMgr(int fildes)
{
    struct stat		buf;

    if (fstat(fildes, &buf) == 0) {
	register DpMgrInfo*	node;

	node = mgrList;
	while (node != NULL) {
	    if (node->rdev == buf.st_rdev) 
		return node->dpMgr;
	    else
		node = node->next;
	}
	return NULL;
    }
    else {
	// TODO Error
	fprintf(stderr, "fstat<1> failed!\n");
    }

    return NULL;
}



void
XglListOfDpMgr::addDpMgr(int fildes, XglDpMgr* mgr)
{
    struct stat		buf;

    if (fstat(fildes, &buf) == 0) {
	mgrList = new DpMgrInfo(mgrList, buf.st_rdev, mgr);
    }
    else {
	// TODO Error
	fprintf(stderr, "fstat<2> failed!\n");
    }
}
