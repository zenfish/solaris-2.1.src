/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTVLIST_H
#define _XGLI_NUTVLIST_H

#pragma ident	"@(#)NuTVList.h	1.5	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVList.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Dec 13 11:44:22 1992 by Srikanth Subramaniam
 * Last Modified: Thu Jan 30 09:42:02 1992 by Srikanth Subramaniam
 *
 * A List of traversal Vregions. It is a sorted item list
 *
 ************************************************************************/


// Includes

#include "NuTVregion.h"
#include "SortItemList.h"

SORTITEMLIST (XglNuTVList, XglNuTVregion,);

#endif  /* _XGLI_NUTVLIST_H */
