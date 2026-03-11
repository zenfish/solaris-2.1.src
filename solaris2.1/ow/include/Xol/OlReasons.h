#ifndef	_XOL_OLREASONS_H
#define	_XOL_OLREASONS_H

#pragma	ident	"@(#)OlReasons.h	1.5	92/06/11 include/Xol SMI"	/* OLIT	*/

/*
 *	Copyright (C) 1986,1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/****************************
 *
 * OpenLook Callback reasons
 *
 ****************************/


#ifdef	__cplusplus
extern "C" {
#endif


#define	OL_REASON_NONE			0
#define	OL_REASON_EXPOSE		1
#define	OL_REASON_GRAPHICS_EXPOSE	2
#define	OL_REASON_RESIZE		3
#define	OL_REASON_DND_PREVIEW		4
#define	OL_REASON_DND_TRIGGER		5
#define	OL_REASON_DND_OWNSELECTION	6
#define	OL_REASON_DND_ANIMATE		7
#define	OL_REASON_NO_EXPOSE		8


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_OLREASONS_H */
