#ifndef	_XOL_COLORCHIP_H
#define	_XOL_COLORCHIP_H

#pragma	ident	"@(#)ColorChip.h	3.6 92/01/29 include/Xol SMI"	/* flat:ColorChip.h 1.1 	*/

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


#include <Xol/Olg.h>
#include <Xol/OpenLook.h>

#include <X11/Intrinsic.h>


#ifdef	__cplusplus
extern "C" {
#endif


/*
 * Special types:
 */
typedef struct _OlColorChipLabel {
	Pixel			pixel;
	Boolean			insensitive;
}			_OlColorChipLabel;


/*
 * External routines:
 */
extern void		_OlCreateColorChip(Widget w);
extern void		_OlDestroyColorChip(Widget w);

extern void		_OlDrawColorChip(Screen* screen, Window window,
	OlgAttrs* attrs, Position x, Position y, Dimension width,
	Dimension height, XtPointer label);


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_COLORCHIP_H */
