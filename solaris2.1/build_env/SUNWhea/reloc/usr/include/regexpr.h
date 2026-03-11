/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _REGEXPR_H
#define	_REGEXPR_H

#pragma ident	"@(#)regexpr.h	1.6	92/07/14 SMI"	/* SVr4.0 1.1.3.1 */

#ifdef	__cplusplus
extern "C" {
#endif

#define	NBRA 9
extern char	*braslist[NBRA];
extern char	*braelist[NBRA];
extern int nbra, regerrno, reglength;
extern char *loc1, *loc2, *locs;
#ifdef	__STDC__
extern int step(const char *string, const char *expbuf);
extern int advance(const char *string, const char *expbuf);
extern char *compile(const char *instring, char *expbuf, char *endbuf);
#else
extern int step();
extern int advance();
extern char *compile();
#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _REGEXPR_H */
