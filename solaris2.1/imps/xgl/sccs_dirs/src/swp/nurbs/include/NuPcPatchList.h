/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIECEPATCHLIST_H
#define _XGLI_PIECEPATCHLIST_H

#ident	"@(#)NuPcPatchList.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuPcPatchList.h	1.2	92/05/12 SMI"
//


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

#include "NuPcPatch.h"
#include "ItemList.h"

class XglNuPcPatchList: public XglItemList {

 public:

     ITEMLIST_MEMBERS (XglNuPcPatchList, XglNuPcPatch)

#ifdef XGL_DBG_NURBS
     /* Write out to file */
     void sof_write (ofstream& outfile, int trim);
#endif

};


#endif  /* _XGLI_PIECEPATCHLIST_H */
