/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUPCPATCHLIST_H
#define _XGLI_NUPCPATCHLIST_H

#pragma ident	"@(#)NuPcPatchList.h	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPcPatchList.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Jun 12 16:14:58 1992 by Srikanth Subramaniam
 * Last Modified: Tue Oct  1 08:42:09 1992 by Srikanth Subramaniam
 *
 *
 * Defines a list of PiecePatches
 *
 ************************************************************************/

#include "NuSurfGcache.h"
#include "ItemList.h"

class XglNuPcPatchList: public XglItemList {

 public:
     
     ITEMLIST_MEMBERS (XglNuPcPatchList, XglNuSurfGcache)

#ifdef XGL_DBG_NURBS
     /* Write out to file */
     void sof_write (ofstream& outfile, int trim);
#endif

};


#endif  /* _XGLI_NUPCPATCHLIST_H */
