#ifndef	_XOL_OL_COLOR_H
#define	_XOL_OL_COLOR_H

#pragma	ident	"@(#)ol_color.h	1.2	92/01/24 include/Xol SMI"	/* OLIT	*/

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


#include <X11/Xlib.h>


#ifdef	__cplusplus
extern "C" {
#endif


extern void		olgx_calculate_3Dcolors(XColor* fg, XColor* bg1,
	XColor* bg2, XColor* bg3, XColor* white);


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_OL_COLOR_H */
