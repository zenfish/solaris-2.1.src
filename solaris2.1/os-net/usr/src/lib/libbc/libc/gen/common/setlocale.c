/*	Copyright (c) 1984 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#if	!defined(lint) && defined(SCCSIDS)
static  char *sccsid = "@(#)setlocale.c 1.19 90/03/30 SMI";
#endif

#include <locale.h>


#define	S5LC_CTYPE	0
#define	S5LC_NUMERIC	1
#define	S5LC_TIME	2
#define	S5LC_COLLATE	3
#define	S5LC_MONETARY	4
#define	S5LC_MESSAGES	5
#define	S5LC_ALL	6

static int category_map[MAXLOCALE] = {S5LC_ALL, S5LC_CTYPE, S5LC_NUMERIC,
				      S5LC_TIME, S5LC_MONETARY, -1,
				      S5LC_COLLATE, S5LC_MESSAGES};
char *
setlocale(category, locale)
	int category;
	char *locale;
{
	return (_setlocale(category_map[category], locale));
}
