#ifndef	_XOL_TEXTWRAP_H
#define	_XOL_TEXTWRAP_H

#pragma	ident	"@(#)TextWrap.h	3.10	92/08/19 include/Xol SMI"	/* textedit:TextWrap.h 1.1 	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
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


#include <Xol/OpenLook.h>
#include <Xol/TextEditP.h>
#include <Xol/textbuff.h>

#include <X11/Intrinsic.h>


#ifdef	__cplusplus
extern "C" {
#endif


typedef int		(*_OlNonPrintableCharFunc)(int rc);

extern void		OlTextEditSetNonPrintableCharFunc(
	_OlNonPrintableCharFunc non_printable_char_func);

extern TextLocation	_FirstWrapLine(WrapTable* wrapTable);

extern TextLocation	_LastDisplayedWrapLine(WrapTable* wrapTable, int page);

extern TextLocation	_LastWrapLine(WrapTable* wrapTable);

extern int		_LineNumberOfWrapLocation(WrapTable* wrapTable, 
	TextLocation location);

extern int		_NumberOfWrapLines(WrapTable* wrapTable);

extern void		_UpdateWrapTable(TextEditWidget ctx, TextLine start, 
	TextLine end);

extern void		_BuildWrapTable(TextEditWidget ctx);

extern char* _GetNextWrappedLine(TextBuffer* textBuffer, WrapTable* wrapTable, 
	TextLocation* location);

extern TextLocation	_IncrementWrapLocation(WrapTable* wrapTable,
	TextLocation current, int n, TextLocation limit, int* reallines);

extern TextLocation	_MoveToWrapLocation(WrapTable* wrapTable,
	TextLocation current, TextLocation limit, int* reallines);

extern TextPosition	_PositionOfWrapLocation(TextBuffer* textBuffer,
	WrapTable* wrapTable, TextLocation location);

extern TextLocation	_LocationOfWrapLocation(WrapTable* wrapTable,
	TextLocation location);

extern TextLocation	_WrapLocationOfPosition(TextBuffer* textBuffer,
	WrapTable* wrapTable, TextPosition position);

extern TextLocation	_WrapLocationOfLocation(WrapTable* wrapTable,
	TextLocation location);

extern TextPosition	_WrapLineOffset(WrapTable* wrapTable,
	TextLocation location);

extern TextPosition	_WrapLineLength(TextBuffer* textBuffer,
	WrapTable* wrapTable, TextLocation location);

extern TextPosition	_WrapLineEnd(TextBuffer* textBuffer,
	WrapTable* wrapTable, TextLocation location);

extern void		_StringOffsetAndPosition(char* s, TextPosition start,
	TextPosition end, XFontStruct* fs, TabTable tabs, int minx, int* retx,
	TextPosition* reti);

extern int		_StringWidth(int x, char* s, TextPosition start, 
	TextPosition end, XFontStruct* fs, TabTable tabs);

extern int		_CharWidth(int ic, XFontStruct* fs,
	XCharStruct* per_char, int min, int max, int maxwidth);

extern int		_NextTabFrom(int x, XFontStruct* fs, TabTable tabs,
	int maxwidth);

extern void		_DrawWrapLine(int x, int startx, int maxx, char* p,
	TextPosition offset, TextPosition len, XFontStruct* fs, TabTable tabs,
	OlWrapMode mode, Display* dpy, Window win, GC normal, GC select, int y,
	int ascent, int fontht, TextPosition current, TextPosition start,
 	TextPosition end, Pixel bg, Pixel fg, int xoffset, 
	Boolean sensitive);

extern TextPosition	_WrapLine(int x, int maxx, char* p, TextPosition offset,
	XFontStruct* fs, TabTable tabs, OlWrapMode mode);

extern Boolean		_UpdateWrapTableAbove(TextEditWidget 	ctx,
					      Boolean		do_double);

extern Boolean		_UpdateWrapTableBelow(TextEditWidget	ctx,
					      Boolean		do_double);

extern TextLocation	_IncrementWrapLocByTextDelta(TextEditWidget	ctx,
						     TextLocation	current,
						     int *		text_delta,
						     int *		reallines,
						     Boolean		atleast_1line);

#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_TEXTWRAP_H */
