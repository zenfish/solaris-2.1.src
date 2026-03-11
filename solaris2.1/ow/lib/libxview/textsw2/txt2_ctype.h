#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_ctype.h 1.10 92/01/17";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_ctype.c	-- character types and tests. this is used for testing the
 * characters for classification or specification.
 * 
 * Jim Becker	11/21/89	Sun Microsystems, Inc.
 */

#ifndef xview_text_ctype_defined
#define xview_text_ctype_defined

#include <ctype.h>

/* real names for the characters that we find (what a concept!) */
#define	TControl( cc )	(cc & 037)
#define	TEscape		0x1B
#define	TDelete		0x7F
#define	TNull		'\0'
#define	TFormfeed	'\f'
#define	TNewline	'\n'
#define	TCarriageRet	'\r'
#define	TTab		'\t'
#define	TTabFiller	0x13	/* this is vertical tab char */
#define	TBell		TControl('G')
#define	TBackSpace	TControl('H')
#define	TFirstFunc 	224
#define TLastFunc	232
#define	TDelChar(cc)	(cc == TDelete)
#define	TTabChar(cc)	(cc == TTab || cc == TTabFiller)
#define	TEndOfLine(cc)	(cc == TNewline || cc == TCarriageRet)
#define	TNormal(cc)	(isprint((u_char) cc) || \
			 TEndOfLine(cc) || cc==TTab || TDelChar(cc))

#endif	/* xview_text_ctype_defined */
