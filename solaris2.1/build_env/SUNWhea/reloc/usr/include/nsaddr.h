/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _NSADDR_H
#define	_NSADDR_H

#pragma ident	"@(#)nsaddr.h	1.7	92/07/14 SMI"	/* SVr4.0 1.10	*/

#include <sys/tiuser.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 *	stoa - convert string to address
 *	atos - convert address to string
 *	header file
 */

#define	OCT	0	/* octal type */
#define	HEX	1	/* hexadecimal type */
#define	RAW	2	/* string type */
#define	KEEP	8	/* keep protocol field	*/

struct address {
	char		*protocol;
	struct netbuf	addbuf;
};

#ifdef	__STDC__
struct netbuf	*stoa(char *, struct netbuf *);
char		*atos(char *, struct netbuf *, int);
struct address	*astoa(char *, struct address *);
char		*aatos(char *, struct address *, int);
#else
struct netbuf	*stoa();
char		*atos();
struct address	*astoa();
char		*aatos();
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _NSADDR_H */
