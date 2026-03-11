#ifndef	_XOL_FCOLORSP_H
#define	_XOL_FCOLORSP_H

#pragma	ident	"@(#)FColorsP.h	3.4	92/01/29 include/Xol SMI"	/* flat:FColorsP.h 1.1	*/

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

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ifdef	__cplusplus
extern "C" {
#endif


#include <Xol/FColors.h>
#include <Xol/FExclusivP.h>
#include <Xol/FlatP.h>
#include <Xol/PrimitiveP.h>

#include <X11/CoreP.h>


/*
 * Class structure:
 */
typedef struct _FlatColorsClassPart {
	int                     unused;
}                       FlatColorsClassPart;

typedef struct _FlatColorsClassRec {
	CoreClassPart           core_class;
	PrimitiveClassPart      primitive_class;
	FlatClassPart           flat_class;
	FlatExclusivesClassPart exclusives_class;
	FlatColorsClassPart     colors_class;
}                       FlatColorsClassRec;

extern FlatColorsClassRec flatColorsClassRec;

/*
 * Item structure:
 */
typedef struct _FlatColorsItemPart {
	int                     unused;
}                       FlatColorsItemPart;

typedef struct _FlatColorsItemRec {
	FlatItemPart            flat;
	FlatExclusivesItemPart  exclusives;
	FlatColorsItemPart      colors;
}                       FlatColorsItemRec, *FlatColorsItem;

/*
 * Instance structure:
 */
typedef struct _FlatColorsPart {
	FlatColorsItemPart      item_part;
}                       FlatColorsPart;

typedef struct _FlatColorsRec {
	CorePart                core;
	PrimitivePart           primitive;
	FlatPart                flat;
	FlatExclusivesPart      exclusives;
	FlatColorsPart          colors;
}                       FlatColorsRec;


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_FCOLORSP_H */
