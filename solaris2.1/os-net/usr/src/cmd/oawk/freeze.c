/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)freeze.c	1.4	92/07/14 SMI"

#include "euc.h"
#include "widec.h"
#include "stdio.h"

freeze(s) char *s;
{	int fd;
	unsigned int *len;
	len = (unsigned int *)sbrk(0);
	if ((fd = creat(toeuccode(s), 0666)) < 0) {
		perror(s);
		return (1);
	}
	write(fd, &len, sizeof (len));
	write(fd, (char *)0, len);
	close(fd);
	return (0);
}


thaw(s) wchar_t *s;
{	int fd;
	unsigned int *len;
	if (*s == 0) {
		fprintf(stderr, (char *)  gettext("empty restore file\n"));
		return (1);
	}
	if ((fd = open(toeuccode(s), 0)) < 0) {
		perror((char *) toeuccode(s));
		return (1);
	}
	read(fd, &len, sizeof (len));
	(void) brk(len);
	read(fd, (char *)0, len);
	close(fd);
	return (0);
}
