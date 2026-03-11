/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)gettext.c	1.2	92/07/14 SMI"       

/*******************************************************************

		PROPRIETARY NOTICE (Combined)

This source code is unpublished proprietary information
constituting, or derived under license from AT&T's UNIX(r) System V.
In addition, portions of such source code were derived from Berkeley
4.3 BSD under license from the Regents of the University of
California.



		Copyright Notice 

Notice of copyright on this source code product does not indicate 
publication.

	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
	          All rights reserved.
********************************************************************/ 

#include <stdio.h>
#include <locale.h>

/*
 * TEXTDOMAIN should be defined in Makefile
 * in case it isn't, define it here
 */
#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif

main(argc, argv)	/* shell script equivalent of gettext(3) */
int argc;
char *argv[];
{
	char *domain, *domainpath, *msgid;
	char *getenv(), *textdomain(), *gettext();
	static char *expand_metas();

	(void) setlocale(LC_ALL, "");
	(void) textdomain(TEXT_DOMAIN);
	if (argc == 1) {
		fprintf(stderr, gettext("Usage: gettext [domain] \"msgid\"\n"));
		exit(-1);
	}
	argv++;
	if (argc == 3)	/* arg1 overrides env */
		domain = *argv++;
	else if ((domain = getenv("TEXTDOMAIN")) == NULL) {
		/*
		 * Just print the argument given.
		 */
		printf (expand_metas(*argv));
		exit (1);
	}
	if ((domainpath = getenv("TEXTDOMAINDIR")) != NULL)
		bindtextdomain(domain, domainpath);
	msgid = expand_metas(*argv);
	printf("%s", dgettext(domain, msgid));
	exit(*domain == NULL);
}

static
char *expand_metas(in)	/* walk thru string interpreting \n etc. */
register char *in;
{
	register char *out, *cp;
	char *malloc();

	out = malloc(strlen(in)+1);
	for (cp = out = in; *in != NULL; out++, in++) {
		if (*in == '\\') {
			switch (*++in) {
			case 'b' :
				*out = '\b';
				break;
			case 'f' :
				*out = '\f';
				break;
			case 'n' :
				*out = '\n';
				break;
			case 'r' :
				*out = '\r';
				break;
			case 't' :
				*out = '\t';
				break;
			case 'v' :
				*out = '\v';
				break;
			default:
				*out = *in;
				break;
			}
		} else
			*out = *in;
	}
	*out = NULL;
	return (cp);
}

